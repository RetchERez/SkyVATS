// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "DismemberingAPI.h"

namespace DismemberingFramework
{
	API* Get()
	{
		// Asked once. Whether it is installed does not change while the game runs.
		static API* api = nullptr;
		static bool asked = false;
		if (std::exchange(asked, true)) {
			return api;
		}

		API* found = nullptr;
		// The framework registers its listener for std::byteswap(uint32_t('DF')).
		SKSE::GetMessagingInterface()->Dispatch(std::byteswap(kMessageType), &found, sizeof(void*), nullptr);
		if (!found) {
			return nullptr;
		}
		if (const auto version = found->GetVersion(); version != kVersion) {
			SKSE::log::error("Dismembering Framework interface is version {:X}, but this build needs {:X}", version, kVersion);
			return nullptr;
		}
		api = found;
		return api;
	}
}
