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

	std::optional<Cinema::Scene> Filming();  // what the camera should show, if strikes are playing
}
