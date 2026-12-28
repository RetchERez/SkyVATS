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

// The game's own animations for two, in which one kills the other.
namespace VATS::KillMoves
{
	bool CanPlay(RE::Actor* a_target);
	bool CanBehead(RE::Actor* a_target);  // with what the player holds
	bool IsDown(RE::Actor* a_target);     // on its knees
	void Prepare(RE::Actor* a_target);                       // a moment before Play
	void Only(RE::FormID a_move);                             // for the tests: this animation and no other; 0 is any
	// a_first is the one to begin with, then the next. a_moment is when its blow kills, in seconds.
	bool Play(RE::Actor* a_target, bool a_behead, bool a_unseen, std::uint32_t a_pick, std::size_t& a_first, float& a_moment);
	bool Joined(RE::Actor* a_target);     // both really move together
	void Finish(RE::Actor* a_target);     // the blow has fallen, so it dies, whatever its animation did
	void Release(RE::Actor* a_target);    // both are free again, and it can die like anyone else
	std::string Report(RE::Actor* a_target);
	bool IsRunning(RE::Actor* a_target);

	// When the blade goes through the neck in the animation that was started last, in seconds; 0 when it does not.
	float NeckMoment();
	// What the animations of both have said since the last call: the name of the event, and whose it was.
	std::vector<std::pair<std::string, bool>> Heard();
}
