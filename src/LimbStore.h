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

// Limb health, crippling and the critical meter. Everything here is kept in the save.
namespace VATS::LimbStore
{
	Core::PerLimb<float> Left(RE::Actor* a_actor);  // 1 = unhurt, 0 = crippled
	void                 SetLeft(RE::Actor* a_actor, Core::Limb a_limb, float a_left);
	void                 HideWholeLimb(RE::Actor* a_actor, Core::Limb a_limb);
	void                 Drop(RE::FormID a_id);  // forget without undoing anything
	void                 Update(float a_realDelta);

	float Critical();
	void  AddCritical(float a_points, int a_stored);
	void  SpendCritical();

	void Register();
}
