// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace VATS::Others
{
	void Find();  // looks which known mods are running, once, when the game has loaded
	bool LimbDamageMod();  // another mod already makes some limbs take more damage
	bool KeepOwnView();  // a camera mod is running that fights any switch to third person
	void TakeCamera(bool a_please);  // asks SmoothCam to stand aside while strikes are filmed
	void LetGo(bool a_please);  // asks the target lock of others to let go of the player while VATS is open
}
