#pragma once

#include "Core.h"

// Everyone's own speed, on top of the game speed. In Fallout 4 you move at about normal speed while your strikes
// play, the enemy you strike at is slowed the most and everyone else is in between.
namespace VATS::Pace
{
	void  Set(const Core::Pace& a_pace, RE::FormID a_target);
	void  Clear();
	float Scale(const RE::Actor* a_actor, float a_delta);  // called by the game's animation threads
	void  Begin();                                         // a strike starts: count from here
	void  Report();                                        // logs how much each really moved in this strike
}
