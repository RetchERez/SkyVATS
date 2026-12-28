// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Cinema.h"
#include "Core.h"

// The one state machine behind VATS: idle, choosing, playing back strikes, finisher moment.
namespace VATS::Session
{
	void Draw(RE::GFxMovieView* a_movie);  // once a frame from the HUD, also while time is stopped
	void Frame();                          // the actual work, on the main thread
	bool CouldEnter();
	void Interrupt(const char* a_reason);
	void Reset();  // a game is being loaded

	// True when the hit must not happen, because the strike was rolled as a miss.
	bool OnHit(RE::Actor* a_target, RE::HitData& a_hit);
	void OnArrow(RE::Projectile* a_arrow);
	void OnTouch(RE::TESObjectREFR* a_target, RE::TESObjectREFR* a_cause, RE::FormID a_source);  // any hit, also of a spell

	// ---- For the automatic test ----

	enum class Doing
	{
		kNothing,
		kChoosing,
		kStriking,
		kFinisher
	};

	struct Status
	{
		Doing               doing{};
		Core::PerLimb<bool> usable{};
		bool                left{ false };  // the hand in use
		std::size_t         queued{ 0 };
	};

	struct Round
	{
		std::string reason;
		int         done{ 0 };
		int         landed{ 0 };
		int         killMoves{ 0 };
		int         sneaks{ 0 };
		float       spellExpected{ 0.0f };  // of the last spell that hit
		float       spellWas{ -1.0f };
		float       bladeAway{ -1.0f };  // of the melee strikes that landed, the one where the blade stayed farthest from the body
		bool        blocked{ false };    // a blow was blocked
		int         given{ 0 };          // touched, but the game did not count it, so we did
	};

	// How well the last cut fits its blow, in real seconds; below 0 when the limb was off before the blade was there.
	struct CutTime
	{
		RE::FormID actor{ 0 };
		float      late{ 0.0f };
		float      world{ 0.0f };  // the same as the slowed world felt it: how far the blade had moved on
		bool       told{ true };  // the animation itself told when the blade was there
	};
	std::optional<CutTime> LastCut();

	Status Now();
	Round  LastRound();
	std::string Resists();  // the line about resistances that is on the screen
	void   Select(Core::Limb a_limb);
	void   RigKill(bool a_always);  // while rigged: always or never a kill animation
	void   Rig(std::optional<bool> a_hits);  // decides every strike instead of the dice

	std::optional<Cinema::Scene> Filming();  // what the camera should show, if strikes are playing
}
