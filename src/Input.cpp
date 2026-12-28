// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Input.h"

#include "Session.h"
#include "Settings.h"

#include <Windows.h>
#undef PlaySound

namespace VATS::Input
{
	namespace
	{
		using Result = RE::BSEventNotifyControl;
		using Source = RE::BSTEventSource<RE::InputEvent*>;

		constexpr float kHoldSeconds = 0.3f;
		constexpr float kStickPush = 0.6f;
		constexpr float kStickRest = 0.35f;
		constexpr float kStickRepeat = 0.35f;
		constexpr float kMousePush = 70.0f;
		constexpr float kMouseForget = 0.25f;

		bool  captured = false;
		bool  gamepad = false;
		bool  walking = false;
		bool  attack = false;      // what VATS wants
		bool  attackDown = false;  // what the game has been told
		bool  attackLeft = false;  // with which hand
		bool  downLeft = false;    // and the one it was told about, which must be let go again
		std::chrono::steady_clock::time_point attackSince;
		Frame pending;

		struct Stick
		{
			float wait{ 0.0f };
			bool  resting{ true };
		};
		Stick       leftStick, rightStick;
		Core::Point mouse;
		float       mouseIdle = 0.0f;
		float       frameDelta = 0.016f;  // real seconds, whatever the game speed is

		std::int32_t KeyCode(const RE::ButtonEvent& a_button)
		{
			const auto id = a_button.GetIDCode();
			switch (a_button.GetDevice()) {
			case RE::INPUT_DEVICE::kKeyboard:
				return static_cast<std::int32_t>(id);
			case RE::INPUT_DEVICE::kMouse:
				return static_cast<std::int32_t>(id + SKSE::InputMap::kMacro_MouseButtonOffset);
			case RE::INPUT_DEVICE::kGamepad:
				return static_cast<std::int32_t>(SKSE::InputMap::GamepadMaskToKeycode(id));
			default:
				return Core::kNoKey;
			}
		}

		// A message box or menu that pauses the game must always get the player's input.
		bool Capturing()
		{
			auto* ui = RE::UI::GetSingleton();
			return captured && ui && !ui->GameIsPaused();
		}

		// Normal play: no menu, no conversation, no typing.
		bool InGameplay()
		{
			auto*       ui = RE::UI::GetSingleton();
			auto*       map = RE::ControlMap::GetSingleton();
			const auto* player = RE::PlayerCharacter::GetSingleton();
			if (!ui || !map || !player || !player->Is3DLoaded() || ui->GameIsPaused() || ui->IsMenuOpen(RE::Console::MENU_NAME)) {
				return false;
			}
			const auto& data = map->GetRuntimeData();
			return data.textEntryCount == 0 && !data.contextPriorityStack.empty() &&
			       data.contextPriorityStack.back() == RE::UserEvents::INPUT_CONTEXT_ID::kGameplay && map->IsFightingControlsEnabled();
		}

		bool onlyPress = false;

		void Push(Action a_action)
		{
			if (!onlyPress || a_action == Action::kSelfTest) {
				pending.actions.push_back(a_action);
			}
		}

		void OnCapturedKey(std::int32_t a_key)
		{
			const auto& s = GetSettings();
			if (s.testTools && a_key == s.keySelfTest) {
				Push(Action::kSelfTest);
				return;
			}
			if (onlyPress) {
				return;
			}
			const auto  is = [a_key](std::int32_t a_keyboard, std::int32_t a_pad = Core::kNoKey) { return a_key != Core::kNoKey && (a_key == a_keyboard || a_key == a_pad); };
			constexpr std::int32_t kW = 17, kS = 31, kEsc = 1;
			if (is(s.keyAdd, s.padAdd) || is(s.keyEnter)) {
				Push(Action::kAdd);
			} else if (is(s.keyUndo, s.padUndo)) {
				Push(Action::kUndo);
			} else if (is(s.keyCritical, s.padCritical)) {
				Push(Action::kCritical);
			} else if (is(s.keyExecute, s.padExecute)) {
				Push(Action::kExecute);
			} else if (is(s.keyNextEnemy)) {
				Push(Action::kNextEnemy);
			} else if (is(s.keyPrevEnemy)) {
				Push(Action::kPrevEnemy);
			} else if (is(s.keyHand, s.padHand)) {
				Push(Action::kHand);
			} else if (is(s.keyCancel, s.padCancel) || a_key == kEsc) {
				Push(Action::kCancel);
			} else if (a_key == kW) {
				pending.step = -1;
			} else if (a_key == kS) {
				pending.step = 1;
			}
		}

		bool StickMoved(Stick& a_stick, float a_length)
		{
			a_stick.wait -= frameDelta;
			if (a_length < kStickRest) {
				a_stick.resting = true;
				return false;
			}
			if (a_length < kStickPush || (!a_stick.resting && a_stick.wait > 0.0f)) {
				return false;
			}
			a_stick.resting = false;
			a_stick.wait = kStickRepeat;
			return true;
		}

		void OnCapturedMove(RE::InputEvent* a_event)
		{
			if (onlyPress) {
				return;
			}
			if (a_event->GetEventType() == RE::INPUT_EVENT_TYPE::kMouseMove) {
				const auto* move = static_cast<RE::MouseMoveEvent*>(a_event);
				if (mouseIdle > kMouseForget) {
					mouse = {};
				}
				mouseIdle = 0.0f;
				mouse.x += static_cast<float>(move->mouseInputX);
				mouse.y += static_cast<float>(move->mouseInputY);
				if (std::hypot(mouse.x, mouse.y) >= kMousePush) {
					pending.push = std::exchange(mouse, {});
					gamepad = false;
				}
			} else if (a_event->GetEventType() == RE::INPUT_EVENT_TYPE::kThumbstick) {
				const auto* stick = static_cast<RE::ThumbstickEvent*>(a_event);
				// Left stick for limbs and right stick for enemies, as in Fallout 4.
				if (stick->IsLeft()) {
					if (StickMoved(leftStick, std::hypot(stick->xValue, stick->yValue))) {
						pending.push = { stick->xValue, -stick->yValue };
						gamepad = true;
					}
				} else if (stick->IsRight() && StickMoved(rightStick, std::fabs(stick->xValue))) {
					Push(stick->xValue > 0.0f ? Action::kNextEnemy : Action::kPrevEnemy);
					gamepad = true;
				}
			}
		}

		// Holding a button opens VATS; a short press must still do what the game uses it for.
		struct HeldEntry
		{
			bool              active{ false };
			bool              used{ false };
			RE::INPUT_DEVICE  device{};
			std::uint32_t     id{ 0 };
			std::string       userEvent;  // not the game's own string type, which must not outlive the game
		} heldEntry;

		void Free(RE::ButtonEvent* a_button)
		{
			if (a_button) {
				a_button->~ButtonEvent();
				RE::free(a_button);
			}
		}

		template <class Self, std::size_t Slot>
		struct Hook
		{
			static Result thunk(Self* a_this, RE::InputEvent* const* a_events, Source* a_source)
			{
				// Slot 0 sees everything the player does. It alone turns presses into actions.
				constexpr bool   lead = Slot == 0;
				RE::InputEvent*  first = nullptr;
				RE::InputEvent*  last = nullptr;
				std::vector<std::pair<RE::InputEvent*, RE::InputEvent*>> links;
				const bool       gameplay = Capturing() || InGameplay();
				bool             replay = false;

				for (auto* event = a_events ? *a_events : nullptr; event; event = event->next) {
					links.emplace_back(event, event->next);
				}
				const auto append = [&](RE::InputEvent* a_event) {
					(last ? last->next : first) = a_event;
					last = a_event;
					a_event->next = nullptr;
				};
				for (const auto& [event, next] : links) {
					if (Keep(event, gameplay, lead, replay)) {
						append(event);
					}
				}
				const Result result = func(a_this, std::addressof(first), a_source);
				for (const auto& [event, next] : links) {
					event->next = next;
				}
				if constexpr (!lead) {
					HoldAttack(a_this, a_source);
					// The game has just worked out the movement for this frame.
					if (walking && Capturing()) {
						a_this->data.moveInputVec = { 0.0f, 1.0f };
					}
				}
				if (replay) {
					Replay(a_source);
				}
				return result;
			}

			// False when the game must not see this event.
			static bool Keep(RE::InputEvent* a_event, bool a_gameplay, bool a_lead, bool& a_replay)
			{
				const auto* button = a_event->AsButtonEvent();
				if (!button) {
					if (Capturing() && a_lead) {
						OnCapturedMove(a_event);
					}
					return !Capturing();
				}
				const auto key = KeyCode(*button);
				if (button->IsUp()) {
					const bool ours = swallowed.erase(key) != 0;
					if (a_lead && ours && heldEntry.active && key == GetSettings().padEnter) {
						heldEntry.active = false;
						a_replay = !heldEntry.used;
					}
					return !ours;  // buttons that were down before VATS opened still have to come up
				}
				if (button->IsDown()) {
					swallowed.erase(key);  // its release was lost, for example by switching windows
				}
				if (swallowed.contains(key)) {
					if (a_lead && heldEntry.active && !heldEntry.used && key == GetSettings().padEnter && button->HeldDuration() >= kHoldSeconds) {
						heldEntry.used = true;
						if (a_gameplay && !Capturing()) {
							Push(Action::kEnter);
						}
					}
					return false;
				}
				if (Capturing()) {
					if (button->IsDown()) {
						swallowed.insert(key);
						if (a_lead) {
							gamepad = button->GetDevice() == RE::INPUT_DEVICE::kGamepad;
							OnCapturedKey(key);
						}
					}
					return false;
				}
				if (!a_gameplay || !button->IsDown() || key == Core::kNoKey) {
					return true;
				}
				const auto& s = GetSettings();
				if (s.testTools && key == s.keySelfTest) {
					swallowed.insert(key);
					if (a_lead) {
						Push(Action::kSelfTest);
					}
					return false;
				}
				if (key == s.keyEnter || (key == s.padEnter && !s.padHold)) {
					if (key == s.padEnter && !Session::CouldEnter()) {
						return true;
					}
					swallowed.insert(key);
					if (a_lead) {
						gamepad = key == s.padEnter;
						Push(Action::kEnter);
					}
					return false;
				}
				if (key == s.padEnter && Session::CouldEnter()) {
					swallowed.insert(key);
					if (a_lead) {
						heldEntry = { true, false, button->GetDevice(), button->GetIDCode(), button->QUserEvent().c_str() };
						gamepad = true;
					}
					return false;
				}
				return true;
			}

			static void Replay(Source* a_source);

			static void HoldAttack(Self* a_this, Source* a_source)
			{
				const bool want = attack && Capturing() && (!attackDown || attackLeft == downLeft);
				const auto* names = RE::UserEvents::GetSingleton();
				if ((!want && !attackDown) || !names) {
					return;
				}
				const auto now = std::chrono::steady_clock::now();
				if (!attackDown) {
					attackSince = now;
					downLeft = attackLeft;
				}
				// A release must not look like a new press, so its time is never zero.
				const float held = attackDown ? std::max(0.01f, std::chrono::duration<float>(now - attackSince).count()) : 0.0f;
				attackDown = want;
				if (auto* button = RE::ButtonEvent::Create(RE::INPUT_DEVICE::kMouse, downLeft ? names->leftAttack : names->rightAttack, downLeft ? 1 : 0, want ? 1.0f : 0.0f, held)) {
					RE::InputEvent* event = button;
					func(a_this, std::addressof(event), a_source);
					Free(button);
				}
			}

			static void Install()
			{
				REL::Relocation<std::uintptr_t> vtable{ Self::VTABLE[0] };
				func = vtable.write_vfunc(1, thunk);
			}

			static inline REL::Relocation<decltype(thunk)> func;
			static inline std::set<std::int32_t>           swallowed;
		};

		using MenuHook = Hook<RE::MenuControls, 0>;
		using PlayerHook = Hook<RE::PlayerControls, 1>;

		void SendButton(RE::INPUT_DEVICE a_device, const RE::BSFixedString& a_name, std::uint32_t a_id, float a_value, float a_held, Source* a_source)
		{
			auto* button = RE::ButtonEvent::Create(a_device, a_name, a_id, a_value, a_held);
			if (!button) {
				return;
			}
			RE::InputEvent* event = button;
			if (auto* menus = RE::MenuControls::GetSingleton()) {
				MenuHook::func(menus, std::addressof(event), a_source);
			}
			if (auto* player = RE::PlayerControls::GetSingleton()) {
				PlayerHook::func(player, std::addressof(event), a_source);
			}
			Free(button);
		}

		template <class Self, std::size_t Slot>
		void Hook<Self, Slot>::Replay(Source* a_source)
		{
			SendButton(heldEntry.device, heldEntry.userEvent, heldEntry.id, 1.0f, 0.0f, a_source);
			SendButton(heldEntry.device, heldEntry.userEvent, heldEntry.id, 0.0f, 0.1f, a_source);
		}
	}

	void Install()
	{
		MenuHook::Install();
		PlayerHook::Install();
	}

	Frame Take(float a_realDelta)
	{
		frameDelta = a_realDelta;
		mouseIdle += a_realDelta;
		return std::exchange(pending, {});
	}

	void Capture(bool a_on)
	{
		captured = a_on;
		mouse = {};
		leftStick = rightStick = { kStickRepeat, false };
		if (a_on) {
			pending = {};
		}
		Walk(false);
		Attack(false);
	}

	void Press(Action a_action) { pending.actions.push_back(a_action); }

	void OnlyPress(bool a_on) { onlyPress = a_on; }

	bool UsingGamepad() { return gamepad; }

	std::string KeyLabel(std::int32_t a_key)
	{
		if (a_key >= 16 && a_key <= 50) {  // the rows of letters
			if (const auto sign = MapVirtualKeyW(static_cast<UINT>(a_key), MAPVK_VSC_TO_VK); sign >= 'A' && sign <= 'Z') {
				return std::string(1, static_cast<char>(sign));
			}
		}
		return T(Core::KeyName(a_key));
	}

	void Walk(bool a_forward) { walking = a_forward; }

	void Attack(bool a_hold, bool a_left)
	{
		attack = a_hold;
		if (a_hold) {
			attackLeft = a_left;
		}
	}
}
