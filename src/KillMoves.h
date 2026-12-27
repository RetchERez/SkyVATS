#pragma once

#include "Core.h"

// The game's own animations for two, in which one kills the other.
namespace VATS::KillMoves
{
	bool CanPlay(RE::Actor* a_target);
	bool CanBehead(RE::Actor* a_target);  // with what the player holds
	bool IsDown(RE::Actor* a_target);     // on its knees
	void Prepare(RE::Actor* a_target, bool a_again = false);  // a moment before Play; again after the game refused
	void Only(RE::FormID a_move);                             // for the tests: this animation and no other; 0 is any
	// a_first is the one to begin with, then the next. a_moment is when its blow kills, in seconds.
	bool Play(RE::Actor* a_target, bool a_behead, bool a_unseen, std::uint32_t a_pick, std::size_t& a_first, float& a_moment);
	bool Joined(RE::Actor* a_target);     // both really move together
	void Finish(RE::Actor* a_target);     // the blow has fallen, so it dies, whatever its animation did
	void Release(RE::Actor* a_target);    // both are free again, and it can die like anyone else
	std::string Report(RE::Actor* a_target);
	bool IsRunning(RE::Actor* a_target);
}
