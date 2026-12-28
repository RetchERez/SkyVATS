// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Core.h"

// Cutting the chosen limb off, through Dismembering Framework.
namespace VATS::Slicing
{
	bool Available();
	bool IsCut(RE::Actor* a_actor, Core::Limb a_limb);
	bool CanCut(RE::Actor* a_actor, Core::Limb a_limb);

	// Cuts the limb once the actor is dead. a_kill makes sure of the death first.
	void Request(RE::Actor* a_actor, Core::Limb a_limb, bool a_kill, bool a_cutHigh);
	// Keeps the framework from picking a limb by itself for a moment.
	void HoldFramework(float a_seconds);
	void Update(float a_realDelta);
	void Reset();

	// Vanilla killmoves take over the camera and the game speed.
	void HoldKillmoves(bool a_hold);
	// Our changes to the game's globals must never end up in a save.
	void RestoreGlobals();

	struct Report
	{
		std::uint32_t   actor{ 0 };
		Core::Limb      limb{};
		Core::CutResult result{};
	};
	// The last finished cut, handed out once.
	std::optional<Report> TakeReport();
}
