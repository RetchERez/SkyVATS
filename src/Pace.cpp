// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Pace.h"

namespace VATS::Pace
{
	namespace
	{
		constexpr RE::FormID kPlayer = 0x14;

		std::atomic<float>      you{ 1.0f };
		std::atomic<float>      enemy{ 1.0f };
		std::atomic<float>      others{ 1.0f };
		std::atomic<RE::FormID> targetID{ 0 };
		std::atomic<float>      youMoved{ 0.0f };
		std::atomic<float>      enemyMoved{ 0.0f };

		std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
	}

	void Set(const Core::Pace& a_pace, RE::FormID a_target)
	{
		you = a_pace.you;
		enemy = a_pace.target;
		others = a_pace.others;
		targetID = a_target;
	}

	void Clear() { Set({}, 0); }

	float Scale(const RE::Actor* a_actor, float a_delta)
	{
		const auto id = a_actor->GetFormID();
		if (id == kPlayer) {
			a_delta *= you;
			youMoved += a_delta;
		} else if (id == targetID) {
			a_delta *= enemy;
			enemyMoved += a_delta;
		} else {
			a_delta *= others;
		}
		return a_delta;
	}

	void Begin()
	{
		began = std::chrono::steady_clock::now();
		youMoved = 0.0f;
		enemyMoved = 0.0f;
	}

	void Report()
	{
		const std::chrono::duration<float> took = std::chrono::steady_clock::now() - began;
		SKSE::log::info("in {:.2f} real seconds you moved {:.2f} and the target {:.2f}", took.count(), youMoved.load(), enemyMoved.load());
	}
}
