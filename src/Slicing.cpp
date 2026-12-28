// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Slicing.h"

#include "DismemberingAPI.h"
#include "Game.h"
#include "LimbStore.h"

namespace VATS::Slicing
{
	namespace
	{
		constexpr int   kTicksAfterDeath = 2;
		constexpr int   kTicksToDie = 3;  // the damage of the blow comes first
		constexpr float kCheckAfter = 0.5f;
		constexpr float kGiveUp = 3.0f;

		// Sets a game global and remembers what it was.
		class Override
		{
		public:
			Override(const char* a_plugin, RE::FormID a_id, float a_value) :
				plugin_(a_plugin), id_(a_id), value_(a_value) {}

			void Hold()
			{
				if (!global_) {
					auto* data = RE::TESDataHandler::GetSingleton();
					global_ = data ? data->LookupForm<RE::TESGlobal>(id_, plugin_) : nullptr;
					if (!global_) {
						if (!std::exchange(reported_, true)) {
							SKSE::log::warn("global {:X} of {} not found", id_, plugin_);
						}
						return;
					}
				}
				if (!held_ || global_->value != value_) {
					before_ = global_->value;
					global_->value = value_;
					held_ = true;
				}
			}

			void Restore()
			{
				if (std::exchange(held_, false) && global_->value == value_) {
					global_->value = before_;
				}
			}

			void Forget() { held_ = false; }

		private:
			const char*     plugin_;
			RE::FormID      id_;
			float           value_;
			RE::TESGlobal*  global_{ nullptr };
			float           before_{ 0.0f };
			bool            held_{ false };
			bool            reported_{ false };
		};

		Override framework{ "Dismembering Framework.esm", 0x82E, 0.0f };  // DF_Cond_Global_Player_CanDismember_GV
		Override killmoves{ "Skyrim.esm", 0x100F19, 0.0f };             // KillMove
		float    frameworkHold = 0.0f;
		float    saveGuard = 0.0f;  // seconds after a save during which we change no globals

		struct Job
		{
			RE::ActorHandle target;
			Core::Limb      limb{};
			bool            kill{ false };
			bool            cutHigh{ false };
			bool            cut{ false };
			int             ticksDead{ 0 };
			int             ticksAlive{ 0 };
			float           age{ 0.0f };
		};
		std::vector<Job>      jobs;
		std::optional<Report> report;

		void Cut(RE::Actor* a_target, Job& a_job)
		{
			auto*       api = DismemberingFramework::Get();
			auto*       player = RE::PlayerCharacter::GetSingleton();
			const auto& info = Core::Info(a_job.limb);
			if (!api) {
				return;
			}
			DismemberingFramework::DismembermentParams params;
			params.forceExecution = true;
			params.ignoreArmorClass = true;
			params.noPlayerEffect = true;  // the framework's own slow motion
			for (const auto* node : info.cutNodes) {
				if (!node || IsCut(a_target, a_job.limb)) {
					break;
				}
				params.specificNode = node;
				api->Dismember(a_target, node, player, Game::HeldWeaponForm(player), &params);
				SKSE::log::info("asked for a cut at \"{}\": {}", node, IsCut(a_target, a_job.limb) ? "accepted" : "no cut there");
			}
			if (a_job.limb == Core::Limb::kHead || !IsCut(a_target, a_job.limb)) {
				return;
			}
			if (a_job.cutHigh) {
				LimbStore::HideWholeLimb(a_target, a_job.limb);
			}
		}

		void Check(RE::Actor* a_target, const Job& a_job)
		{
			auto* api = DismemberingFramework::Get();
			if (!api) {
				return;
			}
			Core::PerLimb<bool> cut{};
			std::string         missing;
			for (std::size_t i = 0; i < cut.size(); ++i) {
				const auto* node = Core::kLimbs[i].cutNodes[0];
				cut[i] = node && api->IsDismemberedNode(a_target, node);
				if (cut[i]) {
					missing += std::format("{}{}", missing.empty() ? "" : ", ", Core::kLimbs[i].name);
				}
			}
			const auto result = Core::Classify(a_job.limb, cut, api->IsDismembered(a_target));
			SKSE::log::info("cut check on {:08X}: chosen={} missing=[{}] {}", a_target->GetFormID(), Core::Info(a_job.limb).name, missing,
				result == Core::CutResult::kRight ? "RIGHT" : result == Core::CutResult::kWrong ? "WRONG" : "NOTHING");
			report = Report{ a_target->GetFormID(), a_job.limb, result };
		}
	}

	bool Available() { return DismemberingFramework::Get() != nullptr; }

	bool IsCut(RE::Actor* a_actor, Core::Limb a_limb)
	{
		auto*       api = DismemberingFramework::Get();
		const auto* node = Core::Info(a_limb).cutNodes[0];
		if (!api || !node) {
			return false;
		}
		if (api->IsDismemberedNode(a_actor, node)) {
			return true;
		}
		if (a_limb == Core::Limb::kHead) {
			// A head taken by the game itself, which the framework does not know of: the neck wears its wound.
			const auto& biped = a_actor->GetBiped2();
			using Slot = RE::BIPED_OBJECTS::BIPED_OBJECT;
			if (const auto* race = a_actor->GetRace(); biped && race) {
				for (const RE::TESForm* wound : race->decapitateArmors) {
					if (wound && (biped->objects[Slot::kDecapitateHead].item == wound || biped->objects[Slot::kDecapitate].item == wound)) {
						return true;
					}
				}
			}
		}
		if (a_limb != Core::Limb::kHead || !api->IsDismembered(a_actor)) {
			return false;
		}
		// The head can go without its bone being hidden. Something is gone: is it anything else?
		for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
			const auto* other = Core::kLimbs[i].cutNodes[0];
			if (i != Core::Index(Core::Limb::kHead) && other && api->IsDismemberedNode(a_actor, other)) {
				return false;
			}
		}
		return true;
	}

	bool CanCut(RE::Actor* a_actor, Core::Limb a_limb)
	{
		return Available() && Core::CanBeCut(a_limb) && Game::IsCuttable(a_actor) && !IsCut(a_actor, a_limb);
	}

	void Request(RE::Actor* a_actor, Core::Limb a_limb, bool a_kill, bool a_cutHigh)
	{
		jobs.push_back({ a_actor->GetHandle(), a_limb, a_kill, a_cutHigh });
	}

	void HoldFramework(float a_seconds)
	{
		frameworkHold = std::max(frameworkHold, a_seconds);
		if (saveGuard <= 0.0f) {
			framework.Hold();
		}
	}

	void Update(float a_realDelta)
	{
		saveGuard = std::max(0.0f, saveGuard - a_realDelta);
		if (frameworkHold > 0.0f) {
			frameworkHold -= a_realDelta;
			if (frameworkHold <= 0.0f && jobs.empty()) {
				framework.Restore();
			} else {
				if (saveGuard <= 0.0f) {
					framework.Hold();
				}
				frameworkHold = std::max(frameworkHold, 0.01f);
			}
		}
		for (auto& job : jobs) {
			job.age += a_realDelta;
			const auto target = job.target.get();
			if (!target || !target->Is3DLoaded()) {
				job.age = kGiveUp + 1.0f;
				continue;
			}
			if (job.cut) {
				if (job.age >= kCheckAfter) {
					Check(target.get(), job);
					job.age = kGiveUp + 1.0f;
				}
				continue;
			}
			if (target->IsDead()) {
				if (++job.ticksDead >= kTicksAfterDeath) {
					Cut(target.get(), job);
					job.cut = true;
					job.age = 0.0f;
				}
			} else if (job.kill && ++job.ticksAlive >= kTicksToDie) {
				SKSE::log::info("finishing off {:08X}, which survived the blow", target->GetFormID());
				target->KillImpl(RE::PlayerCharacter::GetSingleton(), Game::Health(target.get()) + 1.0f, true, true);
				job.kill = false;
			}
		}
		std::erase_if(jobs, [](const Job& a_job) { return a_job.age > kGiveUp; });
	}

	void Reset()
	{
		jobs.clear();
		report.reset();
		frameworkHold = 0.0f;
		framework.Forget();
		killmoves.Forget();
	}

	void HoldKillmoves(bool a_hold)
	{
		if (a_hold && saveGuard <= 0.0f) {
			killmoves.Hold();
		} else {
			killmoves.Restore();
		}
	}

	void RestoreGlobals()
	{
		framework.Restore();
		killmoves.Restore();
		saveGuard = 1.0f;
	}

	std::optional<Report> TakeReport() { return std::exchange(report, std::nullopt); }
}
