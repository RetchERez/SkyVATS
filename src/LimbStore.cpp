// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "LimbStore.h"

#include "Game.h"

namespace VATS::LimbStore
{
	namespace
	{
		constexpr std::uint32_t kPluginID = 'SVTS';
		constexpr std::uint32_t kLimbRecord = 'LIMB';
		constexpr std::uint32_t kMeterRecord = 'CRIT';
		constexpr std::uint32_t kVersion = 1;
		constexpr float         kHealAfter = 60.0f;  // seconds out of combat
		constexpr float         kUpdateEvery = 0.25f;

		// Written to the save as it is, so change kVersion when this changes.
		struct Entry
		{
			Core::PerLimb<float> left{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
			std::uint32_t        hidden{ 0 };  // one bit for each limb taken off whole
			float                calm{ 0.0f };
			float                speedChange{ 0.0f };
			float                damageChange{ 0.0f };
			float                attackSpeedChange{ 0.0f };
		};
		static_assert(std::is_trivially_copyable_v<Entry> && sizeof(Entry) == 44);

		std::unordered_map<RE::FormID, Entry> entries;
		std::set<RE::FormID>                  unchecked;  // loaded, not seen in the world yet
		std::recursive_mutex                  lock;
		float                                 critical = 0.0f;
		float                                 sinceUpdate = 0.0f;

		void Shift(RE::Actor* a_actor, RE::ActorValue a_value, float& a_applied, float a_wanted)
		{
			if (std::fabs(a_wanted - a_applied) < 0.001f) {
				return;
			}
			a_actor->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, a_value, a_wanted - a_applied);
			a_applied = a_wanted;
		}

		void ApplyWeakness(RE::Actor* a_actor, Entry& a_entry)
		{
			Core::PerLimb<bool> crippled{};
			for (std::size_t i = 0; i < crippled.size(); ++i) {
				crippled[i] = a_entry.left[i] <= 0.0f;
			}
			const auto weakness = Core::WeaknessFrom(crippled, Game::AnatomyOf(a_actor).body == Core::Body::kPerson);
			auto*      values = a_actor->AsActorValueOwner();

			const float before = a_entry.speedChange;
			Shift(a_actor, RE::ActorValue::kSpeedMult, a_entry.speedChange, -weakness.moveSpeed);
			if (before != a_entry.speedChange) {
				// The game only looks at the new speed when the carry weight changes.
				values->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kCarryWeight, 0.1f);
				values->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kCarryWeight, -0.1f);
			}
			const float damage = values->GetActorValue(RE::ActorValue::kAttackDamageMult) - a_entry.damageChange;
			Shift(a_actor, RE::ActorValue::kAttackDamageMult, a_entry.damageChange, (weakness.weaponDamage - 1.0f) * damage);

			// For this value 0 means normal speed.
			const float speed = values->GetActorValue(RE::ActorValue::kWeaponSpeedMult) - a_entry.attackSpeedChange;
			const float wanted = weakness.attackSpeed == 1.0f ? 0.0f : (speed <= 0.0f ? weakness.attackSpeed - speed : speed * (weakness.attackSpeed - 1.0f));
			Shift(a_actor, RE::ActorValue::kWeaponSpeedMult, a_entry.attackSpeedChange, wanted);

			if (weakness.noBlock && a_actor->IsBlocking()) {
				a_actor->NotifyAnimationGraph("blockStop");
			}
		}

		// What happens once, at the moment a limb is crippled.
		void OnCrippled(RE::Actor* a_actor, Core::Limb a_limb)
		{
			SKSE::log::info("{:08X}: {} crippled", a_actor->GetFormID(), Game::LimbName(a_actor, a_limb));
			if (a_limb == Core::Limb::kHead && a_actor->AsActorState()->IsFlying()) {
				return;  // a dragon in the air has no way to stagger
			}
			if (a_limb == Core::Limb::kHead) {
				a_actor->Stagger(1.0f, RE::PlayerCharacter::GetSingleton());
			} else if (a_limb == Core::Limb::kRightArm) {
				if (std::rand() % 100 < 30) {
					Game::DropWeapon(a_actor);
				}
			} else if (a_limb == Core::Limb::kLeftArm) {
				auto* object = a_actor->GetEquippedObject(true);
				auto* bound = object && object != a_actor->GetEquippedObject(false) ? object->As<RE::TESBoundObject>() : nullptr;
				auto* equip = RE::ActorEquipManager::GetSingleton();
				if (bound && equip && !bound->Is(RE::FormType::Spell)) {
					equip->UnequipObject(a_actor, bound, nullptr, 1, nullptr, true, true);
				}
			}
		}

		// The framework already hid the lower part. Shrinking the bone above it takes the rest,
		// the same way the framework does it.
		void Hide(RE::Actor* a_actor, std::uint32_t a_limbs)
		{
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				if ((a_limbs & (1u << i)) == 0) {
					continue;
				}
				if (auto* node = a_actor->GetNodeByName(Core::kLimbs[i].cutNodes[0]); node && node->local.scale > 0.5f) {
					node->local.scale = 0.01f;
				}
			}
		}

		void Show(RE::Actor* a_actor, std::uint32_t a_limbs)
		{
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				auto* node = (a_limbs & (1u << i)) != 0 ? a_actor->GetNodeByName(Core::kLimbs[i].cutNodes[0]) : nullptr;
				if (node && node->local.scale < 0.5f) {
					node->local.scale = 1.0f;
				}
			}
		}

		void OnSave(SKSE::SerializationInterface* a_save)
		{
			std::scoped_lock guard(lock);
			if (a_save->OpenRecord(kMeterRecord, kVersion)) {
				a_save->WriteRecordData(critical);
			}
			if (a_save->OpenRecord(kLimbRecord, kVersion)) {
				a_save->WriteRecordData(static_cast<std::uint32_t>(entries.size()));
				for (const auto& [id, entry] : entries) {
					a_save->WriteRecordData(id);
					a_save->WriteRecordData(entry);
				}
			}
		}

		void OnRevert(SKSE::SerializationInterface*)
		{
			std::scoped_lock guard(lock);
			entries.clear();
			unchecked.clear();
			critical = 0.0f;
		}

		void OnLoad(SKSE::SerializationInterface* a_save)
		{
			std::scoped_lock guard(lock);
			std::uint32_t    type = 0, version = 0, length = 0;
			while (a_save->GetNextRecordInfo(type, version, length)) {
				if (version != kVersion) {
					SKSE::log::warn("skipping save data of version {}", version);
					continue;
				}
				if (type == kMeterRecord) {
					a_save->ReadRecordData(critical);
				} else if (type == kLimbRecord) {
					std::uint32_t count = 0;
					a_save->ReadRecordData(count);
					for (std::uint32_t i = 0; i < count; ++i) {
						RE::FormID id = 0;
						Entry      entry;
						if (a_save->ReadRecordData(id) != sizeof(id) || a_save->ReadRecordData(entry) != sizeof(entry)) {
							SKSE::log::warn("the limb data in this save is cut short");
							break;
						}
						if (a_save->ResolveFormID(id, id)) {
							entries[id] = entry;
							unchecked.insert(id);
						}
					}
				}
			}
			critical = std::isfinite(critical) ? std::clamp(critical, 0.0f, 400.0f) : 0.0f;
			SKSE::log::info("loaded {} hurt enemies, critical meter {:.0f}", entries.size(), critical);
		}
	}

	Core::PerLimb<float> Left(RE::Actor* a_actor)
	{
		std::scoped_lock guard(lock);
		const auto       it = entries.find(a_actor->GetFormID());
		return it != entries.end() ? it->second.left : Entry{}.left;
	}

	void SetLeft(RE::Actor* a_actor, Core::Limb a_limb, float a_left)
	{
		std::scoped_lock guard(lock);
		auto&            entry = entries[a_actor->GetFormID()];
		auto&            left = entry.left[Core::Index(a_limb)];
		const bool       crippled = left > 0.0f && a_left <= 0.0f;
		left = std::clamp(a_left, 0.0f, 1.0f);
		entry.calm = 0.0f;
		if (crippled && !a_actor->IsDead()) {
			OnCrippled(a_actor, a_limb);
			ApplyWeakness(a_actor, entry);
		}
	}

	void HideWholeLimb(RE::Actor* a_actor, Core::Limb a_limb)
	{
		std::scoped_lock guard(lock);
		auto&            entry = entries[a_actor->GetFormID()];
		entry.hidden |= 1u << Core::Index(a_limb);
		Hide(a_actor, entry.hidden);
		SKSE::log::info("{:08X}: {} hidden from the top", a_actor->GetFormID(), Game::LimbName(a_actor, a_limb));
	}

	void Drop(RE::FormID a_id)
	{
		std::scoped_lock guard(lock);
		entries.erase(a_id);
	}

	void Update(float a_realDelta)
	{
		sinceUpdate += a_realDelta;
		if (sinceUpdate < kUpdateEvery) {
			return;
		}
		const float elapsed = std::exchange(sinceUpdate, 0.0f);

		std::scoped_lock guard(lock);
		for (auto it = entries.begin(); it != entries.end();) {
			auto& entry = it->second;
			auto* actor = RE::TESForm::LookupByID<RE::Actor>(it->first);
			if (actor && actor->IsDeleted()) {
				it = entries.erase(it);
				continue;
			}
			if (!actor || !actor->Is3DLoaded()) {  // far away; it may come back
				++it;
				continue;
			}
			if (actor->IsDead()) {
				if (entry.hidden == 0) {
					it = entries.erase(it);
					continue;
				}
				Hide(actor, entry.hidden);
				++it;
				continue;
			}
			if (entry.hidden != 0) {
				Show(actor, std::exchange(entry.hidden, 0u));  // brought back to life
			}
			if (unchecked.erase(it->first) != 0) {
				// Tells us in the log whether the game keeps our changes in its saves.
				SKSE::log::info("{:08X} after loading: speed {:.0f}, of which ours {:.0f}", it->first, actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kSpeedMult), entry.speedChange);
			}
			entry.calm = actor->IsInCombat() ? 0.0f : entry.calm + elapsed;
			if (entry.calm >= kHealAfter || Game::Health(actor) >= Game::MaxHealth(actor)) {
				entry.left = Entry{}.left;
				ApplyWeakness(actor, entry);
				it = entries.erase(it);
				continue;
			}
			ApplyWeakness(actor, entry);
			++it;
		}
	}

	float Critical() { return critical; }
	void  AddCritical(float a_points, int a_stored) { critical = std::max(critical, std::min(critical + a_points, 100.0f * static_cast<float>(a_stored))); }  // 100 is one critical
	void  SpendCritical() { critical = std::max(0.0f, critical - 100.0f); }

	void Register()
	{
		const auto* save = SKSE::GetSerializationInterface();
		save->SetUniqueID(kPluginID);
		save->SetSaveCallback(OnSave);
		save->SetRevertCallback(OnRevert);
		save->SetLoadCallback(OnLoad);
		// The low half of the handle is the form ID.
		save->SetFormDeleteCallback([](RE::VMHandle a_handle) { Drop(static_cast<RE::FormID>(a_handle)); });
	}
}
