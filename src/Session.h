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
	};

	Status Now();
	Round  LastRound();
	std::string Resists();  // the line about resistances that is on the screen
	void   Select(Core::Limb a_limb);
	void   RigKill(bool a_always);  // while rigged: always or never a kill animation
	void   Rig(std::optional<bool> a_hits);  // decides every strike instead of the dice

	std::optional<Cinema::Scene> Filming();  // what the camera should show, if strikes are playing
}
