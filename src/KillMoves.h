#pragma once

#include "Core.h"

// The game's own animations for two, in which one kills the other.
namespace VATS::KillMoves
{
	bool CanPlay(RE::Actor* a_target);
	bool CanBehead(RE::Actor* a_target);  // with what the player holds
	bool Play(RE::Actor* a_target, bool a_behead, std::uint32_t a_pick, std::size_t& a_first);  // a_first is the one to begin with, then the next
	bool IsRunning(RE::Actor* a_target);
}
