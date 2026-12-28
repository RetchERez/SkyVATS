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

// Everyone's own speed, on top of the game speed. In Fallout 4 you move at about normal speed while your strikes
// play, the enemy you strike at is slowed the most and everyone else is in between.
namespace VATS::Pace
{
	void  Set(const Core::Pace& a_pace, RE::FormID a_target);
	void  Clear();
	float Scale(const RE::Actor* a_actor, float a_delta);  // called by the game's animation threads
	void  Begin();                                         // a strike starts: count from here
	void  Report();                                        // logs how much each really moved in this strike
}
