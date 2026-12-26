#include "CutTest.h"

#include "DismemberingAPI.h"
#include "Notify.h"
#include "TimeControl.h"

namespace VATS::CutTest
{
	namespace
	{
		constexpr float kMaxDistance = 2800.0f;  // about 40 m
		constexpr float kMinDot = 0.95f;         // about 18 degrees from the crosshair
		constexpr int   kFramesBeforeCut = 2;
		constexpr int   kFramesBeforeCheck = 30;
		constexpr int   kFramesToDie = 180;

		enum class Step
		{
			kIdle,
			kWaitForDeath,
			kWaitForCheck
		};

		struct Job
		{
			Step            step{ Step::kIdle };
			RE::ActorHandle target;
			Core::Limb      limb{ Core::Limb::kRightArm };
			int             frames{ 0 };
			int             framesDead{ 0 };
		};

		Job         job;
		Core::Limb  selected{ Core::Limb::kRightArm };
		Core::Tally tally;

		const char* ModeName()
		{
			switch (TimeControl::Mode()) {
			case Core::TimeMode::kSlow:
				return "slow";
			case Core::TimeMode::kStop:
				return "stopped";
			default:
				return "normal";
			}
		}

		// Why this actor may not be cut, or null when it may. The framework skips its own
		// checks on a forced cut, so these have to be made here.
		const char* Refusal(RE::Actor* a_actor)
		{
			if (a_actor->IsDead()) {
				return "already dead";
			}
			if (a_actor->IsChild()) {
				return "a child";
			}
			if (a_actor->IsEssential()) {
				return "essential to the game";
			}
			if (a_actor->IsPlayerTeammate()) {
				return "your follower";
			}
			for (const auto& limb : Core::kLimbs) {
				if (!a_actor->GetNodeByName(limb.nodes[0])) {
					return "not a humanoid";
				}
			}
			return nullptr;
		}

		RE::Actor* FindTarget(RE::PlayerCharacter* a_player)
		{
			const auto* camera = RE::PlayerCamera::GetSingleton();
			auto*       lists = RE::ProcessLists::GetSingleton();
			if (!camera || !camera->cameraRoot || !lists) {
				return nullptr;
			}
			const auto origin = camera->cameraRoot->world.translate;
			const auto forward = camera->cameraRoot->world.rotate.GetVectorY();

			RE::Actor* best = nullptr;
			float      bestDot = kMinDot;
			for (const auto& handle : lists->highActorHandles) {
				const auto actor = handle.get();
				if (!actor || actor.get() == a_player || !actor->Is3DLoaded() || actor->IsDead()) {
					continue;
				}
				const auto* chest = actor->GetNodeByName("NPC Spine2 [Spn2]");
				auto        toward = (chest ? chest->world.translate : actor->GetPosition()) - origin;
				const auto  distance = toward.Length();
				if (distance < 1.0f || distance > kMaxDistance) {
					continue;
				}
				const auto dot = toward.Dot(forward) / distance;
				bool       unused = false;
				if (dot > bestDot && a_player->HasLineOfSight(actor.get(), unused)) {
					bestDot = dot;
					best = actor.get();
				}
			}
			return best;
		}

		void Finish(bool a_right, const std::string& a_detail)
		{
			tally.Add(a_right);
			Notify(std::format("VATS {}: {} ({} of {} right)", a_right ? "PASS" : "FAIL", a_detail, tally.right, tally.total));
			job = {};
		}

		void Cut(RE::Actor* a_target)
		{
			auto* api = DismemberingFramework::Get();
			if (!api) {
				Finish(false, "Dismembering Framework stopped responding");
				return;
			}
			auto*       player = RE::PlayerCharacter::GetSingleton();
			auto*       held = player->GetEquippedObject(false);
			auto*       weapon = held ? held->As<RE::TESObjectWEAP>() : nullptr;
			const auto& info = Core::Info(job.limb);

			if (api->IsDismembered(a_target)) {
				SKSE::log::warn("a limb was already cut before our request");
			}
			for (const auto* node : info.nodes) {
				if (!node || api->IsDismembered(a_target)) {
					break;
				}
				api->Dismember(a_target, node, player, weapon, nullptr);
				SKSE::log::info("asked for a cut at \"{}\": {}", node, api->IsDismembered(a_target) ? "accepted" : "no cut there");
			}
			job.step = Step::kWaitForCheck;
			job.frames = 0;
		}

		void Check(RE::Actor* a_target)
		{
			auto* api = DismemberingFramework::Get();
			if (!api) {
				Finish(false, "Dismembering Framework stopped responding");
				return;
			}
			std::array<bool, Core::kLimbCount> cut{};
			std::string                        missing;
			for (std::size_t i = 0; i < cut.size(); ++i) {
				cut[i] = api->IsDismemberedNode(a_target, Core::kLimbs[i].nodes[0]);
				if (cut[i]) {
					missing += std::format("{}{}", missing.empty() ? "" : ", ", Core::kLimbs[i].name);
				}
			}
			const bool anything = api->IsDismembered(a_target);
			SKSE::log::info("check: chosen={} missing=[{}] framework says cut={} time={}",
				Core::Info(job.limb).name, missing, anything, ModeName());

			const std::string chosen{ Core::Info(job.limb).name };
			switch (Core::Classify(job.limb, cut, anything)) {
			case Core::Result::kRight:
				Finish(true, chosen + " came off");
				break;
			case Core::Result::kWrong:
				Finish(false, std::format("wanted {}, lost {}", chosen, missing.empty() ? "Head" : missing));
				break;
			case Core::Result::kNothing:
				Finish(false, chosen + " stayed on. Is the Humanoid Asset Pack installed?");
				break;
			}
		}
	}

	void NextLimb()
	{
		selected = Core::Next(selected);
		Notify(std::format("VATS limb: {}", Core::Info(selected).name));
	}

	void Start()
	{
		if (job.step != Step::kIdle) {
			return;
		}
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}
		if (!DismemberingFramework::Get()) {
			Notify("VATS: Dismembering Framework 1.2.3 not found");
			return;
		}
		auto* target = FindTarget(player);
		if (!target) {
			Notify("VATS: no enemy near the crosshair");
			return;
		}
		if (const auto* reason = Refusal(target)) {
			Notify(std::format("VATS: {} is {}", target->GetName(), reason));
			return;
		}

		job = {};
		job.step = Step::kWaitForDeath;
		job.target = target->GetHandle();
		job.limb = selected;
		SKSE::log::info("test {}: {} on {} [{:08X}], time={}", tally.total + 1, Core::Info(selected).name,
			target->GetName(), target->GetFormID(), ModeName());
		target->KillImpl(player, 1.0f, true, true);
	}

	void Update()
	{
		if (job.step == Step::kIdle) {
			return;
		}
		const auto target = job.target.get();
		if (!target || !target->Is3DLoaded()) {
			Finish(false, "the enemy disappeared");
			return;
		}
		++job.frames;
		if (job.step == Step::kWaitForDeath) {
			if (target->IsDead()) {
				if (++job.framesDead >= kFramesBeforeCut) {
					Cut(target.get());
				}
			} else if (job.frames > kFramesToDie) {
				Finish(false, "the enemy did not die");
			}
		} else if (job.frames >= kFramesBeforeCheck) {
			Check(target.get());
		}
	}

	void Cancel() { job = {}; }
}
