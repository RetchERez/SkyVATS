// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "SelfTest.h"

#include "Game.h"
#include "Settings.h"

namespace VATS::SelfTest
{
	namespace
	{
		constexpr int        kCuts = 20;
		constexpr RE::FormID kBandits[]{ 0x0003DE8A, 0x0003DE89 };  // Nord man, Nord woman

		bool                    running = false;
		int                     done = 0;
		int                     right = 0;
		float                   time = 0.0f;
		bool                    asked = false;
		RE::ActorHandle         bandit;
		std::string             text;
		constexpr std::array    kOrder{ Core::Limb::kHead, Core::Limb::kRightArm, Core::Limb::kLeftArm, Core::Limb::kRightLeg, Core::Limb::kLeftLeg };

		Core::Limb Chosen() { return kOrder[static_cast<std::size_t>(done) % kOrder.size()]; }

		void Clear()
		{
			if (const auto actor = bandit.get()) {
				actor->Disable();  // not deleted: the game may still be busy with it
			}
			bandit = {};
			time = 0.0f;
			asked = false;
		}

		void Bring()
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			auto* base = RE::TESForm::LookupByID<RE::TESNPC>(kBandits[(done / 5) % 2]);
			if (!base) {
				text = "Cut test: no bandit to test on";
				running = false;
				return;
			}
			const auto ref = player->PlaceObjectAtMe(base, false);
			auto*      actor = ref ? ref->As<RE::Actor>() : nullptr;
			if (!actor) {
				text = "Cut test: could not bring in a bandit";
				running = false;
				return;
			}
			const float yaw = player->data.angle.z;
			actor->EnableAI(false);
			actor->SetPosition(player->GetPosition() + RE::NiPoint3{ std::sin(yaw) * 180.0f, std::cos(yaw) * 180.0f, 5.0f }, true);
			bandit = actor->GetHandle();
		}

		void Count(bool a_right)
		{
			right += a_right ? 1 : 0;
			++done;
			text = std::format("Cut test: {} right out of {}{}", right, done, done < kCuts ? "" : " - finished");
			Clear();
			running = done < kCuts;
		}
	}

	void Toggle()
	{
		if (running) {
			text = std::format("Cut test stopped: {} right out of {}", right, done);
			Cancel();
			return;
		}
		if (!Slicing::Available()) {
			text = "Cut test: Dismembering Framework is missing";
			return;
		}
		running = true;
		done = right = 0;
		time = 0.0f;
		text = "Cut test started: look at the ground in front of you";
	}

	bool Running() { return running; }
	int  Right() { return right; }

	void Cancel()
	{
		running = false;
		Clear();
	}

	std::string Update(float a_realDelta)
	{
		if (running) {
			time += a_realDelta;
			const auto actor = bandit.get();
			if (!actor) {
				if (time > 0.7f) {
					time = 0.0f;
					Bring();
				}
			} else if (!asked && time > 1.2f && actor->Is3DLoaded()) {
				asked = true;
				Slicing::HoldFramework(3.0f);
				actor->KillImpl(RE::PlayerCharacter::GetSingleton(), Game::Health(actor.get()) + 1.0f, false, true);
				Slicing::Request(actor.get(), Chosen(), true, GetSettings().cutHigh);
			} else if (time > 6.0f) {
				SKSE::log::warn("cut test {}: no answer", done + 1);
				Count(false);
			}
		}
		return std::exchange(text, {});
	}

	void OnReport(const Slicing::Report& a_report)
	{
		const auto actor = bandit.get();
		if (running && actor && actor->GetFormID() == a_report.actor) {
			Count(a_report.result == Core::CutResult::kRight);
		}
	}
}
