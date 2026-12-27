#pragma once

#include "Bodies.h"
#include "Core.h"

// Small questions about the game world, with no state of their own.
namespace VATS::Game
{
	inline constexpr float kUnitsPerMetre = 70.0f;

	Core::Weapon         HeldWeapon(RE::Actor* a_actor);
	Core::Weapon         Kind(const RE::TESObjectWEAP* a_weapon);
	std::optional<Core::Limb> StruckLimb(RE::Actor* a_actor, const RE::NiPoint3& a_point, float& a_distance);  // null when nothing is near
	RE::TESObjectWEAP*   HeldWeaponForm(RE::Actor* a_actor);
	RE::SpellItem*       HeldSpell(RE::Actor* a_actor);  // an attack spell that flies at its target, in the right hand
	float                SpellDamage(RE::SpellItem* a_spell, RE::Actor* a_target);  // after resistance and difficulty
	void                 EndSpell(RE::SpellItem* a_spell, RE::Actor* a_target);     // stops what it still does, such as burning
	bool                 IsSpray(const RE::SpellItem* a_spell);  // held down, such as Flames
	float                SpellReach(RE::SpellItem* a_spell);
	RE::MagicCaster::State CastState();
	bool                 CastNow(RE::SpellItem* a_spell, RE::Actor* a_target);  // without the hands, when the game refuses
	bool DropWeapon(RE::Actor* a_actor);  // lets go of what is in the right hand
	float                WeaponSkill(RE::Actor* a_actor, Core::Weapon a_weapon);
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
	float                ArmorStops(RE::Actor* a_actor);  // percent of weapon damage

	struct LimbArmor
	{
		Core::PerLimb<float> rating{};
		Core::PerLimb<float> stops{};  // percent of weapon damage
	};
	LimbArmor ArmorOf(RE::Actor* a_actor);
	bool                 AnyOtherEnemy(RE::Actor* a_player, RE::Actor* a_except);
	void                 TurnTowards(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point, float a_share);
	bool                 ClearLine(const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, RE::Actor* a_one, RE::Actor* a_other);  // walls block, these two do not
	bool                 StartAttack();    // swing, or draw the bow
	bool                 ReleaseArrow();   // let go of a drawn bow
	void                 CancelAttack();   // lower a bow without shooting
	float                DegreesOff(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point);
}
