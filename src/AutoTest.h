// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A hands-free test: brings in every kind of enemy, fights it through the same steps a player
// would take, and writes TEST lines with the outcome to the log. Runs only in the game's own test room.
namespace VATS::AutoTest
{
	void        Toggle();
	void        Cancel();
	bool        Running();
	std::string Update(float a_realDelta);  // text to show, or nothing
}
