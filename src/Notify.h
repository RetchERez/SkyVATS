// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace VATS
{
	// Shows a message in the corner of the screen and writes it to the log.
	inline void Notify(const std::string& a_text)
	{
		SKSE::log::info("{}", a_text);
		RE::SendHUDMessage::ShowHUDMessage(a_text.c_str(), nullptr, false);
	}
}
