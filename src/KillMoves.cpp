#include "KillMoves.h"

#include "Game.h"

namespace VATS::KillMoves
{
	namespace
	{
		using Moves = std::span<const RE::FormID>;
		using enum Core::Weapon;

// Made from the masters of the game by a script: forms of the idle animations for two.
		constexpr auto kBlade = std::to_array<RE::FormID>({ 0x000F469B, 0x000F469D, 0x01000834, 0x01000835, 0x01000836, 0x01000837 });
		constexpr auto kHeavy = std::to_array<RE::FormID>({ 0x000F469A, 0x000F469C });
		constexpr auto kDual = std::to_array<RE::FormID>({ 0x000F469F, 0x0100082E, 0x0100082F });
		constexpr auto kLong = std::to_array<RE::FormID>({ 0x000F4687, 0x01000828, 0x01000829, 0x0100082A });
		constexpr auto kGreatHeavy = std::to_array<RE::FormID>({ 0x0010D972, 0x01000824, 0x01000825 });
		constexpr auto kFists = std::to_array<RE::FormID>({ 0x000F4698, 0x000F9958, 0x01000820, 0x01000821 });
		constexpr auto kShieldBlade = std::to_array<RE::FormID>({ 0x01000838, 0x00055705 });
		constexpr auto kShieldHeavy = std::to_array<RE::FormID>({ 0x01000832 });
		constexpr auto kBeheadKnife = std::to_array<RE::FormID>({ 0x000F465E });
		constexpr auto kBeheadBlade = std::to_array<RE::FormID>({ 0x000DEEE0, 0x000F465E });
		constexpr auto kBeheadAxe = std::to_array<RE::FormID>({ 0x000DEEE2, 0x000F465E });
		constexpr auto kBeheadDual = std::to_array<RE::FormID>({ 0x000F46A0, 0x000F465E });
		constexpr auto kBeheadLong = std::to_array<RE::FormID>({ 0x000F4680 });
		constexpr auto kBeheadGreatAxe = std::to_array<RE::FormID>({ 0x000F4690 });
		constexpr auto kKneel = std::to_array<RE::FormID>({ 0x000F469E });
		constexpr auto kKneelBehead = std::to_array<RE::FormID>({ 0x000F465D });
		constexpr auto kKneelBeheadLong = std::to_array<RE::FormID>({ 0x000F467F });
		constexpr auto kKneelBeheadGreatAxe = std::to_array<RE::FormID>({ 0x000E1727 });
		constexpr auto kKneelGiant = std::to_array<RE::FormID>({ 0x000F466B });
		constexpr auto kBehindBlade = std::to_array<RE::FormID>({ 0x000F465A });
		constexpr auto kBehindLong = std::to_array<RE::FormID>({ 0x0100081E });
		constexpr auto kBehindGreatHeavy = std::to_array<RE::FormID>({ 0x0100081D });
		constexpr auto kBehindFists = std::to_array<RE::FormID>({ 0x0100081B });
		constexpr auto kSneakBlade = std::to_array<RE::FormID>({ 0x000F4679 });
		constexpr auto kSneakFists = std::to_array<RE::FormID>({ 0x01000815, 0x01000816 });
		constexpr auto kWerewolf = std::to_array<RE::FormID>({ 0x0010D17D, 0x0010D17E, 0x0010D17A, 0x0010D17C });
		constexpr auto kLordFront = std::to_array<RE::FormID>({ 0x02010D95 });
		constexpr auto kLordBack = std::to_array<RE::FormID>({ 0x02010D96 });

		struct Creature
		{
			std::array<RE::FormID, 4> races;
			std::array<RE::FormID, 3> blade;  // one hand
			std::array<RE::FormID, 3> heavy;  // axe or mace
			std::array<RE::FormID, 2> greatsword;
			std::array<RE::FormID, 2> greatHeavy;
		};
		constexpr auto kCreatures = std::to_array<Creature>({
			{ { 0x0001320A, 0x0200C5F0, 0x02003D02 }, { 0x000F4677, 0x000F4678 }, { 0x000F4677, 0x000F4678 }, { 0x000F468B, 0x000F468C }, { 0x000F4697 } },  // wolves and death hounds
			{ { 0x000131E8, 0x000131E7, 0x000131E9 }, { 0x000F465B, 0x000F465C }, { 0x000F465B, 0x000F465C }, { 0x000F467D, 0x000F467E }, { 0x000F4691 } },  // bears
			{ { 0x00013200, 0x00013202, 0x0200D0B6 }, { 0x000F4670, 0x000F466E, 0x000F466F }, { 0x000F466F }, { 0x000F467A, 0x000F467B }, { 0x000F468D } },  // sabre cats
			{ { 0x00013205, 0x00013206, 0x020117F5, 0x020117F4 }, { 0x000F4675, 0x000F4676 }, { 0x000F4676 }, { 0x000F4689, 0x000F468A }, { 0x000F4696 } },  // trolls
			{ { 0x000131F9 }, { 0x000F4669, 0x000F466A }, { 0x000F466A }, { 0x000F4684 }, { 0x000F4694 } },  // giants
			{ { 0x000131F8, 0x00053477 }, { 0x000BD6DD, 0x000BD6DE }, { 0x000BD6DE }, { 0x000F467C }, { 0x000F468E } },  // spiders
			{ { 0x00000D53 }, { 0x000F4662, 0x000F4663 }, { 0x000F4664, 0x000F4663 }, { 0x000F62A6 }, { 0x000F62A7 } },  // draugr
			{ { 0x000131F4 }, { 0x000F4666, 0x000F4667, 0x000F4668 }, { 0x000F4667, 0x000F4668 }, { 0x000F4682, 0x000F4683 }, { 0x000B8592 } },  // Falmer
			{ { 0x000131FB }, { 0x000F466C, 0x000F466D }, { 0x000F466C }, { 0x000F4685 }, { 0x000C19B9 } },  // hagravens
			{ { 0x00013204 }, { 0x000F4672 }, { 0x000F4671, 0x000F4672 }, { 0x000F4686 }, { 0x000F468F } },  // spriggans
			{ { 0x000131F1 }, { 0x000F4673, 0x000F4674 }, { 0x000F4673 }, { 0x000F4688 }, { 0x000D0797 } },  // Dwarven centurions
			{ { 0x00012E82 }, { 0x000F4661, 0x000F4660 }, { 0x000F4660 }, { 0x000F4681 }, { 0x000F4692, 0x000F4693 } },  // dragons
			{ { 0x0200A2C6, 0x02010D00, 0x02019D86 }, { 0x02013B70, 0x02013B71 }, { 0x02013B71 }, { 0x02013B72 }, { 0x02013B73 } },  // gargoyles
			{ { 0x020051FB }, { 0x02012D42, 0x02012D41 }, { 0x02012D42, 0x02012D41 }, { 0x02012D43 }, { 0x02012D44 } },  // chaurus hunters
			{ { 0x0402B014 }, { 0x04030CAE }, { 0x04030CAE }, { 0x04030CAF }, { 0x04030CB0 } },  // Dwarven ballistas
			{ { 0x04014495 }, { 0x04030CAA }, { 0x04030CAA }, { 0x04030CAB }, { 0x04030CAC } },  // lurkers
			{ { 0x04024038 }, { 0x04030C96, 0x04030C97 }, { 0x04030C97 }, { 0x04030C98 }, { 0x04030C99 } },  // boars
			{ { 0x0401B658 }, { 0x04030C90, 0x04030C91 }, { 0x04030C91 }, { 0x04030C92 }, { 0x04030C93 } },  // ash hoppers
			{ { 0x04017F44 }, { 0x040274F2, 0x040274F3 }, { 0x040274F3 }, { 0x040274F4 }, { 0x040274F5 } },  // rieklings
		});

		constexpr RE::FormID kLordRace = 0x0200283A;

		RE::Actor* Player() { return RE::PlayerCharacter::GetSingleton(); }

		// Badly hurt people sink to their knees. Most killing strikes meet them like that.
		bool IsKneeling(RE::Actor* a_actor) { return a_actor->AsActorState()->GetLifeState() == RE::ACTOR_LIFE_STATE::kBleedout; }

		bool IsPerson(RE::Actor* a_actor)
		{
			const auto* person = RE::TESForm::LookupByID<RE::BGSKeyword>(0x00013794);
			return person && a_actor->HasKeyword(person);
		}

		const Creature* CreatureOf(RE::Actor* a_actor)
		{
			const auto* race = a_actor->GetRace();
			const auto  id = race ? race->GetFormID() : 0;
			const auto  found = std::ranges::find_if(kCreatures, [&](const Creature& a_one) { return id != 0 && std::ranges::contains(a_one.races, id); });
			return found == kCreatures.end() ? nullptr : &*found;
		}

		bool IsBehind(RE::Actor* a_target)
		{
			const auto  way = Player()->GetPosition() - a_target->GetPosition();
			const float off = std::remainder(std::atan2(way.x, way.y) - a_target->data.angle.z, 6.2831853f);
			return std::fabs(off) > 1.5707963f;
		}

		bool IsShield()
		{
			const auto* held = Player()->GetEquippedObject(true);
			return held && held->Is(RE::FormType::Armor);
		}

		// Everything that fits what the player holds, who is struck, and from where.
		Moves Fitting(RE::Actor* a_target, bool a_behead)
		{
			const auto weapon = Game::InHand(Player(), false).weapon;  // the animations strike with the right hand
			const auto other = Game::InHand(Player(), true).weapon;
			const bool blade = weapon == kDagger || weapon == kSword;
			const bool heavy = weapon == kWarAxe || weapon == kMace;
			const bool great = weapon == kBattleaxe || weapon == kWarhammer;
			const bool behind = IsBehind(a_target);
			const bool person = IsPerson(a_target);

			if (weapon == kClaws) {
				const auto* race = Player()->GetRace();
				const auto  id = race ? race->GetFormID() : 0;
				if (!person || IsKneeling(a_target)) {
					return {};
				}
				return id == 0x000CDD84 ? Moves(kWerewolf) : id != kLordRace ? Moves() : behind ? Moves(kLordBack) : Moves(kLordFront);
			}
			if (weapon == kFist && other != kFist) {
				return {};  // the armed hand strikes, and the animations are for the right one
			}
			if (const auto* creature = CreatureOf(a_target)) {
				if (behind) {
					return {};
				}
				if (IsKneeling(a_target)) {
					return creature->races[0] == 0x000131F9 && (heavy || weapon == kSword) ? Moves(kKneelGiant) : Moves();
				}
				return blade ? Moves(creature->blade) : heavy ? Moves(creature->heavy) : weapon == kGreatsword ? Moves(creature->greatsword) : great ? Moves(creature->greatHeavy) : Moves();
			}
			if (!person) {
				return {};
			}
			if (IsKneeling(a_target)) {
				if (a_behead) {
					return weapon == kGreatsword ? Moves(kKneelBeheadLong) : weapon == kBattleaxe ? Moves(kKneelBeheadGreatAxe) : Moves(kKneelBehead);
				}
				if (weapon != kFist) {
					return kKneel;
				}
			} else if (behind) {
				if (Player()->IsSneaking() && Game::SneakBonus(Game::InHand(Player(), false), a_target) > 1.0f && (blade || weapon == kFist)) {
					return blade ? Moves(kSneakBlade) : Moves(kSneakFists);
				}
				return blade ? Moves(kBehindBlade) : weapon == kGreatsword ? Moves(kBehindLong) : great ? Moves(kBehindGreatHeavy) : weapon == kFist && other == kFist ? Moves(kBehindFists) : Moves();
			}
			const bool dual = (blade || heavy) && (other == kSword || other == kDagger || other == kWarAxe || other == kMace);
			if (a_behead) {
				return weapon == kGreatsword ? Moves(kBeheadLong) : weapon == kBattleaxe ? Moves(kBeheadGreatAxe) : dual && other != kMace ? Moves(kBeheadDual) : weapon == kDagger ? Moves(kBeheadKnife) :
				       weapon == kWarAxe                                                                                                                                ? Moves(kBeheadAxe) :
				                                                                                                                                                          Moves(kBeheadBlade);
			}
			return dual ? Moves(kDual) : blade ? Moves(kBlade) : heavy ? Moves(kHeavy) : weapon == kGreatsword ? Moves(kLong) : great ? Moves(kGreatHeavy) : weapon == kFist ? Moves(kFists) : Moves();
		}
	}

	bool CanPlay(RE::Actor* a_target)
	{
		auto*       player = Player();
		const auto* theirs = a_target->AsActorState();
		const float step = CreatureOf(a_target) ? 70.0f : 40.0f;
		const char* why = a_target->IsEssential() || a_target->IsDead()                                        ? "it cannot die" :
		                  player->IsOnMount() || a_target->IsOnMount()                                         ? "someone rides" :
		                  theirs->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal                             ? "it is falling" :
		                  theirs->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal                           ? "it is sitting or lying" :
		                  theirs->GetLifeState() != RE::ACTOR_LIFE_STATE::kAlive && !IsKneeling(a_target)      ? "it is down" :
		                  IsRunning(a_target)                                                                  ? "another one is running" :
		                  CreatureOf(a_target) && CreatureOf(a_target)->races[0] == 0x00012E82 && theirs->IsFlying() ? "it is flying" :
		                  std::fabs(a_target->GetPositionZ() - player->GetPositionZ()) >= step                 ? "the ground is not level" :
		                  Fitting(a_target, false).empty()                                                     ? "the game has none for this" :
		                                                                                                         nullptr;
		if (why) {
			SKSE::log::info("no kill animation: {}{}{}", why, IsBehind(a_target) ? ", from behind" : "", IsKneeling(a_target) ? ", kneeling" : "");
		}
		return !why;
	}

	bool CanBehead(RE::Actor* a_target)
	{
		const auto weapon = Game::InHand(Player(), false).weapon;
		return (weapon == kDagger || weapon == kSword || weapon == kWarAxe || weapon == kGreatsword || weapon == kBattleaxe) && IsPerson(a_target) && !CreatureOf(a_target) &&
		       (IsKneeling(a_target) || !IsBehind(a_target));
	}

	bool IsRunning(RE::Actor* a_target)
	{
		const auto together = [](RE::Actor* a_actor) {
			bool synced = false;
			return a_actor->IsInKillMove() || (a_actor->GetGraphVariableBool("bIsSynced", synced) && synced);
		};
		return together(Player()) || together(a_target);
	}

	bool Play(RE::Actor* a_target, bool a_behead, std::uint32_t a_pick, std::size_t& a_first)
	{
		std::vector<RE::FormID> order;
		const auto              add = [&](Moves a_moves) {
			std::vector<RE::FormID> some;
			std::ranges::copy_if(a_moves, std::back_inserter(some), [](RE::FormID a_id) { return a_id != 0; });
			for (std::size_t i = 0; i < some.size(); ++i) {
				order.push_back(some[(a_pick + i) % some.size()]);
			}
		};
		const auto weapon = Game::InHand(Player(), false).weapon;
		const bool front = IsPerson(a_target) && !CreatureOf(a_target) && !IsBehind(a_target) && !IsKneeling(a_target);
		const bool blade = weapon == kDagger || weapon == kSword;
		// One in three with a shield uses it.
		if (front && !a_behead && IsShield() && a_pick % 3 == 0 && (blade || weapon == kWarAxe || weapon == kMace)) {
			add(blade ? Moves(kShieldBlade) : Moves(kShieldHeavy));
		}
		add(Fitting(a_target, a_behead));
		if (IsKneeling(a_target) && IsPerson(a_target) && a_behead) {
			add(kKneel);
		}

		auto* process = Player()->GetActorRuntimeData().currentProcess;
		// If one does not start, another may.
		for (std::size_t i = a_first; process && i < order.size(); ++i) {
			auto*      idle = RE::TESForm::LookupByID<RE::TESIdleForm>(order[i]);
			// Some have a condition with a chance, so ask those more than once.
			const int  most = idle && idle->conditions.head ? 40 : 1;
			bool       plays = false;
			int        asked = 0;
			while (idle && !plays && asked < most) {
				plays = process->PlayIdle(Player(), idle, a_target);
				++asked;
			}
			SKSE::log::info("kill animation {:08X} {} {}: {} (asked {}), {:.0f} units away, {}{}{}", order[i], idle ? idle->animEventName.c_str() : "", idle ? "found" : "missing", plays ? "starts" : "does not start",
				asked, Player()->GetPosition().GetDistance(a_target->GetPosition()), IsKneeling(a_target) ? "kneeling" : "standing", IsBehind(a_target) ? ", from behind" : "",
				Player()->IsSneaking() ? ", sneaking" : "");
			if (plays) {
				a_first = i + 1;
				return true;
			}
		}
		return false;
	}
}
