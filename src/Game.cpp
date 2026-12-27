#include "Game.h"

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

	RE::TESObjectWEAP* HeldWeaponForm(RE::Actor* a_actor)
	{
		auto* object = a_actor ? a_actor->GetEquippedObject(false) : nullptr;
		return object ? object->As<RE::TESObjectWEAP>() : nullptr;
	}

	Core::Weapon HeldWeapon(RE::Actor* a_actor) { return Kind(HeldWeaponForm(a_actor)); }

	Core::Weapon Kind(const RE::TESObjectWEAP* weapon)
	{
		using Type = RE::WEAPON_TYPE;
		if (!weapon) {
			return Core::Weapon::kNone;
		}
		switch (weapon->GetWeaponType()) {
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

	float WeaponSkill(RE::Actor* a_actor, Core::Weapon a_weapon)
	{
		auto value = RE::ActorValue::kOneHanded;
		if (Core::Info(a_weapon).ranged) {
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

	bool StartAttack() { return Act(0x13005, "attackStart"); }     // ActionRightAttack
	bool ReleaseArrow() { return Act(0x13454, "attackRelease"); }  // ActionRightRelease

	void CancelAttack()
	{
		const auto state = RE::PlayerCharacter::GetSingleton()->AsActorState()->GetAttackState();
		if (state == RE::ATTACK_STATE_ENUM::kBowDraw || state == RE::ATTACK_STATE_ENUM::kBowAttached || state == RE::ATTACK_STATE_ENUM::kBowDrawn) {
			Act(0x13456, "attackStop");  // ActionRightInterrupt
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
