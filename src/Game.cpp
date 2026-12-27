#include "Game.h"
#include "Settings.h"

namespace VATS::Game
{
	namespace
	{
		constexpr RE::FormID kBossRefType = 0x000130F7;

		float GameSetting(const char* a_name, float a_default)
		{
			auto*       settings = RE::GameSettingCollection::GetSingleton();
			const auto* setting = settings ? settings->GetSetting(a_name) : nullptr;
			return setting ? setting->GetFloat() : a_default;
		}
	}

	RE::TESObjectWEAP* HeldWeaponForm(RE::Actor* a_actor, bool a_left)
	{
		auto* object = a_actor ? a_actor->GetEquippedObject(a_left) : nullptr;
		return object ? object->As<RE::TESObjectWEAP>() : nullptr;
	}

	// Takes health. Not every such effect is marked as hostile, Vampire's Bane for one, and mods differ too.
	static bool Hurts(const RE::EffectSetting* a_effect)
	{
		return a_effect && (a_effect->IsHostile() || a_effect->IsDetrimental()) &&
		       (a_effect->data.primaryAV == RE::ActorValue::kHealth || a_effect->data.secondaryAV == RE::ActorValue::kHealth);
	}

	// Meant for an enemy: it hurts, or it calms, frightens, paralyzes and so on. Calm is not marked as hostile.
	static bool Affects(const RE::EffectSetting* a_effect)
	{
		return a_effect && (a_effect->IsHostile() || a_effect->IsDetrimental() || a_effect->HasArchetype(RE::EffectArchetypes::ArchetypeID::kCalm));
	}

	// Does this part of a spell do anything to this one? Perks and "only the undead" are such rules.
	static bool Applies(const RE::Effect* a_effect, RE::Actor* a_target)
	{
		auto*      player = RE::PlayerCharacter::GetSingleton();
		const auto holds = [&](const RE::TESCondition& a_rule) { return !a_rule.head || a_rule.IsTrue(a_target, player); };
		return holds(a_effect->conditions) && holds(a_effect->baseEffect->conditions);
	}

	// Aimed by the rules of the game, but made for the ground: the three walls and the Ash Guardian. Nothing
	// in their data tells them from Flames and the like. Runes and summons have a delivery of their own.
	static bool ForTheGround(const RE::MagicItem* a_magic)
	{
		static const auto guardian = []() {
			auto*       data = RE::TESDataHandler::GetSingleton();
			const auto* form = data ? data->LookupForm(0x17782, "Dragonborn.esm") : nullptr;
			return form ? form->GetFormID() : 0;
		}();
		const auto id = a_magic->GetFormID();
		return id == 0x00035D7F || id == 0x00035D80 || id == 0x00035D81 || (guardian != 0 && id == guardian);
	}

	// Can it be aimed at an enemy? And does it act on all of the enemy, not on the limb it touches?
	static bool Aimed(const RE::MagicItem* a_magic, bool& a_whole, bool& a_instant, bool& a_heals)
	{
		using Delivery = RE::MagicSystem::Delivery;
		if (!a_magic || ForTheGround(a_magic) || (a_magic->GetDelivery() != Delivery::kAimed && a_magic->GetDelivery() != Delivery::kTargetActor)) {
			return false;
		}
		bool aimed = false;
		bool instant = false;
		bool heals = false;
		bool hurts = false;
		bool cone = false;
		for (const auto* effect : a_magic->effects) {
			const auto* base = effect ? effect->baseEffect : nullptr;
			const auto* flies = base ? base->data.projectileBase : nullptr;
			instant |= !flies && Affects(base) && a_magic->GetDelivery() == Delivery::kTargetActor && !IsSpray(a_magic);
			heals |= flies && flies->IsMissile() && !Affects(base) && base->data.primaryAV == RE::ActorValue::kHealth && base->HasArchetype(RE::EffectArchetypes::ArchetypeID::kValueModifier);
			if (!flies || !Affects(base) || !(flies->IsMissile() || flies->IsBeam() || flies->IsCone() || (IsSpray(a_magic) && flies->IsFlamethrower()))) {
				continue;
			}
			aimed = true;
			if (Hurts(base)) {
				hurts = true;
				cone |= flies->IsCone();
			}
		}
		a_heals = heals && !aimed && !instant;
		// Heal Other wants the crosshair exactly on somebody it may heal, so it is led there like Banish Daedra.
		const bool led = a_heals && a_magic->GetDelivery() == Delivery::kTargetActor;
		a_whole = (!hurts || cone) && (!a_heals || led);
		a_instant = (instant && !aimed) || led;
		return aimed || instant || heals;
	}

	// A werewolf or a Vampire Lord; or the beast form of a mod, which the game knows when the player takes it.
	static bool IsBeast(RE::Actor* a_actor)
	{
		static const auto lord = []() {
			auto*       data = RE::TESDataHandler::GetSingleton();
			const auto* form = data ? data->LookupForm(0x283A, "Dawnguard.esm") : nullptr;
			return form ? form->GetFormID() : 0;
		}();
		const auto* race = a_actor->GetRace();
		const auto  id = race ? race->GetFormID() : 0;
		const auto* menus = RE::MenuControls::GetSingleton();
		return id == 0x000CDD84 || (lord != 0 && id == lord) || (a_actor->IsPlayerRef() && menus && menus->InBeastForm());
	}

	Held InHand(RE::Actor* a_actor, bool a_left)
	{
		constexpr RE::FormID kBothHands = 0x00013F45;
		Held  held;
		auto* object = a_actor ? a_actor->GetEquippedObject(a_left) : nullptr;
		held.left = a_left;
		if (!object) {
			if (a_actor && !a_left) {
				const bool beast = IsBeast(a_actor);
				held.weapon = beast ? Core::Weapon::kClaws : Core::Weapon::kFist;
				held.name = beast ? "Claws" : "Fists";
			}
			return held;
		}
		held.name = object->GetName();
		if (auto* weapon = object->As<RE::TESObjectWEAP>()) {
			held.form = weapon;
			if (weapon->IsStaff()) {
				held.staff = true;
				held.magic = weapon->formEnchanting;
			} else if (const auto kind = Kind(weapon); !a_left || kind == Core::Weapon::kDagger || kind == Core::Weapon::kSword || kind == Core::Weapon::kWarAxe || kind == Core::Weapon::kMace) {
				held.weapon = kind;
			}
		} else if (auto* scroll = object->As<RE::ScrollItem>()) {
			held.scroll = scroll;
			held.magic = scroll;
		} else if (auto* spell = object->As<RE::SpellItem>()) {
			const auto* slot = spell->GetEquipSlot();
			if (!a_left || !slot || slot->GetFormID() != kBothHands) {  // one that takes both hands counts once
				held.magic = spell;
			}
		}
		if (held.magic) {
			if (Aimed(held.magic, held.whole, held.instant, held.heals)) {
				held.weapon = Core::Weapon::kSpell;
			} else {
				held.magic = nullptr;
				held.ground = true;
			}
		}
		return held;
	}

	bool Touches(const Held& a_held, RE::Actor* a_target)
	{
		if (!a_held.magic) {
			return true;
		}
		if (a_held.heals) {
			// Only the undead, and only when the healing itself passes them by: a mod may still make it burn.
			const auto* undead = RE::TESForm::LookupByID<RE::BGSKeyword>(0x00013796);
			return undead && a_target->HasKeyword(undead) && std::ranges::none_of(a_held.magic->effects, [&](const auto* a_effect) {
				return a_effect && a_effect->baseEffect && a_effect->baseEffect->data.primaryAV == RE::ActorValue::kHealth && Applies(a_effect, a_target);
			});
		}
		return std::ranges::any_of(a_held.magic->effects, [&](const auto* a_effect) { return a_effect && Affects(a_effect->baseEffect) && Applies(a_effect, a_target); });
	}

	bool IsWild(RE::Actor* a_actor)
	{
		const auto in = [&](RE::FormID a_faction) {
			const auto* faction = RE::TESForm::LookupByID<RE::TESFaction>(a_faction);
			return faction && a_actor->IsInFaction(faction);
		};
		// Creatures and what hunters hunt; not farm animals and not dogs.
		return (in(0x00000013) || in(0x000F1ABC)) && !in(0x0004E849) && !in(0x00043596);
	}

	bool Works(RE::MagicItem* a_magic, RE::Actor* a_target)
	{
		auto* magic = a_target->AsMagicTarget();
		auto* effects = magic ? magic->GetActiveEffectList() : nullptr;
		if (effects) {
			for (const auto* effect : *effects) {
				if (effect && effect->spell == a_magic && effect->caster.get().get() == RE::PlayerCharacter::GetSingleton()) {
					return true;
				}
			}
		}
		return false;
	}

	float SpellDamage(RE::MagicItem* a_spell, RE::Actor* a_target)
	{
		float damage = 0.0f;
		for (const auto* effect : a_spell->effects) {
			const auto* base = effect ? effect->baseEffect : nullptr;
			if (Hurts(base) && Applies(effect, a_target)) {
				const auto  by = base->data.resistVariable;
				const float resisted = by == RE::ActorValue::kNone ? 0.0f : std::clamp(a_target->AsActorValueOwner()->GetActorValue(by), 0.0f, 100.0f);
				damage += std::fabs(effect->GetMagnitude()) * (1.0f - resisted / 100.0f);
			}
		}
		return damage * PlayerDamageMult();
	}

	// The game's own number for a weapon knows skill, perks and smithing. Whatever it leaves out, the first hit tells.
	static std::map<std::uint64_t, float> learned;

	static std::uint64_t DamageKey(const Held& a_held)
	{
		const auto* ammo = Core::Info(a_held.weapon).ranged ? RE::PlayerCharacter::GetSingleton()->GetCurrentAmmo() : nullptr;
		const std::uint64_t form = a_held.form ? a_held.form->GetFormID() : static_cast<RE::FormID>(a_held.weapon);
		return (form << 32 | (ammo ? ammo->GetFormID() : 0u)) ^ (a_held.left ? 1ull << 31 : 0ull);
	}

	static float PlainDamage(const Held& a_held)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!a_held.form) {
			return player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kUnarmedDamage);
		}
		auto* entry = player->GetEquippedEntryData(a_held.left);
		float damage = entry ? player->GetDamage(entry) : 0.0f;
		if (Core::Info(a_held.weapon).ranged) {
			const auto* ammo = player->GetCurrentAmmo();
			// The game's number leaves out the arrow, which grows with skill just like the bow.
			const float bow = std::max(1.0f, static_cast<float>(a_held.form->GetAttackDamage()));
			damage = std::max(damage, bow) * (1.0f + (ammo ? ammo->GetRuntimeData().data.damage : 0.0f) / bow);
		}
		return std::max(damage, 1.0f);
	}

	float RawDamage(const Held& a_held)
	{
		const auto known = learned.find(DamageKey(a_held));
		return PlainDamage(a_held) * (known == learned.end() ? 1.0f : known->second);
	}

	void LearnDamage(const Held& a_held, float a_real)
	{
		const float plain = PlainDamage(a_held);
		SKSE::log::info("damage of {}: expected {:.1f}, was {:.1f}", a_held.name, RawDamage(a_held), a_real);
		learned[DamageKey(a_held)] = std::clamp(a_real / plain, 0.25f, 4.0f);
	}

	void SideDamage(RE::MagicItem* a_spell, RE::Actor* a_target, float a_damage)
	{
		for (const auto* effect : a_spell->effects) {
			const auto* base = effect ? effect->baseEffect : nullptr;
			const auto  second = base ? base->data.secondaryAV : RE::ActorValue::kNone;
			if (Hurts(base) && Applies(effect, a_target) && (second == RE::ActorValue::kMagicka || second == RE::ActorValue::kStamina)) {
				a_target->AsActorValueOwner()->DamageActorValue(second, a_damage * std::fabs(base->data.secondAVWeight));
			}
		}
	}

	// Badly hurt people sink to their knees. Most killing strikes meet them like that.
	static bool IsKneeling(RE::Actor* a_actor) { return a_actor->AsActorState()->GetLifeState() == RE::ACTOR_LIFE_STATE::kBleedout; }

	// These are for two people on the same level.
	bool CanPlayKill(RE::Actor* a_target)
	{
		auto*       player = RE::PlayerCharacter::GetSingleton();
		const auto* person = RE::TESForm::LookupByID<RE::BGSKeyword>(0x00013794);
		const auto* theirs = a_target->AsActorState();
		const char* why = !person || !a_target->HasKeyword(person)                                 ? "it is not a person" :
		                  a_target->IsEssential() || a_target->IsDead()                            ? "it cannot die" :
		                  IsBeast(player)                                                          ? "you are a beast" :
		                  player->IsOnMount() || a_target->IsOnMount()                             ? "someone rides" :
		                  theirs->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal                 ? "it is falling" :
		                  theirs->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal               ? "it is sitting or lying" :
		                  theirs->GetLifeState() != RE::ACTOR_LIFE_STATE::kAlive && !IsKneeling(a_target) ? "it is down" :
		                  a_target->IsInKillMove()                                                 ? "it is in another one" :
		                  std::fabs(a_target->GetPositionZ() - player->GetPositionZ()) >= 40.0f    ? "the ground is not level" :
		                                                                                             nullptr;
		if (why) {
			SKSE::log::info("no kill animation: {}", why);
		}
		return !why;
	}

	bool InKill(RE::Actor* a_target)
	{
		const auto together = [](RE::Actor* a_actor) {
			bool synced = false;
			return a_actor->IsInKillMove() || (a_actor->GetGraphVariableBool("bIsSynced", synced) && synced);
		};
		return together(RE::PlayerCharacter::GetSingleton()) || together(a_target);
	}

	bool PlayKill(RE::Actor* a_target, bool a_behead, std::uint32_t a_pick, std::size_t& a_first)
	{
		// All are in Skyrim.esm or Update.esm.
		static constexpr std::array<RE::FormID, 2> kBlade{ 0x000F469B, 0x000F469D };
		static constexpr std::array<RE::FormID, 2> kHeavy{ 0x000F469A, 0x000F469C };
		static constexpr std::array<RE::FormID, 2> kDual{ 0x000F469F, 0x0100082E };
		static constexpr std::array<RE::FormID, 3> kLong{ 0x000F4687, 0x01000828, 0x01000829 };
		static constexpr std::array<RE::FormID, 2> kGreatHeavy{ 0x01000824, 0x01000825 };
		static constexpr std::array<RE::FormID, 4> kFists{ 0x000F4698, 0x000F9958, 0x01000821, 0x01000822 };
		static constexpr std::array<RE::FormID, 1> kBeheadKnife{ 0x000F465E };
		static constexpr std::array<RE::FormID, 1> kBeheadBlade{ 0x000DEEE0 };
		static constexpr std::array<RE::FormID, 1> kBeheadAxe{ 0x000DEEE2 };
		static constexpr std::array<RE::FormID, 1> kBeheadLong{ 0x000F4680 };
		static constexpr std::array<RE::FormID, 1> kBeheadGreatAxe{ 0x000F4690 };
		using enum Core::Weapon;
		auto*      player = RE::PlayerCharacter::GetSingleton();
		const auto weapon = InHand(player, false).weapon;  // the animations strike with the right hand
		const auto other = InHand(player, true).weapon;
		const bool dual = !a_behead && (weapon == kSword || weapon == kWarAxe || weapon == kMace) && (other == kSword || other == kWarAxe || other == kMace);
		std::span<const RE::FormID> moves;
		switch (weapon) {
		case kDagger:
			moves = a_behead ? std::span<const RE::FormID>(kBeheadKnife) : kBlade;
			break;
		case kSword:
			moves = a_behead ? std::span<const RE::FormID>(kBeheadBlade) : dual ? std::span<const RE::FormID>(kDual) : kBlade;
			break;
		case kWarAxe:
			moves = a_behead ? std::span<const RE::FormID>(kBeheadAxe) : dual ? std::span<const RE::FormID>(kDual) : kHeavy;
			break;
		case kMace:
			moves = dual ? std::span<const RE::FormID>(kDual) : kHeavy;
			break;
		case kGreatsword:
			moves = a_behead ? std::span<const RE::FormID>(kBeheadLong) : kLong;
			break;
		case kBattleaxe:
			moves = a_behead ? std::span<const RE::FormID>(kBeheadGreatAxe) : kGreatHeavy;
			break;
		case kWarhammer:
			moves = kGreatHeavy;
			break;
		case kFist:
			moves = kFists;
			break;
		default:
			SKSE::log::info("no kill animation: none for what is in the right hand");
			return false;
		}
		std::vector<RE::FormID> order;
		if (IsKneeling(a_target)) {
			// The game has its own animations against someone on their knees.
			if (a_behead) {
				order.push_back(weapon == kGreatsword ? 0x000F467F : weapon == kBattleaxe ? 0x000E1727 : 0x000F465D);
			} else if (weapon != kFist) {
				order.push_back(0x000F469E);
			}
		}
		for (std::size_t i = 0; i < moves.size(); ++i) {
			order.push_back(moves[(a_pick + i) % moves.size()]);
		}
		auto* process = player->GetActorRuntimeData().currentProcess;
		// If one does not start, another may.
		for (std::size_t i = a_first; process && i < order.size(); ++i) {
			const auto id = order[i];
			auto*      idle = RE::TESForm::LookupByID<RE::TESIdleForm>(id);
			const bool plays = idle && process->PlayIdle(player, idle, a_target);
			SKSE::log::info("kill animation {:08X} {}: {}, {:.0f} units away, {}", id, idle ? "found" : "missing", plays ? "starts" : "does not start", player->GetPosition().GetDistance(a_target->GetPosition()), IsKneeling(a_target) ? "kneeling" : "standing");
			if (plays) {
				a_first = i + 1;
				return true;
			}
		}
		return false;
	}

	void EndSpell(RE::MagicItem* a_spell, RE::Actor* a_target)
	{
		auto* magic = a_target->AsMagicTarget();
		auto* effects = magic ? magic->GetActiveEffectList() : nullptr;
		if (!effects) {
			return;
		}
		std::vector<RE::ActiveEffect*> ours;
		for (auto* effect : *effects) {
			if (effect && effect->spell == a_spell && effect->caster.get().get() == RE::PlayerCharacter::GetSingleton()) {
				ours.push_back(effect);
			}
		}
		for (auto* effect : ours) {
			effect->Dispel(true);
		}
	}

	bool IsSpray(const RE::MagicItem* a_spell) { return a_spell && a_spell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration; }

	float SpellReach(RE::MagicItem* a_spell)
	{
		float reach = 0.0f;
		for (const auto* effect : a_spell->effects) {
			const auto* base = effect ? effect->baseEffect : nullptr;
			if (base && base->data.projectileBase && (Affects(base) || base->data.primaryAV == RE::ActorValue::kHealth)) {
				reach = std::max(reach, base->data.projectileBase->data.range);
			}
		}
		// Some, such as Soul Trap, have a limit of their own, in feet.
		if (const float feet = a_spell->GetRange(); feet > 0.0f && a_spell->GetDelivery() == RE::MagicSystem::Delivery::kTargetActor) {
			reach = reach > 0.0f ? std::min(reach, feet * 21.3f) : feet * 21.3f;
		} else if (reach <= 0.0f) {
			reach = 1e5f;  // no limit but that of VATS
		}
		return reach * 0.95f;
	}

	static RE::MagicSystem::CastingSource Source(bool a_left) { return a_left ? RE::MagicSystem::CastingSource::kLeftHand : RE::MagicSystem::CastingSource::kRightHand; }

	RE::MagicCaster::State CastState(bool a_left)
	{
		const auto* caster = RE::PlayerCharacter::GetSingleton()->GetMagicCaster(Source(a_left));
		return caster ? caster->state.get() : RE::MagicCaster::State::kNone;
	}

	bool CastNow(RE::MagicItem* a_spell, RE::Actor* a_target, bool a_left, bool a_paid)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* caster = player->GetMagicCaster(Source(a_left));
		const float cost = a_paid ? 0.0f : a_spell->CalculateMagickaCost(player);
		if (!caster || player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kMagicka) < cost) {
			return false;
		}
		player->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kMagicka, cost);
		caster->CastSpellImmediate(a_spell, false, a_target, 1.0f, false, 0.0f, player);
		return true;
	}

	Core::Weapon Kind(const RE::TESObjectWEAP* weapon)
	{
		using Type = RE::WEAPON_TYPE;
		if (!weapon) {
			return Core::Weapon::kNone;
		}
		switch (weapon->GetWeaponType()) {
		case Type::kHandToHandMelee:
			return Core::Weapon::kFist;
		case Type::kOneHandDagger:
			return Core::Weapon::kDagger;
		case Type::kOneHandSword:
			return Core::Weapon::kSword;
		case Type::kOneHandAxe:
			return Core::Weapon::kWarAxe;
		case Type::kOneHandMace:
			return Core::Weapon::kMace;
		case Type::kTwoHandSword:
			return Core::Weapon::kGreatsword;
		case Type::kTwoHandAxe:
			return weapon->HasKeywordString("WeapTypeWarhammer") ? Core::Weapon::kWarhammer : Core::Weapon::kBattleaxe;
		case Type::kBow:
			return Core::Weapon::kBow;
		case Type::kCrossbow:
			return Core::Weapon::kCrossbow;
		default:
			return Core::Weapon::kNone;
		}
	}

	float WeaponSkill(RE::Actor* a_actor, const Held& a_held)
	{
		const auto a_weapon = a_held.weapon;
		if (a_weapon == Core::Weapon::kClaws) {
			return std::clamp(30.0f + static_cast<float>(a_actor->GetLevel()), 30.0f, 100.0f);  // no skill of their own; they grow with the level
		}
		auto value = RE::ActorValue::kOneHanded;
		if (a_weapon == Core::Weapon::kSpell) {
			const auto* spell = a_held.magic;
			value = spell ? spell->GetAssociatedSkill() : RE::ActorValue::kNone;
			if (value == RE::ActorValue::kNone) {
				value = RE::ActorValue::kDestruction;
			}
		} else if (Core::Info(a_weapon).ranged) {
			value = RE::ActorValue::kArchery;
		} else if (a_weapon == Core::Weapon::kGreatsword || a_weapon == Core::Weapon::kBattleaxe || a_weapon == Core::Weapon::kWarhammer) {
			value = RE::ActorValue::kTwoHanded;
		}
		return a_actor->AsActorValueOwner()->GetActorValue(value);
	}

	bool IsHumanoid(RE::Actor* a_actor)
	{
		for (const auto& limb : Core::kLimbs) {
			if (!a_actor->GetNodeByName(limb.aimNodes[0])) {
				return false;
			}
		}
		return true;
	}

	Core::Anatomy AnatomyOf(RE::Actor* a_actor)
	{
		// Looking up a hundred bone names is too slow for every frame, so each body is remembered.
		struct Known
		{
			const void*   body;
			Core::Anatomy anatomy;
		};
		static std::mutex                            lock;
		static std::unordered_map<RE::FormID, Known> known;

		const void* body = a_actor ? a_actor->Get3D(false) : nullptr;
		if (!body) {
			return {};
		}
		std::scoped_lock guard(lock);
		if (const auto it = known.find(a_actor->GetFormID()); it != known.end() && it->second.body == body) {
			return it->second.anatomy;
		}
		if (known.size() > 200) {
			known.clear();
		}
		const auto anatomy = Core::AnatomyOf([&](const char* a_bone) { return a_actor->GetNodeByName(a_bone) != nullptr; });
		known[a_actor->GetFormID()] = { body, anatomy };
		SKSE::log::info("{} ({:08X}): body type {}, {} limbs", a_actor->GetName(), a_actor->GetFormID(), static_cast<int>(anatomy.body),
			std::ranges::count_if(anatomy.parts, [](const auto* a_part) { return a_part != nullptr; }));
		return anatomy;
	}

	std::string_view LimbName(RE::Actor* a_actor, Core::Limb a_limb) { return Core::LimbName(AnatomyOf(a_actor).body, a_limb); }

	bool IsBoss(RE::Actor* a_actor)
	{
		const auto* extra = a_actor->extraList.GetByType<RE::ExtraLocationRefType>();
		return extra && extra->locRefType && extra->locRefType->GetFormID() == kBossRefType;
	}

	bool IsCuttable(RE::Actor* a_actor)
	{
		const auto* base = a_actor->GetActorBase();
		return base && base->Bleeds() && !a_actor->IsChild() && !a_actor->IsEssential() && !a_actor->IsPlayerTeammate() && IsHumanoid(a_actor);
	}

	RE::NiPoint3 Eye(RE::Actor* a_actor)
	{
		// The player's own head bone is no guide: in first person it is not where the view is, and
		// it moves when the view turns, so aiming by it chases itself.
		if (a_actor->IsPlayerRef()) {
			const auto* camera = RE::PlayerCamera::GetSingleton();
			const auto* view = RE::Main::WorldRootCamera();
			if (camera && view && camera->IsInFirstPerson()) {
				return view->world.translate;
			}
			return a_actor->GetPosition() + RE::NiPoint3{ 0.0f, 0.0f, a_actor->IsSneaking() ? 75.0f : 115.0f };
		}
		if (const auto* head = a_actor->GetNodeByName("NPC Head [Head]")) {
			return head->world.translate;
		}
		return a_actor->GetPosition() + RE::NiPoint3{ 0.0f, 0.0f, 110.0f };
	}

	std::optional<Core::Limb> StruckLimb(RE::Actor* a_actor, const RE::NiPoint3& a_point, float& a_distance)
	{
		const auto                anatomy = AnatomyOf(a_actor);
		const float               kNear = anatomy.body == Core::Body::kPerson ? 45.0f : 90.0f;  // creatures are thicker
		std::optional<Core::Limb> best;
		a_distance = kNear;
		for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
			std::optional<RE::NiPoint3> before;
			if (!anatomy.parts[i]) {
				continue;
			}
			for (const auto* name : anatomy.parts[i]->bones) {
				const auto* node = name ? a_actor->GetNodeByName(name) : nullptr;
				if (!node) {
					continue;
				}
				// The joints and the middle of the bones between them.
				const auto at = node->world.translate;
				const auto gap = before ? std::min(at.GetDistance(a_point), ((at + *before) * 0.5f).GetDistance(a_point)) : at.GetDistance(a_point);
				if (gap < a_distance) {
					a_distance = gap;
					best = static_cast<Core::Limb>(i);
				}
				before = at;
			}
		}
		return best;
	}

	RE::NiPoint3 LimbPosition(RE::Actor* a_actor, Core::Limb a_limb)
	{
		const auto  anatomy = AnatomyOf(a_actor);
		const auto* part = anatomy.parts[Core::Index(a_limb)];
		if (const auto* node = part ? a_actor->GetNodeByName(part->bones[0]) : nullptr) {
			return node->world.translate;
		}
		return a_actor->GetPosition() + RE::NiPoint3{ 0.0f, 0.0f, 0.5f * a_actor->GetHeight() };
	}

	bool ClearLine(const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, RE::Actor* a_one, RE::Actor* a_other)
	{
		auto*       tes = RE::TES::GetSingleton();
		const float scale = RE::bhkWorld::GetWorldScale();
		if (!tes) {
			return false;
		}
		RE::CFilter filter{};
		a_one->GetCollisionFilterInfo(filter);
		filter.SetCollisionLayer(RE::COL_LAYER::kLOS);
		RE::bhkPickData pick;
		pick.rayInput.from = RE::hkVector4(a_from.x * scale, a_from.y * scale, a_from.z * scale, 0.0f);
		pick.rayInput.to = RE::hkVector4(a_to.x * scale, a_to.y * scale, a_to.z * scale, 0.0f);
		pick.rayInput.filterInfo = filter;
		auto* object = tes->Pick(pick);
		if (!pick.rayOutput.HasHit()) {
			return true;
		}
		const auto* hit = object ? RE::TESObjectREFR::FindReferenceFor3D(object) : nullptr;
		return hit && (hit == a_one || hit == a_other);
	}

	float Visibility(RE::Actor* a_viewer, RE::Actor* a_target, Core::Limb a_limb)
	{
		const auto from = Eye(a_viewer);
		const auto isOpen = [&](const RE::NiPoint3& a_to) { return ClearLine(from, a_to, a_viewer, a_target); };

		const auto  anatomy = AnatomyOf(a_target);
		const auto* part = anatomy.parts[Core::Index(a_limb)];

		int points = 0;
		int open = 0;
		for (const auto* name : part ? part->bones : Core::Bones{}) {
			const auto* node = name ? a_target->GetNodeByName(name) : nullptr;
			if (node) {
				++points;
				open += isOpen(node->world.translate) ? 1 : 0;
			}
		}
		if (points == 0) {
			return isOpen(LimbPosition(a_target, a_limb)) ? 1.0f : 0.0f;
		}
		return static_cast<float>(open) / static_cast<float>(points);
	}

	std::optional<Core::Point> OnScreen(const RE::NiPoint3& a_world)
	{
		auto* camera = RE::Main::WorldRootCamera();
		float x = 0.0f, y = 0.0f, z = 0.0f;
		if (!camera || !camera->WorldPtToScreenPt3(a_world, x, y, z, 1e-5f) || z < 0.0f) {
			return std::nullopt;
		}
		return Core::Point{ x, 1.0f - y };
	}

	float PlayerDamageMult()
	{
		constexpr std::array names{ "fDiffMultHPByPCVE", "fDiffMultHPByPCE", "fDiffMultHPByPCN", "fDiffMultHPByPCH", "fDiffMultHPByPCVH", "fDiffMultHPByPCL" };
		const auto           difficulty = RE::PlayerCharacter::GetSingleton()->GetGameStatsData().difficulty;
		if (difficulty < 0 || difficulty >= static_cast<std::int32_t>(names.size())) {
			return 1.0f;
		}
		return std::max(0.01f, GameSetting(names[static_cast<std::size_t>(difficulty)], 1.0f));
	}

	float Health(RE::Actor* a_actor) { return a_actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth); }

	float MaxHealth(RE::Actor* a_actor) { return std::max(1.0f, a_actor->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kHealth)); }

	float ArmorRating(RE::Actor* a_actor) { return std::max(0.0f, a_actor->CalcArmorRating()); }

	float ArmorStops(RE::Actor* a_actor)
	{
		return Core::ArmorStops(ArmorRating(a_actor), std::max(0.0f, a_actor->GetArmorBaseFactorSum()), GameSetting("fArmorScalingFactor", 0.12f), GameSetting("fMaxArmorRating", 80.0f));
	}

	LimbArmor ArmorOf(RE::Actor* a_actor)
	{
		using Slot = RE::BGSBipedObjectForm::BipedObjectSlot;
		const float total = ArmorRating(a_actor);
		const float overall = ArmorStops(a_actor);
		LimbArmor   out;
		out.rating.fill(total);
		out.stops.fill(overall);
		if (!GetSettings().limbArmor || total <= 0.0f) {
			return out;
		}
		// A piece that covers several places, such as a robe with gloves, is divided over them.
		struct Place
		{
			float Core::Worn::*part;
			float              share;
			std::array<Slot, 3> slots;
		};
		constexpr std::array kPlaces{
			Place{ &Core::Worn::head, 0.25f, { Slot::kHead, Slot::kHair, Slot::kCirclet } },
			Place{ &Core::Worn::torso, 0.41667f, { Slot::kBody, Slot::kBody, Slot::kBody } },
			Place{ &Core::Worn::hands, 0.16667f, { Slot::kHands, Slot::kForearms, Slot::kHands } },
			Place{ &Core::Worn::feet, 0.16667f, { Slot::kFeet, Slot::kCalves, Slot::kFeet } },
		};
		std::vector<RE::TESObjectARMO*> seen;
		Core::Worn                      worn;
		const auto*                     shield = a_actor->GetWornArmor(Slot::kShield);
		if (shield) {
			worn.shield = shield->armorRating / 100.0f;
		}
		for (const auto& place : kPlaces) {
			for (const auto slot : place.slots) {
				auto* piece = a_actor->GetWornArmor(slot);
				if (!piece || piece == shield || std::ranges::contains(seen, piece)) {
					continue;
				}
				seen.push_back(piece);
				const auto covers = [&](const Place& a_place) { return std::ranges::any_of(a_place.slots, [&](Slot a_slot) { return piece->HasPartOf(a_slot); }); };
				float      shares = 0.0f;
				for (const auto& other : kPlaces) {
					shares += covers(other) ? other.share : 0.0f;
				}
				for (const auto& other : kPlaces) {
					if (shares > 0.0f && covers(other)) {
						worn.*other.part += piece->armorRating / 100.0f * other.share / shares;
					}
				}
			}
		}
		// The base value of people already contains what they wear, so only spells such as Oakflesh count
		// as protection everywhere. Whoever wears nothing has one value for the whole body.
		const float natural = std::max(0.0f, a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kDamageResist));
		out.rating = Core::LimbArmor(total, natural, worn);
		// Each worn piece also stops a little by itself; a bare limb gets nothing from that.
		const float pieces = std::max(0.0f, a_actor->GetArmorBaseFactorSum());
		for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
			out.stops[i] = Core::ArmorStops(out.rating[i], out.rating[i] >= 1.0f ? pieces : 0.0f, GameSetting("fArmorScalingFactor", 0.12f), GameSetting("fMaxArmorRating", 80.0f));
		}
		return out;
	}

	bool AnyOtherEnemy(RE::Actor* a_player, RE::Actor* a_except)
	{
		auto* lists = RE::ProcessLists::GetSingleton();
		if (!lists) {
			return false;
		}
		for (const auto& handle : lists->highActorHandles) {
			const auto actor = handle.get();
			if (actor && actor.get() != a_except && actor.get() != a_player && !actor->IsDead() && actor->IsInCombat() && actor->IsHostileToActor(a_player)) {
				return true;
			}
		}
		return false;
	}

	namespace
	{
		struct Turn
		{
			float yaw{ 0.0f };
			float pitch{ 0.0f };
		};

		// What is still missing until the player looks at the point, in radians.
		Turn Missing(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point)
		{
			const auto  delta = a_point - Eye(a_player);
			const float flat = std::hypot(delta.x, delta.y);
			if (flat < 1.0f) {
				return {};
			}
			return { std::remainder(std::atan2(delta.x, delta.y) - a_player->data.angle.z, 6.2831853f), -std::atan2(delta.z, flat) - a_player->data.angle.x };
		}
	}

	namespace
	{
		// The same commands the game gives itself when the attack button is used.
		bool Act(RE::FormID a_action, const char* a_event)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			auto* action = RE::TESForm::LookupByID<RE::BGSAction>(a_action);
			bool  accepted = false;
			if (action) {
				const std::unique_ptr<RE::TESActionData> data(RE::TESActionData::Create());
				if (data) {
					data->source = RE::NiPointer<RE::TESObjectREFR>(player);
					data->action = action;
					using func_t = bool(RE::TESActionData*);
					static REL::Relocation<func_t> perform{ RELOCATION_ID(40551, 41557) };
					accepted = perform(data.get());
				}
			}
			const bool animated = !accepted && player->NotifyAnimationGraph(a_event);
			SKSE::log::info("attack command {:X}: {}, attack state {}", a_action, accepted ? "accepted" : animated ? "refused, animation asked directly" : "refused",
				static_cast<int>(player->AsActorState()->GetAttackState()));
			return accepted || animated;
		}
	}

	bool DropWeapon(RE::Actor* a_actor)
	{
		auto* weapon = HeldWeaponForm(a_actor);
		if (!weapon || !weapon->GetPlayable() || !a_actor->Is3DLoaded()) {
			return false;
		}
		// Actor::DropObject. CommonLib's own version hands over the actor and the place for the answer
		// in the wrong order, which crashes the game.
		using func_t = RE::ObjectRefHandle*(RE::Actor*, RE::ObjectRefHandle*, const RE::TESBoundObject*, RE::ExtraDataList*, std::int32_t, const RE::NiPoint3*, const RE::NiPoint3*);
		const auto*         table = *reinterpret_cast<const std::uintptr_t* const*>(a_actor);
		RE::ObjectRefHandle dropped;
		reinterpret_cast<func_t*>(table[0xCB])(a_actor, std::addressof(dropped), weapon, nullptr, 1, nullptr, nullptr);
		const auto on_ground = dropped.get();
		SKSE::log::info("{:08X}: dropped {} ({:08X})", a_actor->GetFormID(), weapon->GetName(), on_ground ? on_ground->GetFormID() : 0);
		return on_ground != nullptr;
	}

	bool StartAttack(bool a_left) { return a_left ? Act(0x13004, "attackStartLeftHand") : Act(0x13005, "attackStart"); }  // ActionLeftAttack, ActionRightAttack
	bool ReleaseArrow() { return Act(0x13454, "attackRelease"); }  // ActionRightRelease

	void CancelAttack(bool a_left)
	{
		const auto state = RE::PlayerCharacter::GetSingleton()->AsActorState()->GetAttackState();
		if (state == RE::ATTACK_STATE_ENUM::kBowDraw || state == RE::ATTACK_STATE_ENUM::kBowAttached || state == RE::ATTACK_STATE_ENUM::kBowDrawn) {
			Act(0x13456, "attackStop");  // ActionRightInterrupt
		}
		using Cast = RE::MagicCaster::State;
		if (const auto cast = CastState(a_left); InHand(RE::PlayerCharacter::GetSingleton(), a_left).magic && (cast == Cast::kRequested || cast == Cast::kCharge || cast == Cast::kReady)) {
			Act(a_left ? 0x13453 : 0x13456, "attackStop");  // ActionLeftInterrupt, ActionRightInterrupt
			if (auto* caster = RE::PlayerCharacter::GetSingleton()->GetMagicCaster(Source(a_left))) {
				caster->InterruptCast(true);
			}
		}
	}

	float DegreesOff(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point)
	{
		const auto turn = Missing(a_player, a_point);
		return std::hypot(turn.yaw, turn.pitch) * 57.29578f;
	}

	void TurnTowards(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_point, float a_share)
	{
		const auto  turn = Missing(a_player, a_point);
		const float share = std::clamp(a_share, 0.0f, 1.0f);
		a_player->SetHeading(a_player->data.angle.z + turn.yaw * share);
		a_player->SetLooking(a_player->data.angle.x + turn.pitch * share);

		auto* camera = RE::PlayerCamera::GetSingleton();
		if (camera && camera->IsInThirdPerson()) {
			auto* state = static_cast<RE::ThirdPersonState*>(camera->currentState.get());
			state->freeRotation.x *= 1.0f - share;
		}
	}
}
