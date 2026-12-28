// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Bodies.h"
#include "Core.h"

// Small questions about the game world, with no state of their own.
namespace VATS::Game
{
	inline constexpr float kUnitsPerMetre = 70.0f;

	// What one hand can do in VATS.
	struct Held
	{
		Core::Weapon       weapon{ Core::Weapon::kNone };
		bool               left{ false };
		bool               staff{ false };
		bool               whole{ false };   // acts on all of the enemy, so there is no limb to choose
		bool               heals{ false };   // some mods let healing hurt the undead
		bool               instant{ false }; // takes hold at once, with nothing that flies, such as Banish Daedra
		bool               ground{ false };  // magic that is not aimed at anyone: runes, summons, healing
		RE::TESObjectWEAP* form{ nullptr };
		RE::MagicItem*     magic{ nullptr };
		RE::ScrollItem*    scroll{ nullptr };
		std::string        name;
	};
	Held                 InHand(RE::Actor* a_actor, bool a_left);
	bool                 Touches(const Held& a_held, RE::Actor* a_target);  // false when its own rules spare this one, as Sun Fire does the living
	bool                 IsWild(RE::Actor* a_actor);  // an animal or a giant that belongs to nobody
	bool                 Works(RE::MagicItem* a_magic, RE::Actor* a_target);  // the player's spell is acting on it now
	Core::Weapon         Kind(const RE::TESObjectWEAP* a_weapon);
	std::optional<Core::Limb> StruckLimb(RE::Actor* a_actor, const RE::NiPoint3& a_point, float& a_distance);  // null when nothing is near
	RE::TESObjectWEAP*   HeldWeaponForm(RE::Actor* a_actor, bool a_left = false);
	std::string          ResistanceTo(RE::MagicItem* a_spell, RE::Actor* a_target);  // "Weak to Fire 50%", or nothing
	float                SpellDamage(RE::MagicItem* a_spell, RE::Actor* a_target);  // after resistance and difficulty
	void                 EndSpell(RE::MagicItem* a_spell, RE::Actor* a_target);     // stops what it still does, such as burning
	bool                 IsSpray(const RE::MagicItem* a_spell);  // held down, such as Flames
	float                SpellReach(RE::MagicItem* a_spell);
	RE::MagicCaster::State CastState(bool a_left);
	bool                 CastNow(RE::MagicItem* a_spell, RE::Actor* a_target, bool a_left, bool a_paid = false);  // without the hands, when the game refuses
	bool DropWeapon(RE::Actor* a_actor);  // lets go of what is in the right hand
	void                 SideDamage(RE::MagicItem* a_spell, RE::Actor* a_target, float a_damage);  // the magicka or stamina that goes with it
	float                SneakBonus(const Held& a_held, RE::Actor* a_target);  // 1 when it knows the player is there
	float                RawDamage(const Held& a_held);  // of one strike, before armor and difficulty
	void                 LearnDamage(const Held& a_held, float a_real);  // what the game made of it
	float                WeaponSkill(RE::Actor* a_actor, const Held& a_held);
	bool                 IsHumanoid(RE::Actor* a_actor);
	Core::Anatomy        AnatomyOf(RE::Actor* a_actor);  // which limbs it has, and their bones
	std::string_view     LimbName(RE::Actor* a_actor, Core::Limb a_limb);
	bool                 IsBoss(RE::Actor* a_actor);
	bool                 IsCuttable(RE::Actor* a_actor);  // adult humanoid that is not essential
	RE::NiPoint3         Eye(RE::Actor* a_actor);
	RE::NiPoint3         LimbPosition(RE::Actor* a_actor, Core::Limb a_limb);
	float                Visibility(RE::Actor* a_viewer, RE::Actor* a_target, Core::Limb a_limb);
	std::optional<Core::Point> OnScreen(const RE::NiPoint3& a_world);  // 0 to 1, from the top left
	float                PlayerDamageMult();  // difficulty setting, for damage the player deals
	float                Health(RE::Actor* a_actor);
	float                MaxHealth(RE::Actor* a_actor);
	float                ArmorRating(RE::Actor* a_actor);
	// How far the weapon in that hand is from the nearest part of the body, by the picture on the screen; negative when
	// it cannot be told. a_last keeps where the blade was, since it moves far between two pictures.
	struct Blade
	{
		RE::NiPoint3 grip, tip;
		bool         known{ false };
	};
	float                BladeDistance(const Held& a_held, bool a_left, RE::Actor* a_target, Blade& a_last);
	float                ArmorStops(RE::Actor* a_actor);  // percent of weapon damage

	struct LimbArmor
	{
		Core::PerLimb<float> rating{};  // as if the whole body were armored like this limb
		Core::PerLimb<float> shown{};   // the piece itself
		Core::PerLimb<float> stops{};  // percent of weapon damage
	};
	LimbArmor ArmorOf(RE::Actor* a_actor);
	bool                 AnyOtherEnemy(RE::Actor* a_player, RE::Actor* a_except);
	void                 TurnTowards(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point, float a_share);
	bool                 ClearLine(const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, RE::Actor* a_one, RE::Actor* a_other);  // walls block, these two do not
	bool                 StartAttack(bool a_left = false);    // swing, or draw the bow
	bool                 ReleaseArrow();   // let go of a drawn bow
	void                 CancelAttack(bool a_left);   // lower a bow without shooting
	float                DegreesOff(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point);
}
