// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "KillMoves.h"

#include "Game.h"

namespace VATS::KillMoves
{
	namespace
	{
		using Moves = std::span<const RE::FormID>;
		using enum Core::Weapon;

		RE::FormID only = 0;  // for the tests

// Made from the masters of the game by a script: forms of the idle animations for two.
		constexpr auto kBlade = std::to_array<RE::FormID>({ 0x000F469B, 0x000F469D, 0x01000834, 0x01000835, 0x01000836, 0x01000837,
			0x00050DA6, 0x0005169F, 0x0002FF92, 0x0005474A, 0x00055706, 0x00055707, 0x00055708, 0x00055709, 0x00108A45, 0x0005570B, 0x0005570C, 0x0005570D });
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
		constexpr auto kBeheadGreatAxe = std::to_array<RE::FormID>({ 0x000E519C });  // 000F4690 has a name the player's behavior does not know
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
			{ { 0x00000D53 }, { 0x000F4662, 0x000F4663, 0x000BDA9F }, { 0x000F4664, 0x000F4663 }, { 0x000F62A6 }, { 0x000F62A7 } },  // draugr
			{ { 0x000131F4 }, { 0x000F4666, 0x000F4667, 0x000F4668 }, { 0x000F4667, 0x000F4668 }, { 0x000F4682, 0x000F4683 }, { 0x000B8592 } },  // Falmer
			{ { 0x000131FB }, { 0x000F466C, 0x000F466D }, { 0x000F466C }, { 0x000F4685 }, { 0x000C19B9 } },  // hagravens
			{ { 0x00013204 }, {}, {}, {}, {} },  // spriggans: the game has four, but refuses them once it fights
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

		// When the blow that kills falls, in seconds, read from the behaviors of the game.
		constexpr auto kMoments = std::to_array<std::pair<RE::FormID, float>>({
			{ 0x00050DA6, 3.3f }, { 0x0005169F, 2.8f }, { 0x0002FF92, 4.8f }, { 0x0005474A, 1.1f }, { 0x00055706, 3.0f }, { 0x00055707, 4.3f }, { 0x00055708, 3.1f },
			{ 0x00055709, 2.2f }, { 0x00108A45, 4.8f }, { 0x0005570B, 1.8f }, { 0x0005570C, 2.0f }, { 0x0005570D, 4.0f }, { 0x000BDA9F, 2.3f }, { 0x000E519C, 1.6f },
			{ 0x00055705, 3.1f }, { 0x000B8592, 1.6f }, { 0x000BD6DD, 1.9f }, { 0x000BD6DE, 0.6f }, { 0x000C19B9, 1.1f }, { 0x000D0797, 3.6f },
			{ 0x000DEEE0, 1.7f }, { 0x000DEEE2, 1.7f }, { 0x000E1727, 1.2f }, { 0x000F465A, 2.3f }, { 0x000F465B, 1.3f }, { 0x000F465C, 1.9f },
			{ 0x000F465D, 1.0f }, { 0x000F465E, 1.7f }, { 0x000F4660, 15.5f }, { 0x000F4661, 11.1f }, { 0x000F4662, 4.0f }, { 0x000F4663, 1.0f },
			{ 0x000F4664, 1.3f }, { 0x000F4666, 1.5f }, { 0x000F4667, 1.4f }, { 0x000F4668, 1.8f }, { 0x000F4669, 3.8f }, { 0x000F466A, 1.6f },
			{ 0x000F466B, 2.1f }, { 0x000F466C, 1.4f }, { 0x000F466D, 1.6f }, { 0x000F466E, 2.1f }, { 0x000F466F, 1.7f }, { 0x000F4670, 3.5f },
			{ 0x000F4673, 3.4f }, { 0x000F4674, 2.6f }, { 0x000F4675, 1.7f }, { 0x000F4676, 1.3f },
			{ 0x000F4677, 1.8f }, { 0x000F4678, 1.5f }, { 0x000F4679, 1.8f }, { 0x000F467A, 2.2f }, { 0x000F467B, 1.9f }, { 0x000F467C, 2.6f },
			{ 0x000F467D, 2.0f }, { 0x000F467E, 2.0f }, { 0x000F467F, 1.2f }, { 0x000F4680, 2.5f }, { 0x000F4681, 4.2f }, { 0x000F4682, 1.8f },
			{ 0x000F4683, 1.6f }, { 0x000F4684, 1.9f }, { 0x000F4685, 1.1f }, { 0x000F4687, 1.9f }, { 0x000F4688, 3.6f },
			{ 0x000F4689, 2.0f }, { 0x000F468A, 1.6f }, { 0x000F468B, 1.7f }, { 0x000F468C, 1.6f }, { 0x000F468D, 2.2f }, { 0x000F468E, 2.6f },
			{ 0x000F4691, 2.0f }, { 0x000F4692, 10.5f }, { 0x000F4693, 4.2f }, { 0x000F4694, 1.9f },
			{ 0x000F4696, 1.6f }, { 0x000F4697, 1.6f }, { 0x000F4698, 2.0f }, { 0x000F469A, 0.9f }, { 0x000F469B, 2.0f }, { 0x000F469C, 0.4f },
			{ 0x000F469D, 1.7f }, { 0x000F469E, 3.3f }, { 0x000F469F, 2.1f }, { 0x000F46A0, 3.3f }, { 0x000F62A6, 1.6f }, { 0x000F62A7, 1.6f },
			{ 0x000F9958, 2.8f }, { 0x0010D17A, 3.6f }, { 0x0010D17C, 1.5f }, { 0x0010D17D, 4.9f }, { 0x0010D17E, 7.1f }, { 0x0010D972, 1.3f },
			{ 0x01000815, 3.3f }, { 0x01000816, 4.7f }, { 0x0100081B, 1.7f }, { 0x0100081D, 1.6f }, { 0x0100081E, 1.7f }, { 0x01000820, 4.1f },
			{ 0x01000821, 1.9f }, { 0x01000824, 2.1f }, { 0x01000825, 2.1f }, { 0x01000828, 1.8f }, { 0x01000829, 0.3f }, { 0x0100082A, 1.8f },
			{ 0x0100082E, 1.2f }, { 0x0100082F, 1.4f }, { 0x01000832, 1.8f }, { 0x01000834, 3.1f }, { 0x01000835, 2.3f }, { 0x01000836, 3.6f },
			{ 0x01000837, 2.4f }, { 0x01000838, 1.8f }, { 0x02010D95, 2.5f }, { 0x02010D96, 2.5f }, { 0x02012D41, 2.3f }, { 0x02012D42, 3.7f },
			{ 0x02012D43, 3.9f }, { 0x02012D44, 3.3f }, { 0x02013B70, 7.7f }, { 0x02013B71, 3.9f }, { 0x02013B72, 7.1f }, { 0x02013B73, 4.2f },
			{ 0x040274F2, 1.9f }, { 0x040274F3, 0.9f }, { 0x040274F4, 1.0f }, { 0x040274F5, 1.0f }, { 0x04030C90, 2.1f }, { 0x04030C91, 1.7f },
			{ 0x04030C92, 2.6f }, { 0x04030C93, 2.6f }, { 0x04030C96, 1.4f }, { 0x04030C97, 0.8f }, { 0x04030C98, 0.6f }, { 0x04030C99, 1.2f },
			{ 0x04030CAA, 1.7f }, { 0x04030CAB, 2.2f }, { 0x04030CAC, 4.0f }, { 0x04030CAE, 1.9f }, { 0x04030CAF, 2.0f }, { 0x04030CB0, 1.7f },
		});

		// When the blade goes through the neck, from the same place: the event is called Decapitate. The kill comes later.
		constexpr auto kNecks = std::to_array<std::pair<RE::FormID, float>>({ { 0x000DEEE0, 0.76f }, { 0x000DEEE2, 0.76f }, { 0x000F465E, 0.76f }, { 0x000F46A0, 2.9f },
			{ 0x000F4680, 1.57f }, { 0x000E519C, 1.63f }, { 0x000F465D, 0.87f }, { 0x000F467F, 1.0f }, { 0x000E1727, 1.0f } });
		float neck = 0.0f;

		// The animations tell when the blade hits, on threads of the game.
		class Listener : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
			{
				if (a_event && a_event->holder && !a_event->tag.empty()) {
					const std::string_view tag = a_event->tag.c_str();
					for (const std::string_view word : { "Decapitate", "HitFrame", "KillActor", "PairEnd" }) {
						if (tag.size() >= word.size() && _strnicmp(tag.data() + tag.size() - word.size(), word.data(), word.size()) == 0) {
							const std::scoped_lock guard(lock);
							if (heard.size() < 64) {
								heard.emplace_back(tag, a_event->holder->IsPlayerRef());
							}
							break;
						}
					}
				}
				return RE::BSEventNotifyControl::kContinue;
			}

			void Follow(RE::Actor* a_target)
			{
				Take();
				for (auto* actor : { static_cast<RE::Actor*>(RE::PlayerCharacter::GetSingleton()), a_target }) {
					actor->RemoveAnimationGraphEventSink(this);
					actor->AddAnimationGraphEventSink(this);
				}
			}

			std::vector<std::pair<std::string, bool>> Take()
			{
				const std::scoped_lock guard(lock);
				return std::exchange(heard, {});
			}

		private:
			std::mutex                                lock;
			std::vector<std::pair<std::string, bool>> heard;
		};
		Listener listener;

		constexpr RE::FormID kLordRace = 0x0200283A;

		RE::Actor* Player() { return RE::PlayerCharacter::GetSingleton(); }

		// Badly hurt people sink to their knees. Most killing strikes meet them like that.
		bool IsKneeling(RE::Actor* a_actor) { return a_actor->AsActorState()->GetLifeState() == RE::ACTOR_LIFE_STATE::kBleedout; }

		RE::MiddleHighProcessData* Process(RE::Actor* a_actor)
		{
			auto* process = a_actor->GetActorRuntimeData().currentProcess;
			return process ? process->middleHigh : nullptr;
		}

		// During these animations the game holds the death of the one that is struck back until the end: unk2F8 is 1, and
		// more once something has tried to kill it. An animation that breaks off leaves it like that, alive at no health.
		bool IsHeld(RE::Actor* a_actor)
		{
			const auto* process = Process(a_actor);
			return process && process->unk2F8 != 0;
		}

		void LetDie(RE::Actor* a_actor)
		{
			auto* process = Process(a_actor);
			if (process && process->unk2F8 != 0 && !process->inDeferredKill) {  // that one is set by quests, which know why
				SKSE::log::info("its death was held back ({}), no longer", process->unk2F8);
				process->unk2F8 = 0;
				process->deferredKillTimer = 0.0f;
			}
		}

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

		// Nothing at all in the left hand; a torch or a spell would be in the way of two fists.
		bool IsBare() { return !Player()->GetEquippedObject(true); }

		bool IsShield()
		{
			const auto* held = Player()->GetEquippedObject(true);
			return held && held->Is(RE::FormType::Armor);
		}

		// Everything that fits what the player holds, who is struck, and from where.
		Moves Fitting(RE::Actor* a_target, bool a_behead, bool a_unseen)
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
			if (weapon == kFist && !IsBare()) {
				return {};  // the armed hand strikes, and the animations are for the right one
			}
			if (const auto* creature = CreatureOf(a_target)) {
				if (!creature->blade[0] || (behind && creature->races[0] != 0x00012E82)) {  // a dragon turns its long neck all the time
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
				if (a_unseen && (blade || weapon == kFist)) {
					return blade ? Moves(kSneakBlade) : Moves(kSneakFists);
				}
				return blade ? Moves(kBehindBlade) : weapon == kGreatsword ? Moves(kBehindLong) : great ? Moves(kBehindGreatHeavy) : weapon == kFist ? Moves(kBehindFists) : Moves();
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
		const char* why = a_target->IsEssential() || a_target->IsDead() || (a_target->GetActorBase() && a_target->GetActorBase()->IsEssential())                                        ? "it cannot die" :
		                  IsHeld(a_target)                                                                     ? "a quest or another animation keeps it alive" :
		                  player->IsOnMount() || a_target->IsOnMount()                                         ? "someone rides" :
		                  theirs->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal                             ? "it is falling" :
		                  theirs->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal                           ? "it is sitting or lying" :
		                  theirs->GetLifeState() != RE::ACTOR_LIFE_STATE::kAlive && !IsKneeling(a_target)      ? "it is down" :
		                  IsRunning(a_target)                                                                  ? "another one is running" :
		                  CreatureOf(a_target) && CreatureOf(a_target)->races[0] == 0x00012E82 && theirs->IsFlying() ? "it is flying" :
		                  std::fabs(a_target->GetPositionZ() - player->GetPositionZ()) >= step                 ? "the ground is not level" :
		                  Fitting(a_target, false, false).empty()                                                     ? "the game has none for this" :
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

	bool IsDown(RE::Actor* a_target) { return IsKneeling(a_target); }

	void Prepare(RE::Actor* a_target)
	{
		a_target->InterruptCast(false);
		// Someone in the middle of a swing, or a stagger does not join in.
		if (!IsKneeling(a_target)) {
			for (const auto* event : { "attackStop", "recoilStop", "staggerStop" }) {
				a_target->NotifyAnimationGraph(event);
			}
		}
	}

	std::string Report(RE::Actor* a_target)
	{
		const auto one = [](RE::Actor* a_actor) {
			bool synced = false;
			a_actor->GetGraphVariableBool("bIsSynced", synced);
			return std::format("kill move {}, together {}, death held {}, attack state {}", a_actor->IsInKillMove(), synced, IsHeld(a_actor), static_cast<int>(a_actor->AsActorState()->GetAttackState()));
		};
		return std::format("you: {}; enemy: {}", one(Player()), one(a_target));
	}

	bool Joined(RE::Actor* a_target)
	{
		bool you = false;
		bool enemy = false;
		return Player()->GetGraphVariableBool("bIsSynced", you) && you && a_target->GetGraphVariableBool("bIsSynced", enemy) && enemy;
	}

	void Finish(RE::Actor* a_target)
	{
		using Flag = RE::Actor::BOOL_FLAGS;
		LetDie(a_target);
		// While this is set nothing can hurt it, and when it never joined in, nothing takes it away.
		a_target->GetActorRuntimeData().boolFlags.reset(Flag::kIsInKillMove);
		if (!Joined(a_target)) {
			a_target->NotifyAnimationGraph("pairedStop");
		}
		a_target->KillImpl(Player(), Game::Health(a_target) + 1.0f, true, true);
	}

	void Release(RE::Actor* a_target)
	{
		using Flag = RE::Actor::BOOL_FLAGS;
		Player()->GetActorRuntimeData().boolFlags.reset(Flag::kIsInKillMove);
		if (a_target && !a_target->IsDead()) {
			a_target->GetActorRuntimeData().boolFlags.reset(Flag::kIsInKillMove);
			LetDie(a_target);
		}
	}

	void Only(RE::FormID a_move) { only = a_move; }

	float NeckMoment() { return neck; }

	std::vector<std::pair<std::string, bool>> Heard() { return listener.Take(); }

	bool Play(RE::Actor* a_target, bool a_behead, bool a_unseen, std::uint32_t a_pick, std::size_t& a_first, float& a_moment)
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
		add(Fitting(a_target, a_behead, a_unseen));
		// When no beheading starts, an ordinary strike takes the head. In any other animation the blade never touches the neck.

		if (only) {
			order = { only };
		}

		listener.Follow(a_target);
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
			if (idle && !plays && idle->conditions.head) {
				// Our own rules already chose one that fits, so the chances and switches of the game, or of another mod, are left out.
				auto* const rules = std::exchange(idle->conditions.head, nullptr);
				plays = process->PlayIdle(Player(), idle, a_target);
				idle->conditions.head = rules;
				asked += 100;
			}
			if (idle && !plays && IsKneeling(a_target)) {
				// The game may refuse anyone who is down; ask as if it were not.
				auto& state = a_target->AsActorState()->actorState1;
				const auto before = state.lifeState;
				state.lifeState = RE::ACTOR_LIFE_STATE::kAlive;
				plays = process->PlayIdle(Player(), idle, a_target);
				state.lifeState = before;
				asked += 1000;
			}
			SKSE::log::info("kill animation {:08X} {} {}: {} (asked {}), {:.0f} units away, {}{}{}", order[i], idle ? idle->animEventName.c_str() : "", idle ? "found" : "missing", plays ? "starts" : "does not start",
				asked, Player()->GetPosition().GetDistance(a_target->GetPosition()), IsKneeling(a_target) ? "kneeling" : "standing", IsBehind(a_target) ? ", from behind" : "",
				Player()->IsSneaking() ? ", sneaking" : "");
			if (!plays) {
				SKSE::log::info("refused; it casts {}, attack state {}; you: {}", a_target->WhoIsCasting(), static_cast<int>(a_target->AsActorState()->GetAttackState()), Report(a_target));
			}
			if (plays) {
				a_first = i + 1;
				const auto moment = std::ranges::find(kMoments, order[i], &std::pair<RE::FormID, float>::first);
				a_moment = moment == kMoments.end() ? 4.0f : moment->second;
				const auto through = std::ranges::find(kNecks, order[i], &std::pair<RE::FormID, float>::first);
				neck = through == kNecks.end() ? 0.0f : through->second;
				return true;
			}
		}
		return false;
	}
}
