// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Others.h"
#include "DismemberingAPI.h"
#include "Input.h"
#include "LimbStore.h"
#include "Screen.h"
#include "Session.h"
#include "Settings.h"
#include "Slicing.h"
#include "Pace.h"
#include "Sound.h"

namespace
{
	// The HUD is updated every frame, even while time is stopped.
	struct HudHook
	{
		static void thunk(RE::HUDMenu* a_menu, float a_interval, std::uint32_t a_time)
		{
			func(a_menu, a_interval, a_time);
			VATS::Session::Draw(a_menu->uiMovie.get());
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_HUDMenu[0] };
			func = vtable.write_vfunc(0x05, thunk);
		}
	};

	// The game asks its third person state where to look from. While strikes play, we answer.
	struct CameraHook
	{
		static void Update(RE::ThirdPersonState* a_state, RE::BSTSmartPointer<RE::TESCameraState>& a_next)
		{
			update(a_state, a_next);
			VATS::Cinema::Update(VATS::Session::Filming());
		}

		static void Rotation(RE::ThirdPersonState* a_state, RE::NiQuaternion& a_rotation)
		{
			rotation(a_state, a_rotation);
			if (const auto& pose = VATS::Cinema::Current()) {
				a_rotation = pose->turn;
			}
		}

		static void Translation(RE::ThirdPersonState* a_state, RE::NiPoint3& a_translation)
		{
			translation(a_state, a_translation);
			if (const auto& pose = VATS::Cinema::Current()) {
				a_translation = pose->from;
			}
		}

		static void Placed(RE::TESCamera* a_camera)
		{
			placed(a_camera);
			VATS::Cinema::Settle(a_camera->cameraRoot.get());
		}

		static inline REL::Relocation<decltype(Update)>      update;
		static inline REL::Relocation<decltype(Placed)>      placed;
		static inline REL::Relocation<decltype(Rotation)>    rotation;
		static inline REL::Relocation<decltype(Translation)> translation;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_ThirdPersonState[0] };
			update = vtable.write_vfunc(0x03, Update);
			rotation = vtable.write_vfunc(0x04, Rotation);
			translation = vtable.write_vfunc(0x05, Translation);
			// PlayerCamera::Update calls this one directly, not through the table.
			REL::Relocation<std::uintptr_t> place{ RELOCATION_ID(49852, 50784), 0x1A6 };
			if (*reinterpret_cast<const std::uint8_t*>(place.address()) != 0xE8) {
				SKSE::log::warn("the camera hook does not fit this game version; the camera may stand a little off");
				return;
			}
			placed = place.write_call<5>(Placed);
		}
	};

	// How fast one person moves, for the player and for everyone else.
	template <class T>
	struct PaceHook
	{
		static void thunk(T* a_actor, RE::BSAnimationUpdateData& a_data)
		{
			func(a_actor, a_data);
			a_data.deltaTime = VATS::Pace::Scale(a_actor, a_data.deltaTime);
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ T::VTABLE[0] };
			func = vtable.write_vfunc(0x79, thunk);
		}
	};

	// The game makes the player see-through when it thinks its camera is close behind. While strikes
	// are filmed the camera is ours, so the player stays solid, unless they really are invisible.
	struct AlphaHook
	{
		static void thunk(RE::PlayerCharacter* a_player)
		{
			func(a_player);
			if (VATS::Cinema::Current() && a_player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kInvisibility) <= 0.0f) {
				a_player->SetAlpha(1.0f);
			}
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_PlayerCharacter[0] };
			func = vtable.write_vfunc(0xE0, thunk);
		}
	};

	// Arrows, and spells that fly, spread or strike like lightning.
	template <class T>
	struct ArrowHook
	{
		static void thunk(T* a_arrow, float a_delta)
		{
			VATS::Session::OnArrow(a_arrow);
			func(a_arrow, a_delta);
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ T::VTABLE[0] };
			func = vtable.write_vfunc(0xAB, thunk);
		}
	};

	// The same place Dismembering Framework listens to. Installed after it, so we go first and
	// it sees the hit where we moved it.
	struct HitHook
	{
		static void thunk(RE::Actor* a_target, RE::HitData& a_hit)
		{
			if (!VATS::Session::OnHit(a_target, a_hit)) {
				func(a_target, a_hit);
			}
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> place{ RELOCATION_ID(37673, 38627), REL::Relocate(0x3C0, 0x4A8) };
			if (*reinterpret_cast<const std::uint8_t*>(place.address()) != 0xE8) {
				SKSE::log::error("the hit hook does not fit this game version; strikes cannot be aimed at limbs");
				return;
			}
			func = place.write_call<5>(thunk);
		}
	};

	// Mods can keep the game running in these, and VATS would hold on to the buttons they need.
	bool NormallyPauses(const RE::BSFixedString& a_menu)
	{
		constexpr std::array<std::string_view, 16> kMenus{ RE::InventoryMenu::MENU_NAME, RE::MagicMenu::MENU_NAME, RE::ContainerMenu::MENU_NAME,
			RE::BarterMenu::MENU_NAME, RE::GiftMenu::MENU_NAME, RE::BookMenu::MENU_NAME, RE::MessageBoxMenu::MENU_NAME, RE::LevelUpMenu::MENU_NAME,
			RE::FavoritesMenu::MENU_NAME, RE::LockpickingMenu::MENU_NAME, RE::MapMenu::MENU_NAME, RE::JournalMenu::MENU_NAME,
			RE::TweenMenu::MENU_NAME, RE::StatsMenu::MENU_NAME, RE::SleepWaitMenu::MENU_NAME, RE::TrainingMenu::MENU_NAME };
		return std::ranges::contains(kMenus, std::string_view(a_menu.c_str()));
	}

	// The settings menu is part of the pause menu, so read the settings again when that closes.
	class MenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static MenuSink* GetSingleton()
		{
			static MenuSink singleton;
			return std::addressof(singleton);
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			if (!a_event) {
				return RE::BSEventNotifyControl::kContinue;
			}
			auto*      ui = RE::UI::GetSingleton();
			const auto menu = a_event->opening && ui ? ui->GetMenu(a_event->menuName) : nullptr;
			if ((menu && (menu->PausesGame() || NormallyPauses(a_event->menuName))) || (a_event->opening && a_event->menuName == RE::DialogueMenu::MENU_NAME) ||
				(!a_event->opening && a_event->menuName == RE::HUDMenu::MENU_NAME)) {
				VATS::Session::Interrupt("a menu opened");
			}
			if (!a_event->opening) {
				if (a_event->menuName == RE::JournalMenu::MENU_NAME) {
					VATS::LoadSettings();
					VATS::Sound::Prepare();
				} else if (a_event->menuName == RE::HUDMenu::MENU_NAME) {
					VATS::Screen::Forget();
				}
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	// An area that resets rebuilds its people from scratch, without our crippling.
	class ResetSink : public RE::BSTEventSink<RE::TESResetEvent>
	{
	public:
		static ResetSink* GetSingleton()
		{
			static ResetSink singleton;
			return std::addressof(singleton);
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESResetEvent* a_event, RE::BSTEventSource<RE::TESResetEvent>*) override
		{
			if (a_event && a_event->object) {
				VATS::LimbStore::Drop(a_event->object->GetFormID());
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	class TouchSink : public RE::BSTEventSink<RE::TESHitEvent>
	{
	public:
		static TouchSink* GetSingleton()
		{
			static TouchSink singleton;
			return std::addressof(singleton);
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent* a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
		{
			if (a_event) {
				VATS::Session::OnTouch(a_event->target.get(), a_event->cause.get(), a_event->source);
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	void OnMessage(SKSE::MessagingInterface::Message* a_message)
	{
		switch (a_message->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			VATS::Others::Find();
			VATS::LoadWords();
			VATS::LoadSettings();
			VATS::Sound::Prepare();
			HudHook::Install();
			ArrowHook<RE::ArrowProjectile>::Install();
			ArrowHook<RE::MissileProjectile>::Install();
			ArrowHook<RE::BeamProjectile>::Install();
			ArrowHook<RE::ConeProjectile>::Install();
			ArrowHook<RE::FlameProjectile>::Install();
			CameraHook::Install();
			AlphaHook::Install();
			PaceHook<RE::PlayerCharacter>::Install();
			PaceHook<RE::Character>::Install();
			HitHook::Install();
			VATS::Input::Install();
			if (auto* ui = RE::UI::GetSingleton()) {
				ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuSink::GetSingleton());
			}
			if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) {
				events->AddEventSink<RE::TESResetEvent>(ResetSink::GetSingleton());
				events->AddEventSink<RE::TESHitEvent>(TouchSink::GetSingleton());
			}
			SKSE::log::info("ready");
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			VATS::Session::Reset();
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			SKSE::log::info("Dismembering Framework: {}", DismemberingFramework::Get() ? "connected" : "NOT FOUND");
			break;
		case SKSE::MessagingInterface::kSaveGame:
			VATS::Slicing::RestoreGlobals();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, { .trampoline = true, .trampolineSize = 128 });
	SKSE::log::info("SkyVATS {} on game {}", SKSE::GetPluginVersion().string("."), REL::Module::get().version().string("."));

	if (REL::Module::IsVR()) {
		SKSE::log::error("Skyrim VR is not supported");
		return false;
	}
	VATS::LimbStore::Register();
	return SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
}
