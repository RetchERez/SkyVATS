// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Short electronic sounds, made in code when the game starts. Nothing is taken from any game.
namespace VATS::Sound
{
	enum class Cue
	{
		kClose,
		kMove,
		kAdd,
		kUndo,
		kRefuse,
		kStrike,
		kCritical,
		kTotal
	};

	void Prepare();
	void Play(Cue a_cue);
}
