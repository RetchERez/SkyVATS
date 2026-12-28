// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Slicing.h"

// One key that makes 20 test cuts on bandits it brings in itself, and writes the score to the log.
namespace VATS::SelfTest
{
	void        Toggle();
	void        Cancel();
	bool        Running();
	int         Right();  // cuts that came off where they should, so far
	std::string Update(float a_realDelta);  // text to show, or nothing
	void        OnReport(const Slicing::Report& a_report);
}
