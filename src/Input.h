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

// Keyboard, mouse and gamepad. Actions are collected here and handled once a frame by Session.
namespace VATS::Input
{
	enum class Action
	{
		kEnter,
		kAdd,
		kUndo,
		kCritical,
		kExecute,
		kNextEnemy,
		kPrevEnemy,
		kCancel,
		kHand,  // use the other hand
		kSelfTest
	};

	struct Frame
	{
		std::vector<Action> actions;
		Core::Point         push;       // direction to move the limb choice, zero when there is none
		int                 step{ 0 };  // or one limb further or back in the list
	};

	void  Install();
	Frame Take(float a_realDelta);
	void  Press(Action a_action);  // as if its key was pressed; for the automatic test
	void  OnlyPress(bool a_on);    // real keys, mouse and sticks no longer reach VATS, except the test key

	// While captured, the game itself gets no input.
	void Capture(bool a_on);
	bool UsingGamepad();

	// What is printed on a key of this keyboard, in the player's language: Skyrim counts keys by their place, and
	// a French keyboard has Z where an English one has W.
	std::string KeyLabel(std::int32_t a_key);

	// Walks the player forward, through the game's normal controls.
	void Walk(bool a_forward);

	// Holds or lets go of the attack button of one hand, for casting: the game takes spells only that way.
	void Attack(bool a_hold, bool a_left = false);
}
