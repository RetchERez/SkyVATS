// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Session.h"
#include "Others.h"

#include "Game.h"
#include "KillMoves.h"
#include "Input.h"
#include "LimbStore.h"
#include "Pace.h"
#include "Notify.h"
#include "Screen.h"
#include "AutoTest.h"
#include "SelfTest.h"
#include "Settings.h"
#include "Slicing.h"
#include "Sound.h"
#include "TimeControl.h"

namespace VATS::Session
{
	using Core::Limb;

	namespace
	{
		constexpr float kMaxRange = 60.0f * Game::kUnitsPerMetre;
		constexpr float kGone = kMaxRange * 1.15f;  // it got away while the strikes were under way
		constexpr float kStepIn = 2.5f * Game::kUnitsPerMetre;
		constexpr float kLookEvery = 0.1f;

		enum class State
		{
			kIdle,
			kTargeting,
			kPlaying,
			kFinisher
		};

		enum class Phase
		{
			kTurn,
			kDraw,
			kRelease,
			kFlight,
			kStep,
			kSwing,
			kKill,  // one of the game's kill animations, for both of us
			kAfter
		};

		struct Strike
		{
			Core::Strike    plan;
			RE::ActorHandle target;
			Core::Weapon    weapon{};
			Phase           phase{};
			float           time{ 0.0f };  // real seconds in this phase
			float           game{ 0.0f };  // seconds in this phase as the slowed world feels them
			int             tries{ 0 };
			bool            hits{ false };
			bool            resolved{ false };
			bool            attacking{ false };
			RE::FormID      arrow{ 0 };
			float           arrowSpeed{ 0.0f };
			float power = 1.0f;  // how far the game thought the bow was drawn
			bool            plain = false;  // no kill animation for this one
			bool            killing = false;  // it has really begun
			bool            joined = false;   // and both moved together
			bool            behead = false;
			std::uint32_t   pick = 0;  // of the kill animations
			std::size_t     move = 0;
			bool            asked = false;   // the kill animation was started
			bool            told = false;
			float           next = 0.0f;     // when to try again
			float           moment = 0.0f;   // of the killing blow, in seconds
			bool            atNeck = false;  // the blade is there
			float           sinceNeck = 0.0f;  // real seconds
			bool            helped = false;  // the game left the head on
			float           bonus = 1.0f;    // for a sneak attack
			bool            unseen = false;  // the enemy did not know we were there
			bool            last = false;    // and this shot should kill it
			float           weak = 0.0f;   // and the damage it gave the arrow for that
			bool            arrowPassed{ false };
			int             bends{ 0 };          // times the arrow was turned to another part of the body
			float           closest{ 1e9f };     // while stepping in: the best so far, and when that was
			float           closestAt{ 0.0f };
			bool            again{ false };      // the second shot of the same strike
			bool            beam{ false };       // lightning
			bool            cone{ false };       // a slow cloud, such as Ice Storm
			bool            spray{ false };      // a held spell
			bool            already{ false };    // the same spell was acting on the enemy before
			bool            seen{ false };       // and its flames are in the air
			Game::Held      held;                // what it is made with; the last scroll is gone from the hand by the time it lands
			bool            flowing{ false };    // and it has started
			float           flowed{ 0.0f };      // for so long, once it has ended
			bool            touched{ false };    // a spell reached the enemy; what it did follows
			float           sinceTouch{ 0.0f };
			float           healthSeen{ 0.0f };  // the enemy's, just before the spell
			bool            struck{ false };     // the blow landed
			bool            heavy{ false };      // it killed, cut or crippled, or was a critical
			float           staggered{ 0.0f };  // seconds spent off balance
			Game::Blade     otherPaw;            // the same for a beast's other hand
			Game::Blade     blade;               // where it was in the last picture
			float           nearest{ 1e9f };     // the closest it came to the enemy's body in this swing
			float           countedAt{ -1.0f };  // when the game counted a blow with claws, which it does before the paw arrives
			float           touchedAt{ -1.0f };  // when it did
			bool            given{ false };      // we counted the blow because the game did not
		};

		// What became of each queued strike, for the list on the screen.
		struct Play
		{
			std::uint32_t target{ 0 };
			std::string   text;
			std::string   result;
		};
		std::vector<Play> plays;
		int               landed = 0;
		float             bladeAway = -1.0f;  // these three as in Round
		bool              blocked = false;
		int               given = 0;

		constexpr float kShotAfterSpeed = 0.5f;  // after the shot, and while a spray flows
		// A hit is worth a closer, slower look.
		constexpr float kImpactSpeed = 0.15f;
		constexpr float kImpactTime = 1.2f;
		constexpr float kNeckTime = 0.8f;
		// Once a strike has been seen, lowering the weapon for the next one is no longer slowed.
		constexpr float kRecoverSpeed = 1.0f;

		std::recursive_mutex lock;
		bool                 rigKill = false;
		int                  killMoves = 0;
		int                  sneaks = 0;  // hits the game took for sneak attacks
		float                spellExpected = 0.0f;
		float                spellWas = -1.0f;
		std::optional<bool>  rigged;  // set by the automatic test
		Round                lastRound;
		State                state = State::kIdle;
		Core::Queue          queue;
		std::string          status;
		std::string          message;
		float                messageTime = 0.0f;
		std::mt19937         dice{ std::random_device{}() };

		std::vector<RE::ActorHandle> enemies;
		std::size_t                  current = 0;
		Limb                         selected = Limb::kTorso;
		Core::PerLimb<float>         visibility{};
		Core::PerLimb<int>           chances{};
		float                        sinceLook = 0.0f;
		bool                         criticalArmed = false;
		bool                         spared = false;    // the last search met someone the spell does nothing to
		bool                         friendly = false;  // or looked at someone who is no enemy
		bool                         leftHand = false;  // the hand that is choosing or striking

		Strike strike;
		int    strikeNumber = 0;     // counts up; each strike gets its own camera angle
		float  viewPitch = 0.0f;     // where the player looked, up or down, before the strikes
		int    viewFrames = 0;       // frames left in which that is put back
		bool   viewChanged = false;  // we switched to third person and owe the player their own view

		Core::Steady steady;
		float        openFor = 0.0f;
		bool         aimLogged = false;

		// What the HUD thread should draw. Made on the main thread, under its own short lock.
		struct Picture
		{
			enum class Kind
			{
				kNothing,
				kMessage,
				kView
			} kind{ Kind::kNothing };
			std::string  text;
			Screen::View view;
		};
		std::mutex        pictureLock;
		Picture           picture;
		std::atomic<bool> frameWaiting{ false };

		// Arrows we fired. They may land after their strike is over, and must still keep their word.
		struct Fired
		{
			RE::FormID      arrow{ 0 };
			RE::ActorHandle target;
		};
		std::vector<Fired> fired;

		struct Finisher
		{
			RE::ActorHandle target;
			Limb            limb{ Limb::kHead };
			float           time{ 0.0f };
			bool            waiting{ false };
			Core::PerLimb<bool> usable{};  // what may come off, as it was before the blow
		} finisher;

		// Things found out during a hit, done on the next frame instead of in the middle of it.
		struct LimbHurt
		{
			RE::ActorHandle target;
			Limb            limb{};
			float           left{ 1.0f };
		};
		std::vector<LimbHurt> hurt;

		RE::PlayerCharacter* Player() { return RE::PlayerCharacter::GetSingleton(); }

		Game::Held Held() { return Game::InHand(Player(), leftHand); }

		std::string NameOn(RE::FormID a_target, Limb a_limb) { return T(Game::LimbName(RE::TESForm::LookupByID<RE::Actor>(a_target), a_limb)); }

		// "Right Arm 95% Critical"
		std::string Planned(std::string_view a_between, const std::string& a_name, int a_chance, bool a_critical)
		{
			return std::format("{}{}{}%{}", a_name, a_between, a_chance, a_critical ? " " + T("Critical") : std::string{});
		}

		void Say(std::string a_text)
		{
			SKSE::log::info("{}", a_text);
			message = std::move(a_text);
			messageTime = 2.0f;
		}

		void Refuse(const std::string& a_reason)
		{
			status = a_reason;
			Sound::Play(Sound::Cue::kRefuse);
		}

		RE::NiPointer<RE::Actor> Current()
		{
			return current < enemies.size() ? enemies[current].get() : nullptr;
		}

		float Reach(RE::Actor* a_target)
		{
			const auto  bounds = a_target->GetBoundMax() - a_target->GetBoundMin();
			const float body = std::clamp(0.5f * std::min(bounds.x, bounds.y), 15.0f, 80.0f);
			// Claws end at the hand, whatever reach the game gives a beast.
			const float reach = std::clamp(Player()->GetReach(), 80.0f, 250.0f) * (Held().weapon == Core::Weapon::kClaws ? 0.55f : 0.8f) + body;
			// A long weapon swings over someone on their knees unless we stand close.
			return KillMoves::IsDown(a_target) ? std::min(reach, 95.0f) : reach;
		}

		float Range(RE::Actor* a_target) { return Player()->GetPosition().GetDistance(a_target->GetPosition()); }

		bool IsBig(RE::Actor* a_target)
		{
			const auto bounds = a_target->GetBoundMax() - a_target->GetBoundMin();
			return 0.5f * std::min(bounds.x, bounds.y) > 80.0f;
		}

		// How much closer the player must come for a blow; nothing or less when close enough. A big enemy is
		// met at the limb: its middle can be far from it, or above our head.
		float Short(RE::Actor* a_target, std::optional<Limb> a_limb)
		{
			float gap = Range(a_target) - Reach(a_target);
			if (IsBig(a_target)) {
				gap = 1e9f;
				const auto  anatomy = Game::AnatomyOf(a_target);
				const float reach = std::clamp(Player()->GetReach(), 80.0f, 250.0f) * 0.8f;
				for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
					const auto limb = static_cast<Limb>(i);
					if (anatomy.Has(limb) && (!a_limb || *a_limb == limb)) {
						const auto to = Game::LimbPosition(a_target, limb) - Player()->GetPosition();
						gap = std::min(gap, std::hypot(to.x, to.y) - reach - 15.0f);
					}
				}
				if (gap >= 1e9f) {
					gap = Range(a_target) - Reach(a_target);
				}
			}
			return gap;
		}

		// Percent of the damage that the armor at a limb stops against this weapon.
		float Felt(const auto& a_armor, Limb a_limb, Core::Weapon a_weapon)
		{
			return Core::StopsAgainst(a_armor.stops[Core::Index(a_limb)], a_weapon, GetSettings().bluntPierce);
		}

		// Where to walk and swing. The body for most; for a big enemy the chosen limb, and after a swing
		// that met only air, whatever part of it is nearest.
		RE::NiPoint3 SwingAt(RE::Actor* a_target, Limb a_limb, int a_tries)
		{
			if (!IsBig(a_target)) {
				return Game::LimbPosition(a_target, Limb::kTorso);
			}
			auto at = Game::LimbPosition(a_target, a_limb);
			if (a_tries > 0) {
				const auto anatomy = Game::AnatomyOf(a_target);
				const auto chest = Player()->GetPosition() + RE::NiPoint3{ 0.0f, 0.0f, 90.0f };
				for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
					const auto part = static_cast<Limb>(i);
					if (anatomy.Has(part) && Game::LimbPosition(a_target, part).GetDistance(chest) < at.GetDistance(chest)) {
						at = Game::LimbPosition(a_target, part);
					}
				}
			}
			return at;
		}

		bool InRange(RE::Actor* a_target, Core::Weapon a_weapon)
		{
			if (auto* spell = a_weapon == Core::Weapon::kSpell ? Held().magic : nullptr) {
				return Range(a_target) <= std::min(kMaxRange, Game::SpellReach(spell));
			}
			return Core::Info(a_weapon).ranged ? Range(a_target) <= kMaxRange : Short(a_target, std::nullopt) <= kStepIn;
		}

		bool IsTarget(RE::Actor* a_actor)
		{
			return a_actor && a_actor != Player() && a_actor->Is3DLoaded() && !a_actor->IsDead() && !a_actor->IsDisabled() && !a_actor->IsChild() &&
			       !a_actor->IsPlayerTeammate();
		}

		void FindEnemies(Core::Weapon a_weapon)
		{
			enemies.clear();
			current = 0;
			auto*                    player = Player();
			RE::NiPointer<RE::Actor> aimedAt;
			if (auto* crosshair = RE::CrosshairPickData::GetSingleton()) {
				if (const auto ref = crosshair->GetActiveTarget().get()) {
					aimedAt.reset(ref->As<RE::Actor>());
				}
			}

			const auto held = Held();
			spared = friendly = false;
			std::vector<std::pair<float, RE::ActorHandle>> found;
			std::vector<std::pair<float, RE::ActorHandle>> others;  // not enemies, but looked at straight: a deer, say
			if (auto* lists = RE::ProcessLists::GetSingleton()) {
				for (const auto& handle : lists->highActorHandles) {
					const auto actor = handle.get();
					if (!IsTarget(actor.get()) || !InRange(actor.get(), a_weapon)) {
						continue;
					}
					const auto  to = actor->GetPosition() - player->GetPosition();
					const float angle = std::remainder(std::atan2(to.x, to.y) - player->data.angle.z, 6.2831853f);
					const bool  foe = actor->IsHostileToActor(player);
					if (!foe) {
						if (actor != aimedAt && std::fabs(angle) > 0.1f) {
							continue;
						}
						if (GetSettings().onlyEnemies && !Game::IsWild(actor.get())) {
							friendly = true;
							continue;
						}
					}
					const bool seen = std::ranges::any_of(std::array{ Limb::kTorso, Limb::kHead, Limb::kRightLeg, Limb::kLeftLeg },
						[&](Limb a_limb) { return Game::Visibility(player, actor.get(), a_limb) > 0.0f; });
					if (!seen) {
						continue;
					}
					if (!Game::Touches(held, actor.get())) {
						spared = true;
						continue;
					}
					(foe ? found : others).emplace_back(angle, handle);
				}
			}
			if (found.empty()) {
				found = std::move(others);
			}
			std::ranges::sort(found, {}, &std::pair<float, RE::ActorHandle>::first);
			float best = 10.0f;
			for (const auto& [angle, handle] : found) {
				const float score = handle.get() == aimedAt ? -1.0f : std::fabs(angle);
				if (score < best) {
					best = score;
					current = enemies.size();
				}
				enemies.push_back(handle);
			}
		}

		// Odds for every limb of the enemy we are looking at.
		void Look()
		{
			auto*      player = Player();
			const auto target = Current();
			const auto held = Held();
			const auto weapon = held.weapon;
			if (!target) {
				chances = {};
				return;
			}
			const auto anatomy = Game::AnatomyOf(target.get());
			Core::Shot shot{ weapon, Game::WeaponSkill(player, held), Range(target.get()) / Game::kUnitsPerMetre, 1.0f, target->AsActorState()->IsSprinting() };
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				const auto limb = static_cast<Limb>(i);
				const bool there = limb == Limb::kTorso || (anatomy.Has(limb) && !Slicing::IsCut(target.get(), limb));
				visibility[i] = there ? Game::Visibility(player, target.get(), limb) : 0.0f;
				shot.visibility = InRange(target.get(), weapon) ? visibility[i] : 0.0f;
				chances[i] = held.whole && limb != Limb::kTorso ? 0 : Core::HitChance(limb, shot, GetSettings().maxChance);
			}
		}

		Core::PerLimb<bool> Usable()
		{
			Core::PerLimb<bool> usable{};
			for (std::size_t i = 0; i < usable.size(); ++i) {
				usable[i] = chances[i] > 0;
			}
			return usable;
		}

		void WatchFromOutside()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			if (GetSettings().camera != 0 && camera && camera->IsInFirstPerson()) {
				camera->ForceThirdPerson();
				viewChanged = true;
				SKSE::log::info("watching from outside");
			}
		}

		void ReturnView()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			if (std::exchange(viewChanged, false) && camera && camera->IsInThirdPerson()) {
				camera->ForceFirstPerson();
				SKSE::log::info("back to first person");
			}
			// Turning to the enemy from close by, and the change of camera, can leave the eyes on the floor.
			if (viewFrames > 0) {
				if (viewFrames-- == 5) {
					SKSE::log::info("looking {:.0f} degrees down after the strikes, back to {:.0f}", Player()->data.angle.x * 57.29578f, viewPitch * 57.29578f);
				}
				Player()->SetLooking(viewPitch);
			}
		}

		void ClearPicture()
		{
			std::scoped_lock guard(pictureLock);
			picture = {};
		}

		void Stop(std::string a_reason)
		{
			SKSE::log::info("VATS ends: {}, {} strikes left in the queue", a_reason, queue.Size());
			lastRound = { a_reason, 0, 0 };
			if (state == State::kPlaying) {
				if (const auto target = strike.target.get(); target && strike.phase == Phase::kKill) {
					KillMoves::Release(target.get());
				}
				viewFrames = 5;
			}
			if (state == State::kPlaying && !plays.empty()) {
				const auto done = std::ranges::count_if(plays, [](const Play& a_play) { return !a_play.result.empty(); });
				Say(T("{} of {} Strikes Hit", landed, done));
				messageTime = 3.5f;
				lastRound = { a_reason, static_cast<int>(done), landed, killMoves, sneaks, spellExpected, spellWas, bladeAway, blocked, given };
			}
			plays.clear();
			landed = killMoves = sneaks = given = 0;
			bladeAway = -1.0f;
			blocked = false;
			spellExpected = 0.0f;
			spellWas = -1.0f;
			Game::CancelAttack(leftHand);
			Input::Capture(false);
			TimeControl::Release(a_reason.c_str());
			queue.Clear();
			enemies.clear();
			criticalArmed = false;
			strike = {};
			finisher = {};
			status.clear();
			state = State::kIdle;
			Pace::Clear();
		}

		void Enter()
		{
			auto*      player = Player();
			// The right hand first, unless it is empty and the left one is not.
			const auto right = Game::InHand(player, false);
			const auto left = Game::InHand(player, true);
			leftHand = left.weapon != Core::Weapon::kNone && (right.weapon == Core::Weapon::kNone || right.weapon == Core::Weapon::kFist);
			auto weapon = Held().weapon;
			if (!player->AsActorState()->IsWeaponDrawn()) {
				Say(T("Draw your weapon first"));
				return;
			}
			// A rune in one hand and nothing in the other: the player means the rune, not a punch.
			if (weapon == Core::Weapon::kNone || (weapon == Core::Weapon::kFist && left.ground)) {
				Say(T(right.ground || left.ground ? "Spells for the ground, for yourself or for friends are cast as usual, without VATS" : "VATS needs a weapon, or a spell you can aim at an enemy"));
				return;
			}
			if (player->IsOnMount()) {
				Say(T("VATS does not work on horseback"));
				return;
			}
			if (!CouldEnter()) {
				return;
			}
			if (player->AsActorState()->IsStaggered()) {
				Say(T("You are off balance"));
				return;
			}
			FindEnemies(weapon);
			// Too far for the sword, but not for the spell in the other hand.
			if (enemies.empty() && (leftHand ? right : left).weapon != Core::Weapon::kNone) {
				leftHand = !leftHand;
				weapon = Held().weapon;
				FindEnemies(weapon);
			}
			if (enemies.empty()) {
				Say(T(friendly ? "That is not your enemy" : spared ? "That spell does nothing to this enemy" : Core::Info(weapon).ranged && !Game::IsSpray(Held().magic) ? "No enemy in sight" : "No enemy close enough"));
				return;
			}
			const auto& settings = GetSettings();
			if (!TimeControl::Set(settings.stopTime ? 0.0f : settings.slowSpeed)) {
				Say(T("Something else is already slowing time"));
				enemies.clear();
				return;
			}
			state = State::kTargeting;
			steady.Start();
			openFor = 0.0f;
			aimLogged = false;
			fired.clear();
			queue.Clear();
			criticalArmed = false;
			messageTime = 0.0f;
			status.clear();
			Input::Capture(true);
			Look();
			const auto usable = Usable();
			selected = Limb::kTorso;
			for (std::size_t i = 0; i < Core::kLimbCount && !usable[Core::Index(selected)]; ++i) {
				if (usable[i]) {
					selected = static_cast<Limb>(i);
				}
			}
			SKSE::log::info("VATS opens: {} enemies, weapon type {}, {} hand, {}, first person {}", enemies.size(), static_cast<int>(weapon), leftHand ? "left" : "right", Held().name,
				RE::PlayerCamera::GetSingleton()->IsInFirstPerson());
		}

		float Skill() { return Game::WeaponSkill(Player(), Held()); }

		// Nothing extra when the player switched the VATS skills off.
		float SkillForExtras() { return GetSettings().vatsSkills ? Skill() : 0.0f; }

		// What pays for a strike.
		RE::ActorValue Pool(const Game::Held& a_held)
		{
			return a_held.staff ? (a_held.left ? RE::ActorValue::kLeftItemCharge : RE::ActorValue::kRightItemCharge) :
			       a_held.magic ? RE::ActorValue::kMagicka :
			                      RE::ActorValue::kStamina;
		}

		std::string PoolName(const Game::Held& a_held) { return T(a_held.scroll ? "scrolls" : a_held.staff ? "charge in the staff" : a_held.magic ? "magicka" : "stamina"); }

		// Strikes of both hands share the queue, and each is held against what pays for it.
		int PoolId(const Game::Held& a_held)
		{
			if (a_held.scroll) {
				return a_held.left && Game::InHand(Player(), false).scroll != a_held.scroll ? 5 : 4;
			}
			return a_held.staff ? (a_held.left ? 3 : 2) : a_held.magic ? 1 : 0;
		}

		float PoolNow()
		{
			const auto held = Held();
			return held.scroll ? static_cast<float>(Player()->GetItemCount(held.scroll)) : Player()->AsActorValueOwner()->GetActorValue(Pool(held));
		}

		// The game takes magicka, charge and scrolls itself; this gives them back.
		void GiveBack()
		{
			if (strike.held.scroll) {
				Player()->AddObjectToContainer(strike.held.scroll, nullptr, 1, nullptr);
			} else {
				Player()->AsActorValueOwner()->RestoreActorValue(Pool(strike.held), strike.plan.cost);
			}
		}

		float CostNow()
		{
			const auto held = Held();
			if (held.scroll) {
				return 1.0f;
			}
			if (const auto* spell = held.magic) {
				return spell->CalculateMagickaCost(Player()) * (Game::IsSpray(spell) ? Core::kSprayTime : 1.0f);
			}
			return Core::StrikeCost(held.weapon, Game::WeaponSkill(Player(), held)) * GetSettings().staminaCost;
		}

		// Queued so far, plus what the remaining stamina pays for.
		std::size_t MostStrikes()
		{
			const float left = PoolNow() - queue.Reserved(PoolId(Held())) + 0.01f;
			const float cost = CostNow();
			const auto  most = static_cast<std::size_t>(GetSettings().maxStrikes);
			const auto  more = cost <= 0.0f ? most : static_cast<std::size_t>(std::max(0.0f, left) / cost);
			return std::min(most, queue.Size() + more);
		}

		// Full criticals that are not promised to a strike yet.
		int CriticalsReady()
		{
			const bool pending = state == State::kPlaying && strike.plan.critical && !strike.resolved;
			return static_cast<int>(LimbStore::Critical() / 100.0f) - queue.Criticals() - (pending ? 1 : 0);
		}

		// The meter shows the next critical filling up, or full when no more can be stored.
		float CriticalMeter()
		{
			const float points = LimbStore::Critical();
			return points >= 100.0f * static_cast<float>(Core::StoredCriticals(SkillForExtras())) ? 1.0f : std::fmod(points, 100.0f) / 100.0f;
		}

		int ChanceNow(Limb a_limb)
		{
			const auto target = Current();
			const auto before = target ? queue.Count(target->GetFormID(), a_limb) : 0;
			if (chances[Core::Index(a_limb)] > 0 && Held().instant) {
				return 100;  // nothing flies, so nothing can miss
			}
			return Core::FocusedChance(chances[Core::Index(a_limb)], Core::FocusBonus(SkillForExtras()), before, GetSettings().maxChance);
		}

		void AddStrike()
		{
			const auto target = Current();
			const int  chance = ChanceNow(selected);
			if (!target || chance <= 0) {
				Refuse(T(Held().whole && selected != Limb::kTorso ? "This affects the whole enemy, so aim at the body" : "You cannot reach that limb from here"));
				return;
			}
			const Core::Strike plan{ target->GetFormID(), selected, criticalArmed, CostNow(), criticalArmed ? 100 : chance, leftHand, PoolId(Held()) };
			switch (queue.Size() >= static_cast<std::size_t>(GetSettings().maxStrikes) ? Core::Queue::Add::kFull : queue.Push(plan, PoolNow())) {
			case Core::Queue::Add::kOk:
				criticalArmed = false;
				status.clear();
				SKSE::log::info("queued strike {}: {} {}%{}", queue.Size(), Game::LimbName(target.get(), selected), plan.chance, plan.critical ? " Critical" : "");
				Sound::Play(plan.critical ? Sound::Cue::kCritical : Sound::Cue::kAdd);
				break;
			case Core::Queue::Add::kFull:
				Refuse(T("{} strikes is the most you can queue", static_cast<int>(GetSettings().maxStrikes)));
				break;
			case Core::Queue::Add::kNoStamina:
				Refuse(T("Not enough {}", PoolName(Held())));
				break;
			}
		}

		void NextStrike();

		void SetPhase(Phase a_phase)
		{
			strike.phase = a_phase;
			strike.time = strike.game = 0.0f;
			strike.closest = 1e9f;
			strike.closestAt = 0.0f;
			if (a_phase == Phase::kAfter) {
				const auto play = std::ranges::find_if(plays, [](const Play& a_play) { return a_play.result.empty(); });
				if (play != plays.end()) {
					play->result = status;
				}
				SKSE::log::info("strike over: {}", status);
				Pace::Report();
			}
		}

		void Refund(const std::string& a_reason)
		{
			if (const auto target = strike.target.get()) {
				SKSE::log::info("strike cancelled ({}), cost returned; {:.0f} units away, {:.0f} too far", a_reason, Range(target.get()), Short(target.get(), strike.plan.limb));
			}
			status = T(a_reason);
			Game::CancelAttack(leftHand);
			Input::Attack(false);
			Input::Walk(false);
			// The game takes the magicka itself, and only when the spell leaves the hand.
			if (strike.weapon != Core::Weapon::kSpell || strike.arrow != 0 || strike.flowing) {
				GiveBack();
			}
			strike.resolved = true;
			SetPhase(Phase::kAfter);
		}

		Core::Outcome Likely(RE::Actor* a_target);

		void NextStrike()
		{
			while (const auto plan = queue.Take()) {
				auto* target = RE::TESForm::LookupByID<RE::Actor>(plan->target);
				if (!IsTarget(target)) {
					queue.DropTarget(plan->target);
					std::erase_if(plays, [&](const Play& a_play) { return a_play.result.empty() && a_play.target == plan->target; });
					continue;
				}
				auto*      player = Player();
				leftHand = plan->left;
				const auto held = Held();
				const auto weapon = held.weapon;
				if (weapon == Core::Weapon::kNone || (Core::Info(weapon).ranged && weapon != Core::Weapon::kSpell && !player->GetCurrentAmmo())) {
					Say(T(weapon == Core::Weapon::kNone ? "Nothing left in that hand" : "No arrows left"));
					break;
				}
				strike = {};
				strike.plan = *plan;
				strike.target = target->GetHandle();
				++strikeNumber;
				strike.weapon = weapon;
				strike.held = held;
				strike.already = held.whole && Game::Works(held.magic, target);
				strike.spray = held.magic && Game::IsSpray(held.magic);
				const int roll = std::uniform_int_distribution<int>{ 0, 99 }(dice);
				strike.hits = held.instant || rigged.value_or(plan->critical || Core::RollHits(plan->chance, roll));
				if (weapon != Core::Weapon::kSpell) {
					player->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kStamina, plan->cost);
				}
				if (const float bonus = Game::SneakBonus(held, target); bonus > 1.0f) {
					strike.unseen = true;
					strike.bonus = bonus;
					strike.last = strike.hits && Core::Info(weapon).ranged && Likely(target).kills;
					SKSE::log::info("sneak attack, x{:.1f} damage{}", bonus, strike.last ? ", should kill" : "");
				}
				SetPhase(Core::Info(weapon).ranged ? Phase::kTurn : Phase::kStep);
				status = Planned(" - ", NameOn(plan->target, plan->limb), plan->chance, plan->critical);
				Pace::Begin();
				SKSE::log::info("strike with {} ({} hand) at {:08X} {}: chance {}, roll {}, {}{}", held.name, plan->left ? "left" : "right", plan->target, NameOn(plan->target, plan->limb), plan->chance, roll,
					strike.hits ? "hit" : "miss", plan->critical ? ", critical" : "");
				return;
			}
			Stop("strikes done");
		}

		void Execute()
		{
			if (queue.Size() == 0) {
				Refuse(T("Queue a strike first"));
				return;
			}
			Sound::Play(Sound::Cue::kStrike);
			plays.clear();
			landed = 0;
			for (const auto& plan : queue.Strikes()) {
				plays.push_back({ plan.target, Planned(" ", NameOn(plan.target, plan.limb), plan.chance, plan.critical), {} });
			}
			state = State::kPlaying;
			viewPitch = std::clamp(Player()->data.angle.x, -0.5f, 0.5f);
			WatchFromOutside();
			NextStrike();
		}

		void SwitchEnemy(int a_step)
		{
			if (enemies.size() < 2) {
				return;
			}
			const auto count = static_cast<int>(enemies.size());
			current = static_cast<std::size_t>((static_cast<int>(current) + a_step + count) % count);
			sinceLook = kLookEvery;
			steady.Start();
			Sound::Play(Sound::Cue::kMove);
		}

		void Choose(const Input::Frame& a_input, const Core::PerLimb<bool>& a_usable)
		{
			if (const auto limb = Core::StepLimb(a_usable, selected, a_input.step); limb != selected) {
				selected = limb;
				Sound::Play(Sound::Cue::kMove);
			}
			const auto push = a_input.push;
			if (push.x == 0.0f && push.y == 0.0f) {
				return;
			}
			if (const auto limb = Core::PickInDirection(Screen::Labels(), a_usable, selected, push)) {
				selected = *limb;
				Sound::Play(Sound::Cue::kMove);
			}
		}

		void SwitchHand()
		{
			const auto other = Game::InHand(Player(), !leftHand);
			if (other.weapon == Core::Weapon::kNone) {
				Refuse(T(other.ground ? "That spell is not aimed at an enemy" : "Your other hand cannot attack"));
				return;
			}
			const auto before = enemies;
			const auto at = current;
			const auto looking = at < before.size() ? before[at] : RE::ActorHandle{};
			leftHand = !leftHand;
			FindEnemies(other.weapon);
			if (enemies.empty()) {
				leftHand = !leftHand;
				enemies = before;
				current = at;
				Refuse(T(spared ? "That spell does nothing to this enemy" : "No enemy close enough for your other hand"));
				return;
			}
			if (const auto same = std::ranges::find(enemies, looking); same != enemies.end()) {
				current = static_cast<std::size_t>(same - enemies.begin());
			}
			sinceLook = 0.0f;
			Look();
			const auto usable = Usable();
			if (!usable[Core::Index(selected)]) {
				selected = Limb::kTorso;
			}
			status = T(leftHand ? "Left Hand: {}" : "Right Hand: {}", other.name);
			SKSE::log::info("now with the {} hand: {}", leftHand ? "left" : "right", other.name);
			Sound::Play(Sound::Cue::kMove);
		}

		void UpdateTargeting(const Input::Frame& a_input, float a_delta)
		{
			const auto& settings = GetSettings();
			if (!TimeControl::Set(settings.stopTime ? 0.0f : settings.slowSpeed)) {
				Stop("something else took over time");
				return;
			}
			if (Player()->AsActorState()->IsStaggered()) {
				Stop("staggered");
				return;
			}
			// Drop enemies that died or left.
			for (std::size_t i = enemies.size(); i-- > 0;) {
				const auto actor = enemies[i].get();
				if (!IsTarget(actor.get())) {
					if (actor) {
						queue.DropTarget(actor->GetFormID());
					}
					enemies.erase(enemies.begin() + static_cast<std::ptrdiff_t>(i));
					if (current > i) {
						--current;
					}
				}
			}
			if (enemies.empty()) {
				Stop("no enemies left");
				return;
			}
			current = std::min(current, enemies.size() - 1);

			sinceLook += a_delta;
			if (sinceLook >= kLookEvery) {
				sinceLook = 0.0f;
				Look();
			}
			Choose(a_input, Usable());
			for (const auto action : a_input.actions) {
				switch (action) {
				case Input::Action::kAdd:
					AddStrike();
					break;
				case Input::Action::kUndo:
					if (!queue.Strikes().empty()) {
						criticalArmed = queue.Strikes().back().critical;
						queue.Pop();
						Sound::Play(Sound::Cue::kUndo);
						status.clear();
					}
					break;
				case Input::Action::kCritical:
					if (criticalArmed) {
						criticalArmed = false;
					} else if (CriticalsReady() <= 0) {
						Refuse(T(queue.HasCritical() ? "Your critical is already in the queue" : "The critical meter is not full yet"));
					} else {
						criticalArmed = true;
						status = T("The next strike you add will be a critical");
						Sound::Play(Sound::Cue::kCritical);
					}
					break;
				case Input::Action::kExecute:
					Execute();
					return;
				case Input::Action::kNextEnemy:
					SwitchEnemy(1);
					break;
				case Input::Action::kPrevEnemy:
					SwitchEnemy(-1);
					break;
				case Input::Action::kHand:
					SwitchHand();
					break;
				case Input::Action::kCancel:
					Sound::Play(Sound::Cue::kClose);
					Stop("cancelled");
					return;
				default:
					break;
				}
			}
			if (const auto target = Current()) {
				const auto  point = Game::LimbPosition(target.get(), Limb::kTorso);
				const float off = Game::DegreesOff(Player(), point);
				if (steady.ShouldTurn(off)) {
					Game::TurnTowards(Player(), point, 1.0f - std::exp(-10.0f * a_delta));
				}
				openFor += a_delta;
				if (openFor > 1.0f && !std::exchange(aimLogged, true)) {
					// Should be close to 0.50, 0.50 with a few degrees at most.
					const auto at = Game::OnScreen(point).value_or(Core::Point{ -1.0f, -1.0f });
					const auto eye = Game::Eye(Player());
					SKSE::log::info("aim after one second: {:.1f} degrees off, enemy at {:.2f}, {:.2f} on the screen, eye ({:.0f}, {:.0f}, {:.0f}), enemy ({:.0f}, {:.0f}, {:.0f})", off,
						at.x, at.y, eye.x, eye.y, eye.z, point.x, point.y, point.z);
				}
			}
		}

		// A limb that should come off. The screen only says so once it really has.
		struct Cutting
		{
			RE::ActorHandle target;
			Limb            limb{};
			std::string     until;  // what the screen says until then
			std::string     then;
			float           left{ 3.0f };
		};
		std::optional<Cutting> cutting;

		// The blow behind a cut and the moment the limb was off, to see that they belong together.
		struct Blow
		{
			using Time = std::chrono::steady_clock::time_point;

			RE::ActorHandle     target;
			Limb                limb{};
			std::optional<Time> fell;
			std::optional<Time> off;
			float               world{ 0.0f };  // what passed in the slowed world since the blow
			bool                told{ true };
		};
		std::optional<Blow>    blow;
		std::optional<CutTime> lastCut;

		void UpdateBlow(float a_delta)
		{
			if (!blow) {
				return;
			}
			const auto now = std::chrono::steady_clock::now();
			const auto target = blow->target.get();
			if (blow->fell && !blow->off) {
				blow->world += a_delta * RE::BSTimer::QGlobalTimeMultiplier();
			}
			if (!target || (blow->fell && now - *blow->fell > std::chrono::seconds(3))) {
				blow.reset();
				return;
			}
			if (!blow->off && Slicing::IsCut(target.get(), blow->limb)) {
				blow->off = now;
			}
			if (blow->fell && blow->off) {
				const std::chrono::duration<float> late = *blow->off - *blow->fell;
				lastCut = CutTime{ target->GetFormID(), late.count(), blow->world, blow->told };
				SKSE::log::info("{} came off {:.3f} seconds after the blow, {:.3f} in the slowed world{}", Core::Info(blow->limb).name, late.count(), blow->world, blow->told ? "" : ", by the written time of its animation");
				blow.reset();
			}
		}

		void UpdateCutting(float a_delta)
		{
			if (!cutting) {
				return;
			}
			const auto target = cutting->target.get();
			if (target && Slicing::IsCut(target.get(), cutting->limb)) {
				const auto change = [](std::string& a_text) {
					if (a_text.starts_with(cutting->until)) {
						a_text = cutting->then + a_text.substr(cutting->until.size());
					}
				};
				change(status);
				const auto last = std::ranges::find_if(plays.rbegin(), plays.rend(), [](const Play& a_play) { return !a_play.result.empty(); });
				if (last != plays.rend()) {
					change(last->result);
				}
				SKSE::log::info("it is off: {}", cutting->then);
				cutting.reset();
			} else if ((cutting->left -= a_delta) <= 0.0f) {
				SKSE::log::warn("{} did not come off, and the screen does not say so", Core::Info(cutting->limb).name);
				cutting.reset();
			}
		}

		// What a strike that hit does: the limb, the critical meter and the words on the screen. a_damage and
		// a_health are the enemy's real health points. Returns how much the body should lose.
		float Land(RE::Actor* a_target, float a_damage, float a_health, bool a_dead)
		{
			++landed;
			strike.struck = true;
			const auto& settings = GetSettings();
			const auto  limb = strike.plan.limb;
			Core::Hit   hit;
			hit.limb = limb;
			hit.weapon = strike.weapon;
			hit.critical = strike.plan.critical;
			hit.damage = a_damage;
			hit.health = a_health;
			hit.maxHealth = Game::MaxHealth(a_target);
			hit.limbLeft = LimbStore::Left(a_target)[Core::Index(limb)];
			hit.cutAllowed = !a_dead && Slicing::CanCut(a_target, limb);
			hit.essential = a_target->IsEssential();
			hit.boss = Game::IsBoss(a_target);
			auto out = Core::Resolve(hit, settings);
			out.kills |= a_dead;
			// We say which limb comes off, if any does.
			Slicing::HoldFramework(1.5f);
			if (out.cuts || out.sever) {
				Slicing::Request(a_target, limb, out.sever, settings.cutHigh);
				blow = Blow{ a_target->GetHandle(), limb, std::chrono::steady_clock::now() };
			}
			if (!out.kills) {
				hurt.push_back({ a_target->GetHandle(), limb, out.limbLeft });
			}
			if (strike.plan.critical) {
				LimbStore::SpendCritical();
			} else {
				LimbStore::AddCritical(Core::CriticalPerHit(Game::WeaponSkill(Player(), strike.held), settings.criticalFill), Core::StoredCriticals(SkillForExtras()));
			}
			strike.heavy = out.kills || out.sever || out.cuts || out.cripples || strike.plan.critical;
			const std::string name = T(Game::LimbName(a_target, limb));
			status = out.kills || out.sever ? T("Killed") : out.cripples ? T("{} Crippled", name) : T("{} Hit", name);
			if (out.sever || out.cuts) {
				cutting = Cutting{ a_target->GetHandle(), limb, status, T(out.sever ? "{} Severed" : "{} Cut Off", name) };
			}
			if ((out.kills || out.sever) && std::uniform_int_distribution<int>{ 0, 99 }(dice) < Core::SecondWindChance(SkillForExtras())) {
				auto*       values = Player()->AsActorValueOwner();
				const auto  pool = strike.held.magic ? RE::ActorValue::kMagicka : RE::ActorValue::kStamina;
				const float missing = values->GetPermanentActorValue(pool) - values->GetActorValue(pool);
				values->RestoreActorValue(pool, std::max(0.0f, missing));
				status += " - " + T(strike.held.magic ? "Magicka Restored" : "Stamina Restored");
			}
			SKSE::log::info("hit {}: base {:.1f}, dealt {:.1f} of {:.1f} health, limb {:.2f} -> {:.2f}, boss {}, {}", name, hit.damage, out.bodyDamage, hit.health, hit.limbLeft,
				out.limbLeft, hit.boss, status);
			return out.bodyDamage;
		}

		// The game has already taken the health for a spell when we hear of it, so only the difference is ours.
		void LandSpell(RE::Actor* a_target)
		{
			const bool  dead = a_target->IsDead();
			float lost = std::max(0.0f, strike.healthSeen - Game::Health(a_target));
			if (auto* spell = strike.spray && strike.hits ? strike.held.magic : nullptr) {
				// Two seconds are long enough for others to hurt it too; that is not our strike.
				lost = std::min(lost, Game::SpellDamage(spell, a_target) * Core::kSprayTime * 2.5f);
			}
			if (!dead && lost < 0.5f && strike.sinceTouch < 0.5f) {
				return;  // the damage comes a moment after the touch
			}
			strike.resolved = true;
			if (strike.hits && strike.held.magic) {
				spellExpected = Game::SpellDamage(strike.held.magic, a_target) * (strike.spray ? Core::kSprayTime : 1.0f);
				spellWas = lost;
			}
			if (!strike.hits) {
				if (!dead) {
					a_target->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kHealth, lost);
					if (auto* spell = strike.already ? nullptr : strike.held.magic) {
						Game::EndSpell(spell, a_target);
					}
				}
				status = T(dead ? "Killed" : "Miss");
			} else if (!dead && lost < 0.5f) {
				// Calm, Fear, Paralyze and the like. Too strong an enemy shrugs them off, as always.
				const bool works = Game::Works(strike.held.magic, a_target);
				status = works ? T("{} Took Hold", strike.held.name) : T("No Effect");
				landed += works ? 1 : 0;
				if (strike.plan.critical) {
					LimbStore::SpendCritical();
				}
				strike.struck = true;
			} else {
				if (strike.held.magic) {
					SKSE::log::info("damage of {}: expected {:.1f}, was {:.1f}", strike.held.name, Game::SpellDamage(strike.held.magic, a_target) * (strike.spray ? Core::kSprayTime : 1.0f), lost);
				}
				const float more = Land(a_target, lost, strike.healthSeen, dead) - lost;
				if (!dead && more > 0.0f) {
					a_target->DoDamage(more, Player(), true);
				} else if (!dead && more < 0.0f) {
					a_target->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kHealth, -more);
				}
			}
			SetPhase(Phase::kAfter);
		}

		// Somebody stepped in front, or a summoned creature did: one more try before the strike is given up.
		void Blocked()
		{
			if (const auto target = strike.target.get(); target && Range(target.get()) > kGone) {
				Refund("Too Far Away");
				return;
			}
			if (strike.again || strike.held.scroll) {
				Refund("Something was in the way");
				return;
			}
			SKSE::log::info("something was in the way; shooting once more");
			if (strike.weapon == Core::Weapon::kSpell) {
				GiveBack();
			}
			strike.again = true;
			strike.arrow = 0;
			strike.arrowPassed = strike.attacking = strike.flowing = strike.touched = strike.seen = false;
			strike.sinceTouch = strike.flowed = 0.0f;
			strike.bends = strike.tries = 0;
			SetPhase(Phase::kTurn);
		}

		// Flames and the like: the button is held for a while, and what they did is counted at the end.
		void UpdateSpray(RE::Actor* a_target)
		{
			using Cast = RE::MagicCaster::State;
			const auto cast = Game::CastState(leftHand);
			const bool flowing = cast == Cast::kStartCast || cast == Cast::kFiring || cast == Cast::kCasting || (strike.held.staff && strike.seen);
			auto*      spell = strike.held.magic;
			switch (strike.phase) {
			case Phase::kTurn:
				if (strike.time >= 0.12f && (cast == Cast::kNone || strike.game > 1.5f)) {
					Input::Attack(true, leftHand);
					SetPhase(Phase::kDraw);
				}
				break;
			case Phase::kDraw:
				if (flowing) {
					strike.healthSeen = Game::Health(a_target);
					strike.flowing = strike.touched = true;
					strike.flowed = 0.0f;
					SetPhase(Phase::kFlight);
				} else if (strike.time > 3.0f + 2.5f * (spell ? spell->GetChargeTime() : 0.0f)) {  // Lightning Storm charges for three seconds, and we play at half speed
					SKSE::log::info("the held spell did not start, state {}", static_cast<int>(cast));
					Input::Attack(false);
					Game::CancelAttack(leftHand);
					if (++strike.tries > 2) {
						Refund("Could not cast");
					} else {
						SetPhase(Phase::kTurn);
					}
				}
				break;
			case Phase::kFlight:
				{
					const bool dead = a_target->IsDead();
					if (!strike.hits && !dead) {
						// A strike that misses must do nothing, even when the edge of the flames touches.
						if (const float lost = strike.healthSeen - Game::Health(a_target); lost > 0.0f) {
							a_target->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kHealth, lost);
						}
					}
					if (strike.flowed == 0.0f) {
						// Magicka that runs out ends it early.
						if (dead || !spell || strike.game >= Core::kSprayTime || (!flowing && strike.game > 0.3f)) {
							Input::Attack(false);
							strike.flowed = std::max(0.01f, strike.game);
						}
						return;
					}
					if (!dead && strike.game < strike.flowed + 0.15f) {
						return;
					}
					const float lost = strike.healthSeen - Game::Health(a_target);
					SKSE::log::info("sprayed for {:.1f} s, {:.1f} health lost, {:.0f} units away", strike.flowed, lost, Range(a_target));
					if (strike.hits && !dead && lost < 0.5f) {
						if (!spell || Range(a_target) > Game::SpellReach(spell) || Game::Visibility(Player(), a_target, strike.plan.limb) <= 0.0f) {
							Blocked();
							return;
						}
						const float damage = Game::SpellDamage(spell, a_target) * std::min(strike.flowed, Core::kSprayTime);
						SKSE::log::warn("the spray did not register; giving its {:.1f} damage ourselves", damage);
						a_target->DoDamage(damage, Player(), true);
						Game::SideDamage(spell, a_target, damage);
					}
					LandSpell(a_target);
				}
				break;
			default:
				break;
			}
		}

		void UpdateSpell(RE::Actor* a_target)
		{
			using Cast = RE::MagicCaster::State;
			const auto cast = Game::CastState(leftHand);
			auto*      spell = strike.held.magic;
			switch (strike.phase) {
			case Phase::kTurn:
				if (strike.time >= 0.12f && (cast == Cast::kNone || strike.game > 1.5f)) {
					Input::Attack(true, leftHand);
					SetPhase(Phase::kDraw);
				}
				break;
			case Phase::kDraw:
				if (strike.held.staff) {
					// Held until it is charged; it may also shoot before we let go.
					strike.attacking |= cast == Cast::kReady;
					if (strike.game >= (strike.attacking ? 0.7f : 2.5f)) {
						SKSE::log::info("letting go of the staff, cast state {}", static_cast<int>(cast));
						Input::Attack(false);
						SetPhase(Phase::kRelease);
					}
				} else if (cast == Cast::kReady) {
					if (!std::exchange(strike.attacking, true)) {
						strike.time = strike.game = 0.0f;
					} else if (strike.game >= 0.1f) {
						Input::Attack(false);
						SetPhase(Phase::kRelease);
					}
				} else if ((cast == Cast::kNone && strike.time > 1.5f) || strike.time > 10.0f) {
					Input::Attack(false);
					Game::CancelAttack(leftHand);
					if (++strike.tries < 2) {
						SetPhase(Phase::kTurn);
					} else if (strike.tries == 2 && spell && !strike.held.scroll && Game::CastNow(spell, a_target, leftHand)) {
						SKSE::log::warn("the hands did not cast; cast directly");
						SetPhase(Phase::kRelease);
					} else {
						Refund("Could not cast");
					}
				}
				break;
			case Phase::kRelease:
				if (strike.held.instant && !strike.touched && strike.game > 0.6f && spell) {
					// The game wants the crosshair exactly on the enemy for these. The hands have cast and paid already.
					if (!a_target->IsDead() && !Game::Works(spell, a_target)) {
						SKSE::log::info("{} is led to its target", strike.held.name);
						Game::CastNow(spell, a_target, leftHand, true);
					}
					strike.touched = true;
				}
				if (strike.touched) {
					SetPhase(Phase::kFlight);
				} else if (strike.time > 2.5f && strike.held.staff && ++strike.tries < 3) {
					if (strike.tries == 2 && spell) {
						SKSE::log::warn("the staff did not shoot; cast directly");
						Player()->AsActorValueOwner()->DamageActorValue(Pool(strike.held), strike.plan.cost);
						Game::CastNow(spell, a_target, leftHand, true);
						SetPhase(Phase::kRelease);
					} else {
						SetPhase(Phase::kTurn);
					}
				} else if (strike.time > 2.5f) {
					Refund("Could not cast");
				}
				break;
			case Phase::kFlight:
				Input::Attack(false);
				if (strike.held.whole && !strike.touched && spell && Game::Works(spell, a_target) && (!strike.already || (strike.hits && strike.game > 1.2f))) {
					strike.touched = true;  // the game does not announce every spell that does no harm
				}
				if (strike.touched) {
					LandSpell(a_target);
				} else if (strike.beam && strike.hits && !strike.held.whole && strike.game > 0.3f && spell) {
					// Lightning is drawn in an instant and the game does not always find the enemy with it.
					strike.healthSeen = Game::Health(a_target);
					strike.touched = true;
					const float damage = Game::SpellDamage(spell, a_target);
					SKSE::log::warn("the lightning did not register; giving its {:.1f} damage ourselves", damage);
					a_target->DoDamage(damage, Player(), true);
					Game::SideDamage(spell, a_target, damage);
				} else if (!strike.hits && (strike.arrowPassed || strike.game > (strike.cone ? 5.0f : 1.5f))) {
					strike.resolved = true;
					status = T("Miss");
					SetPhase(Phase::kAfter);
				} else if (strike.game > (strike.cone ? 5.0f : 2.0f) || (strike.arrowPassed && strike.game > 0.4f)) {
					Blocked();
				}
				break;
			default:
				break;
			}
		}

		void UpdateRanged(RE::Actor* a_target)
		{
			auto*      player = Player();
			const auto attack = player->AsActorState()->GetAttackState();
			switch (strike.phase) {
			case Phase::kTurn:
				if (strike.tries > 0 && strike.time < 3.5f) {
					// The bow did not come up. Putting it away and taking it out again helps.
					if (strike.next < 1.0f) {
						strike.next = 1.0f;
						player->DrawWeaponMagicHands(false);
					} else if (strike.next < 2.0f && strike.time > 1.4f) {
						strike.next = 2.0f;
						player->DrawWeaponMagicHands(true);
					}
				} else if (strike.time >= 0.12f) {
					strike.next = 0.0f;
					Game::StartAttack(leftHand);
					SetPhase(Phase::kDraw);
				}
				break;
			case Phase::kDraw:
				if (attack == RE::ATTACK_STATE_ENUM::kBowDrawn) {
					// A moment more, so the arrow gets its full power.
					if (std::exchange(strike.attacking, true) == false) {
						strike.time = strike.game = 0.0f;
					} else if (strike.game >= 0.2f) {
						Game::ReleaseArrow();
						SetPhase(Phase::kRelease);
					}
				} else if (attack == RE::ATTACK_STATE_ENUM::kNone && strike.time > 1.5f) {
					Game::CancelAttack(leftHand);
					if (++strike.tries > 2) {
						Refund("Could not draw");
					} else {
						SetPhase(Phase::kTurn);
					}
				} else if (strike.time > 10.0f) {
					Refund("Could not draw");
				}
				break;
			case Phase::kRelease:
				if (strike.time > 2.5f) {
					if (++strike.tries > 2) {
						Refund("No arrow was fired");
					} else {
						SetPhase(Phase::kTurn);
					}
				}
				break;
			case Phase::kFlight:
				if (strike.resolved || a_target->IsDead()) {
					if (!strike.resolved) {
						status = T("Already Down");
					}
					SetPhase(Phase::kAfter);
				} else if (!strike.hits && (strike.arrowPassed || strike.game > 1.5f)) {
					strike.resolved = true;
					status = T("Miss");
					SetPhase(Phase::kAfter);
				} else if (strike.hits && (strike.game > std::clamp(Range(a_target) / std::max(strike.arrowSpeed, 1000.0f) + 1.0f, 2.0f, 4.0f) || (strike.arrowPassed && strike.game > 0.4f))) {
					Blocked();
				}
				break;
			default:
				break;
			}
		}

		// What this strike should do if it lands.
		Core::Outcome Likely(RE::Actor* a_target)
		{
			const auto& settings = GetSettings();
			Core::Hit   hit;
			hit.limb = strike.plan.limb;
			hit.weapon = strike.weapon;
			hit.critical = strike.plan.critical;
			hit.damage = Game::RawDamage(strike.held) * strike.bonus * Game::PlayerDamageMult() * (1.0f - Felt(Game::ArmorOf(a_target), hit.limb, strike.weapon) / 100.0f);
			hit.health = Game::Health(a_target);
			hit.maxHealth = Game::MaxHealth(a_target);
			hit.limbLeft = LimbStore::Left(a_target)[Core::Index(hit.limb)];
			hit.cutAllowed = Slicing::CanCut(a_target, hit.limb);
			hit.essential = a_target->IsEssential();
			hit.boss = Game::IsBoss(a_target);
			return Core::Resolve(hit, settings);
		}

		// This strike will kill. Now and then the game's own way to end it takes the place of the swing.
		bool WantsKill(RE::Actor* a_target)
		{
			if (strike.plain || !strike.hits || (!GetSettings().killMoves && !rigged)) {
				return false;
			}
			strike.plain = true;  // asked once
			const auto out = Likely(a_target);
			if ((!out.kills && !(rigged && rigKill)) || !KillMoves::CanPlay(a_target)) {
				return false;
			}
			strike.behead = KillMoves::CanBehead(a_target) && strike.plan.limb == Limb::kHead && (out.cuts || out.sever);
			const float roll = std::uniform_real_distribution<float>{ 0.0f, 100.0f }(dice);
			SKSE::log::info("this strike should kill; kill animation roll {:.0f} of {:.0f}{}", roll, GetSettings().killMoveChance, strike.behead ? ", beheading" : "");
			return rigged ? rigKill : roll < GetSettings().killMoveChance;
		}

		// The blow of the animation has fallen.
		void LandKill(RE::Actor* a_target)
		{
			strike.resolved = true;
			++killMoves;
			Land(a_target, strike.healthSeen, strike.healthSeen, true);
			if (strike.behead) {
				if (!Slicing::IsCut(a_target, Limb::kHead)) {
					Slicing::Request(a_target, Limb::kHead, false, GetSettings().cutHigh);
				}
				cutting = Cutting{ a_target->GetHandle(), Limb::kHead, T("Killed"), T("{} Cut Off", T(Game::LimbName(a_target, Limb::kHead))) };
			}
		}

		bool PlayKill(RE::Actor* a_target)
		{
			if (!KillMoves::Play(a_target, strike.behead, strike.unseen, strike.pick, strike.move, strike.moment)) {
				return false;
			}
			strike.asked = true;
			SetPhase(Phase::kKill);
			if (strike.behead) {
				blow = Blow{ a_target->GetHandle(), Limb::kHead };
			}
			return true;
		}

		float PlaybackSpeed();

		// In a beheading the head goes when the blade is at the neck. The game does that itself, most of the time;
		// the body only dies up to a second later.
		void UpdateNeck(RE::Actor* a_target, float a_delta)
		{
			bool there = false;
			for (const auto& [event, yours] : KillMoves::Heard()) {
				SKSE::log::info("{:.2f} into the animation: {} ({})", strike.game, event, yours ? "you" : "enemy");
				there |= event.size() >= 10 && _stricmp(event.c_str() + event.size() - 10, "Decapitate") == 0;
			}
			const float written = KillMoves::NeckMoment();
			if (!strike.behead || written <= 0.0f) {
				return;
			}
			if (!strike.atNeck && (there || strike.game > written + 0.45f)) {
				strike.atNeck = true;
				SKSE::log::info("the blade is at the neck, {:.2f} into the animation, written at {:.2f}{}", strike.game, written, there ? "" : "; it did not say so");
				if (blow) {
					const std::chrono::duration<float> since{ there ? 0.0f : (strike.game - written) / std::max(PlaybackSpeed(), 0.1f) };
					blow->fell = std::chrono::steady_clock::now() - std::chrono::duration_cast<std::chrono::milliseconds>(since);
					blow->told = there;
				}
			} else if (strike.atNeck) {
				strike.sinceNeck += a_delta;
				// Next-Gen Decapitations does it for the game, in a few steps, so give it time: two would mean two heads.
				// The world hardly moves meanwhile.
				if (strike.sinceNeck > 0.35f && !strike.helped && !Slicing::IsCut(a_target, Limb::kHead) && !a_target->IsDead()) {
					strike.helped = true;
					SKSE::log::info("the game left the head on, so it dies now and we cut it");
					KillMoves::Finish(a_target);
				}
			}
		}

		void SwingInstead(RE::Actor* a_target)
		{
			KillMoves::Release(a_target);
			SetPhase(Phase::kStep);
		}

		void UpdateKill(RE::Actor* a_target, float a_delta)
		{
			Slicing::HoldFramework(1.0f);
			if (!strike.asked) {
				if (a_target->IsDead()) {
					Refund("Already Down");
				} else if (strike.game >= std::max(0.1f, strike.next) && !PlayKill(a_target)) {
					// The game refuses while an attack or a spell is still under way, so stop that and ask again.
					// Those who are down are always refused.
					if (strike.game < 0.4f && !KillMoves::IsDown(a_target)) {
						KillMoves::Prepare(a_target);
						strike.next = strike.game + 0.1f;
					} else {
						SwingInstead(a_target);
					}
				}
				return;
			}
			UpdateNeck(a_target, a_delta);
			const bool playing = KillMoves::IsRunning(a_target);
			if (playing && !std::exchange(strike.killing, true)) {
				SKSE::log::info("the kill animation runs");
			}
			if (strike.game > 0.5f && !std::exchange(strike.told, true)) {
				SKSE::log::info("half a second in: {}", KillMoves::Report(a_target));
			}
			if (a_target->IsDead() && !strike.resolved) {
				SKSE::log::info("it died {:.2f} into the animation, its blow is at {:.2f}", strike.game, strike.moment);
				LandKill(a_target);
			}
			if (!strike.resolved) {
				strike.healthSeen = Game::Health(a_target);
			}
			// The pair comes apart at the killing blow. This is for one that does not.
			const float over = strike.moment * 1.5f + 0.5f;
			const bool  together = KillMoves::Joined(a_target);
			strike.joined |= together;
			if (!strike.resolved && !strike.joined) {
				if (strike.game > 0.8f) {
					SKSE::log::warn("the two did not come together: {}", KillMoves::Report(a_target));
					KillMoves::Release(a_target);
					Player()->NotifyAnimationGraph("pairedStop");
					a_target->NotifyAnimationGraph("pairedStop");
					if (!PlayKill(a_target)) {
						SwingInstead(a_target);
					}
				}
			} else if (!strike.resolved && (strike.game > over || !together)) {
				if (strike.game > over + 1.5f) {
					SKSE::log::warn("nothing kills it");
					SwingInstead(a_target);
				} else if (strike.game >= strike.next) {
					strike.next = strike.game + 0.4f;
					SKSE::log::warn("the blow has fallen and it still stands, so it dies now; {}", KillMoves::Report(a_target));
					KillMoves::Finish(a_target);
				}
			} else if (strike.resolved && (!playing || strike.game > over + 2.5f)) {
				KillMoves::Release(a_target);
				SetPhase(Phase::kAfter);
			}
		}

		// Follows the blade through the swing: did it reach the enemy?
		void FollowBlade(RE::Actor* a_target)
		{
			float away = Game::BladeDistance(strike.held, leftHand, a_target, strike.blade);
			if (strike.held.weapon == Core::Weapon::kClaws) {
				// The game picks the paw, whichever hand was asked for.
				if (const float other = Game::BladeDistance(strike.held, !leftHand, a_target, strike.otherPaw); other >= 0.0f) {
					away = away < 0.0f ? other : std::min(away, other);
				}
			}
			if (away < 0.0f) {
				return;
			}
			strike.nearest = std::min(strike.nearest, away);
			// From the bone to the skin and what is worn on it; someone on their knees is easily passed over.
			const float body = IsBig(a_target) ? 45.0f : KillMoves::IsDown(a_target) ? 30.0f : 18.0f;
			if (strike.touchedAt < 0.0f && away <= body) {
				strike.touchedAt = strike.game;
			}
		}

		void UpdateMelee(RE::Actor* a_target, float a_delta)
		{
			const auto attack = Player()->AsActorState()->GetAttackState();
			const bool swinging = attack != RE::ATTACK_STATE_ENUM::kNone;
			float      gap = 0.0f;
			switch (strike.phase) {
			case Phase::kStep:
				gap = Short(a_target, strike.tries > 0 ? std::nullopt : std::optional(strike.plan.limb));
				if (gap < strike.closest - 4.0f) {
					strike.closest = gap;
					strike.closestAt = strike.game;
				}
				// Its own body is in the way: that is as close as anyone gets, so swing from here.
				if (const bool stuck = strike.game > strike.closestAt + 0.5f || strike.game > 2.5f; gap > 0.0f && !(stuck && IsBig(a_target))) {
					Input::Walk(true);
					if (strike.game > 2.5f) {
						Refund("The way is blocked");
					}
				} else if (Input::Walk(false); !swinging || strike.game > 1.5f) {  // close enough: stand still, also while the last swing ends
					if (WantsKill(a_target)) {
						strike.pick = rigged ? 0 : static_cast<std::uint32_t>(dice());
						KillMoves::Prepare(a_target);
						SetPhase(Phase::kKill);
						break;
					}
					strike.attacking = false;
					strike.blade = {};
					strike.nearest = 1e9f;
					strike.touchedAt = -1.0f;
					Game::StartAttack(leftHand);
					SetPhase(Phase::kSwing);
				}
				break;
			case Phase::kKill:
				UpdateKill(a_target, a_delta);
				break;
			case Phase::kSwing:
				// Not the tail of the swing before this one.
				strike.attacking |= attack == RE::ATTACK_STATE_ENUM::kDraw || attack == RE::ATTACK_STATE_ENUM::kSwing || attack == RE::ATTACK_STATE_ENUM::kHit;
				if (swinging && attack != RE::ATTACK_STATE_ENUM::kDraw) {
					FollowBlade(a_target);
				}
				if (strike.resolved) {
					SetPhase(Phase::kAfter);
				} else if (strike.hits && strike.touchedAt >= 0.0f && strike.game > strike.touchedAt + 0.08f) {
					// The blade is at the body and the game has not counted it, so we do, now and not after the swing.
					const auto  limb = strike.plan.limb;
					const float health = Game::Health(a_target);
					const float damage = Game::RawDamage(strike.held) * strike.bonus * Game::PlayerDamageMult() * (1.0f - Felt(Game::ArmorOf(a_target), limb, strike.weapon) / 100.0f);
					SKSE::log::warn("the blade touched the body ({:.0f} from the bone) and the game did not count it; giving its {:.1f} damage", strike.nearest, damage);
					strike.resolved = strike.given = true;
					++given;
					bladeAway = std::max(bladeAway, strike.nearest);
					a_target->DoDamage(Land(a_target, damage, health, false), Player(), true);
					SetPhase(Phase::kAfter);
				} else if ((!strike.attacking && strike.game > 0.6f && strike.time > 0.6f) || (strike.attacking && !swinging) || strike.game > 4.0f) {
					if (strike.attacking && !strike.hits) {
						strike.resolved = true;
						status = T("Miss");
						SetPhase(Phase::kAfter);
					} else if (++strike.tries > 2) {
						// The blade never reached the enemy, so nothing may happen to them.
						Refund("The swing did not connect");
					} else {
						SKSE::log::info("swing did not connect, trying again; {:.0f} units away, {:.0f} too far, the blade came within {:.0f}", Range(a_target), Short(a_target, strike.plan.limb), strike.nearest);
						SetPhase(Phase::kStep);
					}
				}
				break;
			default:
				break;
			}
		}

		// Seconds to look at what a strike did. Longer on the last one.
		float LookTime() { return queue.Size() == 0 ? (strike.heavy ? 2.6f : 1.6f) : strike.heavy ? 1.5f : strike.struck ? 0.8f : 0.3f; }

		float PlaybackSpeed()
		{
			const auto& settings = GetSettings();
			if (strike.phase == Phase::kAfter && strike.heavy && !strike.atNeck && strike.time < kImpactTime) {
				return kImpactSpeed;
			}
			// A beheading has its slow motion at the neck, so that the blade is still there when the head comes off.
			if (strike.phase == Phase::kKill && strike.atNeck && strike.sinceNeck < kNeckTime) {
				return kImpactSpeed;
			}
			if (strike.phase == Phase::kAfter && queue.Size() > 0 && strike.time >= LookTime()) {
				return std::max(kRecoverSpeed, Core::Info(strike.weapon).ranged ? 0.0f : settings.meleeSpeed);
			}
			if (!Core::Info(strike.weapon).ranged) {
				if (strike.phase == Phase::kKill && strike.moment > 5.0f) {
					return 1.0f;  // riding a dragon takes long enough
				}
				return settings.meleeSpeed;
			}
			// A shot from hiding that kills is watched all the way, slower.
			// Nocking and drawing, or charging a spell, is only waiting: at normal speed. The shot itself is what is worth watching.
			if (!strike.spray && (strike.phase == Phase::kTurn || strike.phase == Phase::kDraw || strike.phase == Phase::kRelease)) {
				return 1.0f;
			}
			return strike.phase == Phase::kFlight && !strike.spray ? settings.rangedSpeed * (strike.last ? 0.6f : 1.0f) : std::max(settings.rangedSpeed, kShotAfterSpeed);
		}

		// Who moves how fast right now.
		void UpdatePace()
		{
			using Core::Moment;
			if (state == State::kTargeting) {
				Pace::Set(Core::PaceFor(Moment::kChoosing, GetSettings().stopTime ? 0.0f : GetSettings().slowSpeed), 0);
			} else if (state == State::kPlaying) {
				const bool   ranged = Core::Info(strike.weapon).ranged;
				const float  speed = PlaybackSpeed();
				const Moment moment = strike.phase == Phase::kAfter  ? (speed == kImpactSpeed ? Moment::kImpact : Moment::kAfter) :
				                      strike.phase == Phase::kKill ? Moment::kPair :
				                      strike.phase == Phase::kFlight && !strike.spray ? Moment::kFlight :
				                      ranged                         ? Moment::kDraw :
				                                                       Moment::kSwing;
				const auto   target = strike.target.get();
				Pace::Set(Core::PaceFor(moment, speed), target ? target->GetFormID() : 0);
			} else {
				Pace::Clear();
			}
		}

		// As in Fallout 4: called while the strikes play, for the one being made or else the next one.
		void CallCritical()
		{
			const bool alreadyOut = strike.resolved || strike.phase == Phase::kFlight || strike.phase == Phase::kAfter;
			if (CriticalsReady() <= 0 || (!alreadyOut && strike.plan.critical) || (alreadyOut && queue.Criticals() == static_cast<int>(queue.Size()))) {
				Sound::Play(Sound::Cue::kRefuse);
				return;
			}
			auto play = std::ranges::find_if(plays, [](const Play& a_play) { return a_play.result.empty(); });
			auto limb = strike.plan.limb;
			auto on = strike.plan.target;
			if (!alreadyOut) {
				strike.plan.critical = true;
				strike.plan.chance = 100;
				strike.hits = true;
				status = std::format("{} - {}", NameOn(on, limb), T("Critical"));
			} else {
				const auto next = std::ranges::find_if(queue.Strikes(), [](const Core::Strike& a_plan) { return !a_plan.critical; });
				limb = next->limb;
				on = next->target;
				// The queue is the tail of the list on the screen.
				play = plays.end() - (queue.Strikes().end() - next);
				queue.MakeNextCritical();
			}
			if (play != plays.end()) {
				play->text = Planned(" ", NameOn(on, limb), 100, true);
			}
			SKSE::log::info("critical called for the {} strike: {}", alreadyOut ? "next" : "current", NameOn(on, limb));
			Sound::Play(Sound::Cue::kCritical);
		}

		void UpdatePlaying(const Input::Frame& a_input, float a_delta)
		{
			for (const auto action : a_input.actions) {
				if (action == Input::Action::kCancel) {
					Stop("cancelled");
					return;
				}
				if (action == Input::Action::kCritical) {
					CallCritical();
				}
			}
			auto* player = Player();
			if (player->IsInKillMove() && strike.phase != Phase::kKill && strike.phase != Phase::kAfter) {
				Stop("a kill move started");
				return;
			}
			if (!TimeControl::Set(PlaybackSpeed())) {
				Stop("something else took over time");
				return;
			}
			strike.time += a_delta;
			strike.game += a_delta * PlaybackSpeed();

			// Knocked off balance: try the same strike again once we stand, instead of losing the whole queue.
			if (player->AsActorState()->IsStaggered() && strike.phase != Phase::kFlight && strike.phase != Phase::kAfter) {
				if (strike.staggered == 0.0f) {
					SKSE::log::info("off balance during a strike; waiting to try again");
				}
				strike.staggered += a_delta;
				Game::CancelAttack(leftHand);
				Input::Attack(false);  // so that the next try is a new press
				Input::Walk(false);
				if (strike.staggered > 6.0f) {
					Refund("Knocked off balance");
				} else if (strike.phase != Phase::kRelease) {
					strike.attacking = false;
					SetPhase(Core::Info(strike.weapon).ranged ? Phase::kTurn : Phase::kStep);
				}
				return;
			}

			const auto target = strike.target.get();
			if (strike.phase == Phase::kAfter) {
				if (strike.countedAt >= 0.0f && target) {
					const float before = strike.nearest;
					FollowBlade(target.get());
					const float since = strike.game - strike.countedAt;
					if (strike.nearest < before) {
						SKSE::log::info("the paw is {:.0f} from the nearest bone, {:.2f} s after the game counted it", strike.nearest, since);
					}
					if (since > 0.3f) {
						strike.countedAt = -1.0f;
						bladeAway = std::max(bladeAway, strike.nearest);
					}
				}
				const bool ready = player->AsActorState()->GetAttackState() == RE::ATTACK_STATE_ENUM::kNone;
				if ((strike.time >= LookTime() && ready) || strike.game > 2.5f) {
					NextStrike();
				}
				return;
			}
			if (!target || (target->IsDead() && !strike.resolved && !strike.touched && strike.phase != Phase::kKill)) {
				Refund("Already Down");
				return;
			}
			// A dragon that flies off is not shot at until it is a dot in the sky.
			if (Core::Info(strike.weapon).ranged && (strike.phase == Phase::kTurn || strike.phase == Phase::kDraw) && !strike.flowing && Range(target.get()) > kGone) {
				Refund("Too Far Away");
				return;
			}
			if (strike.spray) {
				auto point = Game::LimbPosition(target.get(), strike.plan.limb);
				if (!strike.hits) {
					auto side = point - player->GetPosition();
					side = { side.y, -side.x, 0.0f };
					side.Unitize();
					point += side * (strikeNumber % 2 == 0 ? 130.0f : -130.0f);
				}
				Game::TurnTowards(player, point, 1.0f - std::exp(-14.0f * a_delta));
			} else if (strike.phase != Phase::kFlight && strike.phase != Phase::kKill) {
				// A blade is swung at the body; our own rules say which limb it hurts.
				Game::TurnTowards(player, Core::Info(strike.weapon).ranged ? Game::LimbPosition(target.get(), strike.plan.limb) : SwingAt(target.get(), strike.plan.limb, strike.tries), 1.0f - std::exp(-14.0f * a_delta));
			}
			if (strike.weapon == Core::Weapon::kSpell) {
				if (strike.touched) {
					strike.sinceTouch += a_delta * PlaybackSpeed();
				} else {
					strike.healthSeen = Game::Health(target.get());
				}
				strike.spray ? UpdateSpray(target.get()) : UpdateSpell(target.get());
			} else if (Core::Info(strike.weapon).ranged) {
				UpdateRanged(target.get());
			} else {
				UpdateMelee(target.get(), a_delta);
			}
		}

		Core::PerLimb<bool> Cuttable(RE::Actor* a_target)
		{
			Core::PerLimb<bool> out{};
			for (std::size_t i = 0; i < out.size(); ++i) {
				out[i] = Slicing::CanCut(a_target, static_cast<Limb>(i));
			}
			return out;
		}

		void UpdateFinisher(const Input::Frame& a_input, float a_delta)
		{
			const auto& settings = GetSettings();
			const auto  target = finisher.target.get();
			finisher.time += a_delta;
			if (!target || !target->Is3DLoaded()) {
				Stop("the enemy is gone");
				return;
			}
			if (finisher.waiting) {
				if (target->IsDead()) {
					if (!TimeControl::Set(settings.slowSpeed)) {
						Stop("something else is slowing time");
						return;
					}
					finisher.waiting = false;
					finisher.time = 0.0f;
					selected = finisher.limb;
					Input::Capture(true);
				} else if (finisher.time > 0.5f) {
					Stop("the enemy survived");
				}
				return;
			}
			if (!TimeControl::Set(settings.slowSpeed)) {
				Stop("something else took over time");
				return;
			}
			Slicing::HoldFramework(1.0f);
			Choose(a_input, finisher.usable);
			bool cut = finisher.time >= settings.finisherTime;
			for (const auto action : a_input.actions) {
				if (action == Input::Action::kCancel) {
					Stop("finisher cancelled");
					return;
				}
				cut |= action == Input::Action::kAdd || action == Input::Action::kExecute;
			}
			if (cut) {
				Slicing::Request(target.get(), selected, false, settings.cutHigh);
				blow = Blow{ target->GetHandle(), selected, std::chrono::steady_clock::now() };
				Stop("finisher done");
			}
		}

		void PlaceLimbs(Screen::View& a_view, RE::Actor* a_target)
		{
			const auto torso = Game::OnScreen(Game::LimbPosition(a_target, Limb::kTorso));
			const auto anatomy = Game::AnatomyOf(a_target);
			a_view.body = anatomy.body;
			const auto left = LimbStore::Left(a_target);
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				auto&      limb = a_view.limbs[i];
				const auto point = Game::OnScreen(Game::LimbPosition(a_target, static_cast<Limb>(i)));
				limb.shown = torso && point && (anatomy.Has(static_cast<Limb>(i)) || static_cast<Limb>(i) == Limb::kTorso);
				limb.point = point.value_or(torso.value_or(Core::Point{ 0.5f, 0.5f }));
				limb.left = left[i];
				limb.crippled = left[i] <= 0.0f;
			}
		}

		// What the strikes should do: one on each limb, and all those chosen so far.
		void Foresee(Screen::View& a_view, RE::Actor* a_target)
		{
			const auto& settings = GetSettings();
			const auto  armor = Game::ArmorOf(a_target);
			const float mult = Game::PlayerDamageMult();
			const std::array hands{ Game::InHand(Player(), false), Game::InHand(Player(), true) };
			std::array<float, 2> raw{};
			for (std::size_t i = 0; i < hands.size(); ++i) {
				if (hands[i].weapon == Core::Weapon::kSpell) {
					raw[i] = hands[i].magic ? Game::SpellDamage(hands[i].magic, a_target) * (Game::IsSpray(hands[i].magic) ? Core::kSprayTime : 1.0f) : 0.0f;
				} else if (hands[i].weapon != Core::Weapon::kNone) {
					raw[i] = Game::RawDamage(hands[i]) * mult;
				}
			}
			const std::array sneak{ Game::SneakBonus(hands[0], a_target), Game::SneakBonus(hands[1], a_target) };
			// Only the first strike comes as a surprise.
			const auto hit = [&](Limb a_limb, bool a_left, bool a_critical, bool a_first) {
				const auto& held = hands[a_left ? 1 : 0];
				Core::Hit   out;
				out.limb = a_limb;
				out.weapon = held.weapon;
				out.critical = a_critical;
				out.damage = raw[a_left ? 1 : 0] * (a_first ? sneak[a_left ? 1 : 0] : 1.0f) * (held.weapon == Core::Weapon::kSpell ? 1.0f : 1.0f - Felt(armor, a_limb, held.weapon) / 100.0f);
				out.maxHealth = Game::MaxHealth(a_target);
				out.cutAllowed = Slicing::CanCut(a_target, a_limb);
				out.essential = a_target->IsEssential();
				out.boss = Game::IsBoss(a_target);
				return out;
			};
			const Core::Outlook now{ Game::Health(a_target), LimbStore::Left(a_target) };
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				auto after = now;
				a_view.limbs[i].damage = raw[leftHand ? 1 : 0] > 0.0f && a_view.limbs[i].usable ? static_cast<int>(std::lround(Core::Expect(after, hit(static_cast<Limb>(i), leftHand, criticalArmed, queue.Size() == 0), settings))) : 0;
			}
			auto  after = now;
			float total = 0.0f;
			bool  first = true;
			for (const auto& plan : queue.Strikes()) {
				const bool surprise = std::exchange(first, false);
				if (plan.target == a_target->GetFormID() && raw[plan.left ? 1 : 0] > 0.0f) {
					total += Core::Expect(after, hit(plan.limb, plan.left, plan.critical, surprise), settings);
				}
			}
			if (a_view.status.empty() && sneak[leftHand ? 1 : 0] > 1.0f) {
				a_view.status = T("Sneak Attack: {:.2g}x Damage", sneak[leftHand ? 1 : 0]);
			}
			a_view.total = static_cast<int>(std::lround(total));
			a_view.kills = total > 0.0f && after.health <= 0.0f && !a_target->IsEssential();
			// The bars also show what one more strike at the chosen limb would do.
			if (a_view.limbs[Core::Index(selected)].damage > 0 && queue.Size() < MostStrikes()) {
				Core::Expect(after, hit(selected, leftHand, criticalArmed, queue.Size() == 0), settings);
			}
			a_view.healthAfter = after.health / Game::MaxHealth(a_target);
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				a_view.limbs[i].after = after.limbs[i];
			}
		}

		std::string Hint(std::int32_t a_key, std::int32_t a_pad, std::string_view a_what)
		{
			return std::format("[{}] {}     ", Input::KeyLabel(Input::UsingGamepad() ? a_pad : a_key), a_what);
		}

		// The window for looting a body would lie over the limbs.
		void HideLoot()
		{
			static bool hidden = false;
			const bool  hide = state != State::kIdle;
			if (!hide && !hidden) {
				return;
			}
			if (auto* ui = RE::UI::GetSingleton()) {
				if (const auto movie = ui->GetMovieView("LootMenu")) {
					movie->SetVisible(!hide);
				}
			}
			hidden = hide;
		}

		void Show()
		{
			HideLoot();
			Picture next;
			const auto& settings = GetSettings();
			if (state == State::kTargeting) {
				const auto target = Current();
				if (!target) {
					return;
				}
				const auto   held = Held();
				const auto   weapon = held.weapon;
				Screen::View view;
				PlaceLimbs(view, target.get());
				for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
					auto&      limb = view.limbs[i];
					const auto which = static_cast<Limb>(i);
					limb.chance = criticalArmed && chances[i] > 0 ? 100 : ChanceNow(which);
					limb.usable = chances[i] > 0;
					limb.queued = queue.Count(target->GetFormID(), which);
					limb.severs = criticalArmed && limb.crippled && settings.severStrikes && settings.slicing && Core::CutsWith(weapon, settings).onCritical &&
					              Slicing::CanCut(target.get(), which) && !Game::IsBoss(target.get());
				}
				view.title = enemies.size() < 2 ? std::string(target->GetDisplayFullName()) : T("{} ({} of {})", std::string(target->GetDisplayFullName()), current + 1, enemies.size());
				view.status = status.empty() && queue.Size() == 0 && MostStrikes() == 0 ? T("Not enough {} for a strike", PoolName(held)) : status;
				view.selected = selected;
				view.health = Game::Health(target.get()) / Game::MaxHealth(target.get());
				view.critical = CriticalMeter();
				view.criticals = std::max(0, CriticalsReady());
				view.most = MostStrikes();
				view.criticalArmed = criticalArmed;
				// The number beside the name is for the chosen limb.
				const auto armor = Game::ArmorOf(target.get());
				const bool magic = weapon == Core::Weapon::kSpell;  // armor does nothing against it
				view.armor = magic ? -1 : static_cast<int>(std::lround(armor.shown[Core::Index(selected)]));
				view.resists = magic ? Game::ResistanceTo(held.magic, target.get()) : std::string{};
				view.armorStops = static_cast<int>(std::lround(Felt(armor, selected, weapon)));
				view.limbArmor = !magic && settings.limbArmor && std::ranges::any_of(armor.rating, [](float a_rating) { return a_rating >= 1.0f; });
				for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
					view.limbs[i].armor = static_cast<int>(std::lround(armor.shown[i]));
				}
				if (settings.showDamage) {
					Foresee(view, target.get());
				}
				for (const auto& plan : queue.Strikes()) {
					view.queue.push_back(Planned(" ", NameOn(plan.target, plan.limb), plan.chance, plan.critical));
				}
				view.hints = std::format("[{}] {}     ", Input::UsingGamepad() ? T("Left Stick") : T("Mouse, {}/{}", Input::KeyLabel(17), Input::KeyLabel(31)), T("Limb")) + Hint(settings.keyAdd, settings.padAdd, T("Add Strike")) +
				             (queue.Size() > 0 ? Hint(settings.keyUndo, settings.padUndo, T("Undo")) : std::string{}) +
				             (CriticalsReady() > 0 || criticalArmed ? Hint(settings.keyCritical, settings.padCritical, T("Critical")) : std::string{}) +
				             (Game::InHand(Player(), !leftHand).weapon != Core::Weapon::kNone ? Hint(settings.keyHand, settings.padHand, T(leftHand ? "Right Hand" : "Left Hand")) : std::string{}) +
				             (queue.Size() > 0 ? Hint(settings.keyExecute, settings.padExecute, T("Attack")) : std::string{}) +
				             (enemies.size() < 2 ? std::string{} :
				                                   Input::UsingGamepad() ? std::format("[{}] {}     ", T("Right Stick"), T("Enemy")) :
				                                                           std::format("[{}/{}] {}     ", Input::KeyLabel(settings.keyPrevEnemy), Input::KeyLabel(settings.keyNextEnemy), T("Enemy"))) +
				             Hint(settings.keyCancel, settings.padCancel, T("Leave"));
				next = { Picture::Kind::kView, {}, std::move(view) };
			} else if (state == State::kFinisher && !finisher.waiting) {
				const auto target = finisher.target.get();
				if (!target) {
					return;
				}
				Screen::View view;
				PlaceLimbs(view, target.get());
				const auto usable = finisher.usable;
				for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
					view.limbs[i].shown &= usable[i];
					view.limbs[i].usable = usable[i];
				}
				view.showChances = false;
				view.showMeters = false;
				view.selected = selected;
				view.title = T("Finisher");
				view.status = T("Choose What Comes Off");
				view.health = 1.0f - finisher.time / settings.finisherTime;
				view.hints = Hint(settings.keyAdd, settings.padAdd, T("Cut")) + Hint(settings.keyCancel, settings.padCancel, T("Skip"));
				next = { Picture::Kind::kView, {}, std::move(view) };
			} else if (state == State::kPlaying) {
				const auto   target = strike.target.get();
				Screen::View view;
				view.playing = true;
				view.showMeters = false;
				view.title = target ? target->GetDisplayFullName() : "";
				view.health = target ? std::max(0.0f, Game::Health(target.get()) / Game::MaxHealth(target.get())) : 0.0f;
				view.status = status;
				bool now = true;
				for (const auto& play : plays) {
					const bool waiting = play.result.empty();
					view.queue.push_back(!waiting ? play.text + ": " + play.result : std::exchange(now, false) ? "> " + play.text : play.text);
				}
				view.critical = CriticalMeter();
				view.criticals = std::max(0, CriticalsReady());
				view.most = MostStrikes();
				view.hints = (CriticalsReady() > 0 ? Hint(settings.keyCritical, settings.padCritical, T("Critical")) : std::string{}) + Hint(settings.keyCancel, settings.padCancel, T("Stop"));
				next = { Picture::Kind::kView, {}, std::move(view) };
			} else if (messageTime > 0.0f) {
				next = { Picture::Kind::kMessage, message, {} };
			}
			std::scoped_lock guard(pictureLock);
			picture = std::move(next);
		}

		Limb NearestLimb(RE::Actor* a_target, const RE::NiPoint3& a_point, const Core::PerLimb<bool>& a_usable)
		{
			Limb  best = Limb::kHead;
			float bestDistance = 1e9f;
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				const auto limb = static_cast<Limb>(i);
				if (a_usable[i]) {
					const float distance = Game::LimbPosition(a_target, limb).GetDistance(a_point);
					if (distance < bestDistance) {
						bestDistance = distance;
						best = limb;
					}
				}
			}
			return best;
		}

		// A normal melee blow that is about to kill.
		// A normal hit hurts the limb it lands on, so aiming at one leg pays off before VATS is even opened.
		void WearLimb(RE::Actor* a_target, const RE::HitData& a_hit)
		{
			using Flag = RE::HitData::Flag;
			const auto& settings = GetSettings();
			const auto  weapon = Game::Kind(a_hit.weapon);
			if (!settings.normalHits || weapon == Core::Weapon::kNone || a_hit.flags.any(Flag::kBash, Flag::kTimedBash, Flag::kExplosion) || !IsTarget(a_target)) {
				return;
			}
			float      away = 0.0f;
			const auto limb = Game::StruckLimb(a_target, a_hit.hitPosition, away);
			if (!limb) {
				SKSE::log::info("normal hit: no limb near the place it landed");
				return;
			}
			Core::Hit hit;
			hit.limb = *limb;
			hit.weapon = weapon;
			hit.damage = std::max(0.0f, a_hit.totalDamage) * Game::PlayerDamageMult();
			hit.health = Game::Health(a_target);
			hit.maxHealth = Game::MaxHealth(a_target);
			hit.limbLeft = LimbStore::Left(a_target)[Core::Index(*limb)];
			hit.essential = a_target->IsEssential();
			auto normal = settings;
			normal.damageDone = 1.0f;  // only for strikes in VATS
			const auto out = Core::Resolve(hit, normal);
			SKSE::log::info("normal hit {}: {:.1f} damage, {:.0f} units away, limb {:.2f} -> {:.2f}", Game::LimbName(a_target, *limb), hit.damage, away, hit.limbLeft, out.limbLeft);
			// The hit itself keeps the damage the game gave it.
			if (hit.damage < hit.health && out.limbLeft < hit.limbLeft) {
				hurt.push_back({ a_target->GetHandle(), *limb, out.limbLeft });
				if (out.cripples) {
					Say(T("{} Crippled", T(Game::LimbName(a_target, *limb))));
				}
			}
		}

		void ConsiderFinisher(RE::Actor* a_target, RE::HitData& a_hit)
		{
			const auto& settings = GetSettings();
			auto*       player = Player();
			const auto  weapon = Game::Kind(a_hit.weapon);
			const bool  inHand = a_hit.weapon && (a_hit.weapon == Game::HeldWeaponForm(player) || a_hit.weapon == Game::HeldWeaponForm(player, true));
			if (!settings.finisher || !settings.slicing || !Core::Info(weapon).cutsOnKill || !IsTarget(a_target) || a_hit.totalDamage * Game::PlayerDamageMult() < Game::Health(a_target)) {
				return;
			}
			// Only blades get here, so the weapon in hand is enough to know it was a blow; the game does
			// not always mark it as one.
			if (a_hit.flags.any(RE::HitData::Flag::kBash) || !inHand || player->IsInKillMove() || a_target->IsInKillMove() ||
				!Core::Near(RE::BSTimer::QGlobalTimeMultiplierTarget(), 1.0f)) {
				SKSE::log::info("no finisher moment: flags {:08X}, weapon in hand {}, kill move {}/{}, game speed {:.2f}", static_cast<std::uint32_t>(a_hit.flags.underlying()),
					inHand, player->IsInKillMove(), a_target->IsInKillMove(), RE::BSTimer::QGlobalTimeMultiplierTarget());
				return;
			}
			auto        usable = Cuttable(a_target);
			const auto& left = LimbStore::Left(a_target);
			for (std::size_t i = 0; i < usable.size(); ++i) {
				usable[i] = usable[i] && Core::MayGo(static_cast<Limb>(i), left[i], settings);
			}
			if (!std::ranges::any_of(usable, std::identity{})) {
				SKSE::log::info("no finisher moment: nothing can be cut off");
				return;
			}
			const auto when = static_cast<Core::FinisherWhen>(settings.finisherWhen);
			if (when == Core::FinisherWhen::kLastEnemy && Game::AnyOtherEnemy(player, a_target)) {
				SKSE::log::info("no finisher moment: another enemy is still fighting");
				return;
			}
			if (when == Core::FinisherWhen::kChance && std::uniform_real_distribution<float>{ 0.0f, 100.0f }(dice) >= settings.finisherChance) {
				return;
			}
			SKSE::log::info("finisher moment on {:08X}, flags {:08X}", a_target->GetFormID(), static_cast<std::uint32_t>(a_hit.flags.underlying()));
			Slicing::HoldFramework(settings.finisherTime + 2.0f);
			finisher = { a_target->GetHandle(), NearestLimb(a_target, a_hit.hitPosition, usable), 0.0f, true, usable };
			state = State::kFinisher;
		}
	}

	bool CouldEnter()
	{
		const auto* player = Player();
		return state == State::kIdle && player && player->Is3DLoaded() && !player->IsDead() && player->AsActorState()->IsWeaponDrawn() && !player->IsOnMount() &&
		       !player->IsInKillMove() && (Game::InHand(Player(), false).weapon != Core::Weapon::kNone || Game::InHand(Player(), true).weapon != Core::Weapon::kNone);
	}

	void Reset()
	{
		std::scoped_lock guard(lock);
		if (state != State::kIdle) {
			Stop("loading a game");
		}
		viewChanged = false;
		viewFrames = 0;
		ClearPicture();
		AutoTest::Cancel();
		SelfTest::Cancel();
		Slicing::RestoreGlobals();
		Slicing::Reset();
		hurt.clear();
		messageTime = 0.0f;
	}

	void Interrupt(const char* a_reason)
	{
		std::scoped_lock guard(lock);
		if (state != State::kIdle) {
			Stop(a_reason);
			ClearPicture();  // no new picture is made while the game is paused
		}
	}

	void Draw(RE::GFxMovieView* a_movie)
	{
		// The HUD is updated on whichever thread is free. The game must only be touched from the main one.
		if (!frameWaiting.exchange(true)) {
			SKSE::GetTaskInterface()->AddTask([]() {
				frameWaiting = false;
				Frame();
			});
		}
		if (!a_movie) {
			return;
		}
		Picture now;
		{
			std::scoped_lock guard(pictureLock);
			now = picture;
		}
		if (now.kind == Picture::Kind::kView) {
			Screen::Draw(a_movie, now.view);
		} else if (now.kind == Picture::Kind::kMessage) {
			Screen::DrawMessage(a_movie, now.text);
		} else {
			Screen::Hide();
		}
	}

	void Frame()
	{
		using Clock = std::chrono::steady_clock;
		static auto last = Clock::now();
		const auto  now = Clock::now();
		const float delta = std::clamp(std::chrono::duration<float>(now - std::exchange(last, now)).count(), 0.0f, 0.1f);

		std::scoped_lock guard(lock);
		auto*            ui = RE::UI::GetSingleton();
		auto*            player = Player();
		const auto       input = Input::Take(delta);
		if (!ui || !player || !player->Is3DLoaded() || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) || ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || ui->GameIsPaused()) {
			if (state != State::kIdle) {
				Stop("a menu opened");
			}
			Others::LetGo(false);
			Others::TakeCamera(false);
			ClearPicture();
			return;
		}
		if (player->IsDead() && state != State::kIdle) {
			Stop("you died");
		}

		Others::LetGo(state != State::kIdle);
		Others::TakeCamera(state == State::kPlaying && GetSettings().camera == 2);
		if (state == State::kIdle) {
			ReturnView();
		}
		TimeControl::Update();
		for (const auto& item : std::exchange(hurt, {})) {
			if (const auto target = item.target.get()) {
				LimbStore::SetLeft(target.get(), item.limb, item.left);
			}
		}
		Slicing::Update(delta);
		UpdateCutting(delta);
		UpdateBlow(delta);
		LimbStore::Update(delta);
		if (const auto report = Slicing::TakeReport()) {
			SelfTest::OnReport(*report);
		}
		if (const auto text = SelfTest::Update(delta); !text.empty()) {
			Say(text);
		}
		if (const auto text = AutoTest::Update(delta); !text.empty()) {
			Say(text);
			messageTime = 4.0f;
		}
		messageTime = std::max(0.0f, messageTime - delta);

		if (std::ranges::contains(input.actions, Input::Action::kSelfTest)) {
			if (state != State::kIdle) {
				Stop("the test was stopped");
			}
			AutoTest::Toggle();
		}
		switch (state) {
		case State::kIdle:
			for (const auto action : input.actions) {
				if (action == Input::Action::kEnter) {
					Enter();
				}
			}
			break;
		case State::kTargeting:
			UpdateTargeting(input, delta);
			break;
		case State::kPlaying:
			UpdatePlaying(input, delta);
			break;
		case State::kFinisher:
			UpdateFinisher(input, delta);
			break;
		}

		const auto& settings = GetSettings();
		Slicing::HoldKillmoves(state != State::kIdle || (settings.finisher && settings.slicing && Slicing::Available() && player->AsActorState()->IsWeaponDrawn() &&
															(Core::Info(Game::Kind(Game::HeldWeaponForm(player))).cutsOnKill || Core::Info(Game::Kind(Game::HeldWeaponForm(player, true))).cutsOnKill)));
		UpdatePace();
		Show();
	}

	bool OnHit(RE::Actor* a_target, RE::HitData& a_hit)
	{
		std::scoped_lock guard(lock);
		const auto       aggressor = a_hit.aggressor.get();
		// As in Fallout 4, VATS shields the player: blows hurt far less and do not knock us off balance.
		if ((state == State::kPlaying || state == State::kTargeting) && a_target == Player()) {
			const float share = GetSettings().damageTaken;
			SKSE::log::info("you were hit during VATS: damage {:.1f} -> {:.1f}, stagger {:.2f} removed", a_hit.totalDamage, a_hit.totalDamage * share, a_hit.stagger);
			a_hit.totalDamage *= share;
			a_hit.stagger = 0.0f;
			return false;
		}
		if (!a_target || !aggressor || aggressor.get() != Player()) {
			return false;
		}
		// One of our arrows, but not the one we are waiting for: it was already counted as a miss or refunded.
		const auto source = a_hit.sourceRef.get();
		const auto ours = source ? std::ranges::find(fired, source->GetFormID(), &Fired::arrow) : fired.end();
		if (ours != fired.end() && ours->target.get().get() == a_target && (state != State::kPlaying || strike.resolved || strike.arrow != ours->arrow)) {
			SKSE::log::info("a late arrow {:08X} touched its target and is ignored", ours->arrow);
			return true;
		}
		// The same, in case the game does not tell us which arrow it was.
		if (!source && state == State::kPlaying && Core::Info(strike.weapon).ranged && strike.phase == Phase::kAfter && !strike.hits && strike.target.get().get() == a_target) {
			return true;
		}
		if (state == State::kIdle) {
			WearLimb(a_target, a_hit);
			ConsiderFinisher(a_target, a_hit);
			return false;
		}
		if (state == State::kPlaying && strike.target.get().get() != a_target && !a_target->IsHostileToActor(Player())) {
			SKSE::log::info("{} stood in the way and is spared", a_target->GetName());
			return true;
		}
		if (state == State::kPlaying && strike.given && strike.phase == Phase::kAfter && strike.target.get().get() == a_target) {
			SKSE::log::info("the game counts the blow after all; it was already given");
			return true;
		}
		if (state != State::kPlaying || strike.target.get().get() != a_target || strike.resolved || (strike.phase != Phase::kSwing && strike.phase != Phase::kFlight)) {
			return false;
		}
		strike.resolved = true;
		if (!strike.hits) {
			status = T("Miss");
			return true;
		}
		const auto  limb = strike.plan.limb;
		const float mult = Game::PlayerDamageMult();
		const auto  armor = Game::ArmorOf(a_target);
		if (strike.weapon == Core::Weapon::kBow && strike.power < 1.0f && strike.held.form && a_hit.physicalDamage > 0.0f) {
			// Only if the hit still has the damage of the weak shot.
			if (a_hit.physicalDamage < strike.weak * 1.05f) {
				const float share = 1.0f / strike.power;
				SKSE::log::info("weak shot of {:.1f} made {:.2f} times as strong", a_hit.physicalDamage, share);
				a_hit.physicalDamage *= share;
				a_hit.resistedPhysicalDamage *= share;
				a_hit.totalDamage *= share;
			}
		}
		if (a_hit.flags.any(RE::HitData::Flag::kSneakAttack)) {
			++sneaks;
			SKSE::log::info("the game counts this as a sneak attack, x{:.1f}", a_hit.sneakAttackBonus);
		}
		if (a_hit.physicalDamage > 0.0f && !a_hit.flags.any(RE::HitData::Flag::kSneakAttack)) {
			Game::LearnDamage(strike.held, a_hit.physicalDamage);
		}
		if (strike.bonus > 1.0f && !Core::Info(strike.weapon).ranged && !a_hit.flags.any(RE::HitData::Flag::kSneakAttack)) {
			// Walking up to it ends the sneaking, but it was struck from hiding, as the screen promised.
			++sneaks;
			SKSE::log::info("a sneak attack, x{:.1f}", strike.bonus);
			a_hit.physicalDamage *= strike.bonus;
			a_hit.resistedPhysicalDamage *= strike.bonus;
			a_hit.totalDamage *= strike.bonus;
		}
		blocked |= a_hit.flags.any(RE::HitData::Flag::kBlocked);
		if (!Core::Info(strike.weapon).ranged) {
			FollowBlade(a_target);
			if (strike.weapon == Core::Weapon::kClaws) {
				strike.countedAt = strike.game;
			} else {
				bladeAway = std::max(bladeAway, strike.nearest < 1e9f ? strike.nearest : -1.0f);
			}
			SKSE::log::info("the game counts a hit; the blade is {:.0f} from the nearest bone{}", strike.nearest, a_hit.flags.any(RE::HitData::Flag::kBlocked) ? ", blocked" : "");
		}
		const float before = a_hit.totalDamage;
		float       correction = Core::ArmorCorrection(armor.stops[Core::Index(limb)], Game::ArmorStops(a_target));
		if (Core::IsBlunt(strike.weapon) && a_hit.physicalDamage > 0.0f) {
			float share = before / a_hit.physicalDamage;
			if (share > 1.0f && a_hit.flags.any(RE::HitData::Flag::kSneakAttack) && a_hit.sneakAttackBonus > 1.0f) {
				share /= a_hit.sneakAttackBonus;
			}
			correction = Core::BluntCorrection(armor.stops[Core::Index(limb)], Game::ArmorStops(a_target), share, GetSettings().bluntPierce);
			SKSE::log::info("a blunt weapon: the game let {:.0f}% through, {:.0f}% of armor is ignored at least", share * 100.0f, GetSettings().bluntPierce);
		}
		a_hit.totalDamage = Land(a_target, std::max(0.0f, before) * mult * correction, Game::Health(a_target), false) / mult;
		a_hit.hitPosition = Game::LimbPosition(a_target, limb);
		SKSE::log::info("armor of {}: rating {:.0f}, should stop {:.0f}%; the game says physical {:.1f}, stopped {:.1f}, total {:.1f}", a_target->GetName(), Game::ArmorRating(a_target),
			Game::ArmorStops(a_target), a_hit.physicalDamage, a_hit.resistedPhysicalDamage, before);
		SKSE::log::info("armor on {}: rating {:.0f}, stops {:.0f}%, damage x{:.2f}", Game::LimbName(a_target, limb), armor.rating[Core::Index(limb)], armor.stops[Core::Index(limb)], correction);
		return false;
	}

	Status Now()
	{
		std::scoped_lock guard(lock);
		Status           out;
		out.doing = state == State::kTargeting ? Doing::kChoosing : state == State::kPlaying ? Doing::kStriking : state == State::kFinisher ? Doing::kFinisher : Doing::kNothing;
		out.usable = Usable();
		out.left = leftHand;
		out.queued = queue.Size();
		return out;
	}

	std::optional<CutTime> LastCut()
	{
		std::scoped_lock guard(lock);
		return lastCut;
	}

	Round LastRound()
	{
		std::scoped_lock guard(lock);
		return lastRound;
	}

	std::string Resists()
	{
		std::scoped_lock guard(pictureLock);
		return picture.view.resists;
	}

	void Select(Core::Limb a_limb)
	{
		std::scoped_lock guard(lock);
		selected = a_limb;
	}

	void RigKill(bool a_always)
	{
		std::scoped_lock guard(lock);
		rigKill = a_always;
	}

	void Rig(std::optional<bool> a_hits)
	{
		std::scoped_lock guard(lock);
		rigged = a_hits;
	}

	std::optional<Cinema::Scene> Filming()
	{
		std::scoped_lock guard(lock);
		const auto       target = strike.target.get();
		auto*            player = Player();
		if (state != State::kPlaying || GetSettings().camera != 2 || !player || !target) {
			return std::nullopt;
		}
		return Cinema::Scene{ RE::NiPointer<RE::Actor>(player), target, strike.plan.limb, strike.arrow, strikeNumber, strike.phase == Phase::kFlight && !strike.spray,
			strike.phase == Phase::kAfter && strike.struck, Core::Info(strike.weapon).ranged };
	}

	void OnTouch(RE::TESObjectREFR* a_target, RE::TESObjectREFR* a_cause, RE::FormID a_source)
	{
		std::scoped_lock guard(lock);
		if (state != State::kPlaying || strike.weapon != Core::Weapon::kSpell || strike.touched || strike.resolved || !a_target || a_cause != Player() ||
			(strike.phase != Phase::kRelease && strike.phase != Phase::kFlight && !(strike.held.staff && strike.phase == Phase::kDraw)) || strike.target.get().get() != a_target) {
			return;
		}
		const auto& held = strike.held;
		if ((held.magic && held.magic->GetFormID() == a_source) || (held.staff && held.form && held.form->GetFormID() == a_source)) {
			strike.touched = true;
			SKSE::log::info("the spell reached {}", a_target->GetName());
		}
	}

	void OnArrow(RE::Projectile* a_arrow)
	{
		std::scoped_lock guard(lock);
		if (state != State::kPlaying || !Core::Info(strike.weapon).ranged || (strike.phase != Phase::kRelease && strike.phase != Phase::kFlight && !(strike.held.staff && strike.phase == Phase::kDraw))) {
			return;
		}
		auto&      data = a_arrow->GetProjectileRuntimeData();
		const auto target = strike.target.get();
		const auto shooter = data.shooter.get();
		if (!target || !shooter || shooter.get() != Player()) {
			return;
		}
		const bool beam = a_arrow->Is(RE::FormType::ProjectileBeam);
		if ((strike.weapon == Core::Weapon::kSpell) != !a_arrow->Is(RE::FormType::ProjectileArrow)) {
			return;
		}
		if (strike.spray) {
			strike.seen |= data.livingTime < 0.3f;  // not what is left of the strike before
			if (beam && strike.hits) {
				data.desiredTarget = target->CreateRefHandle();
			}
			return;
		}
		const auto id = a_arrow->GetFormID();
		const bool first = strike.arrow == 0;
		if (first) {
			// Skip older arrows, and wait until the game has given this one its speed.
			if (data.livingTime > 0.3f || (!beam && data.linearVelocity.Length() < 100.0f)) {
				return;
			}
			strike.arrow = id;
			strike.beam = beam;
			strike.cone = a_arrow->Is(RE::FormType::ProjectileCone);
			strike.arrowSpeed = data.linearVelocity.Length();
			fired.push_back({ id, strike.target });
			SetPhase(Phase::kFlight);
			SKSE::log::info("arrow {:08X} on its way, speed {:.0f}, power {:.2f}, weapon damage {:.1f}", id, strike.arrowSpeed, data.power, data.weaponDamage);
			strike.power = 1.0f;
			if (strike.weapon == Core::Weapon::kBow && data.power > 0.0f && data.power < 1.0f) {
				// The game does not count the time we hold the string, so it took this for the weakest shot.
				// Its damage was already worked out from that, so give back the rest.
				strike.power = std::exchange(data.power, 1.0f);
				strike.weak = data.weaponDamage;
				data.weaponDamage /= strike.power;
				// The same for its speed, or anything that flies outruns it.
				strike.arrowSpeed = std::max(strike.arrowSpeed, std::min(strike.arrowSpeed / strike.power, 3600.0f));
				SKSE::log::info("arrow at full strength: speed {:.0f}", strike.arrowSpeed);
			}
		} else if (beam || strike.cone || id != strike.arrow || strike.arrowPassed || strike.resolved) {
			return;
		}

		if (beam && strike.hits) {
			// Turning lightning after it left the hand does not help; the game can lead it to its target.
			data.desiredTarget = target->CreateRefHandle();
			return;
		}

		// A little towards the body, so a swinging arm does not move out from under the arrow.
		const auto from = a_arrow->GetPosition();
		const auto limb = Game::LimbPosition(target.get(), strike.plan.limb);
		auto       aim = limb + (Game::LimbPosition(target.get(), Limb::kTorso) - limb) * (strike.plan.limb == Limb::kHead ? 0.0f : 0.15f);
		// It went past the limb without touching: some limbs have nothing solid there, or the enemy moved.
		// A strike that hits is turned to the body, then to the middle of the enemy.
		if (strike.hits && strike.again && strike.bends == 0) {
			aim = Game::LimbPosition(target.get(), Limb::kTorso);  // nothing solid at that limb the first time
		}
		if (strike.hits && strike.bends > 0) {
			const auto feet = target->GetPosition();
			const auto torso = Game::LimbPosition(target.get(), Limb::kTorso);
			aim = strike.bends % 2 == 1 ? torso : RE::NiPoint3{ feet.x, feet.y, (feet.z + torso.z) * 0.5f };
		}
		if (!strike.hits) {
			if (!first) {
				strike.arrowPassed = data.linearVelocity.Dot(aim - from) < 0.0f;
				return;
			}
			auto       side = aim - from;
			side = { side.y, -side.x, 0.0f };
			side.Unitize();
			aim += side * (dice() % 2 == 0 ? 95.0f : -95.0f);
			aim.z += 25.0f;
		}
		auto        way = aim - from;
		const float distance = way.Length();
		if (distance < 1.0f || (!first && data.linearVelocity.Dot(way) < 0.0f)) {
			if (strike.hits && strike.bends < 6) {
				++strike.bends;
				SKSE::log::info("the arrow passed without touching, {:.0f} units from its aim; turned back, try {}", distance, strike.bends);
			} else {
				strike.arrowPassed = true;
			}
			return;
		}
		way /= distance;
		if (strike.arrowSpeed > 0.0f) {
			data.linearVelocity = way * strike.arrowSpeed;
		}
		a_arrow->data.angle.x = -std::asin(std::clamp(way.z, -1.0f, 1.0f));
		a_arrow->data.angle.z = std::atan2(way.x, way.y);
	}
}
