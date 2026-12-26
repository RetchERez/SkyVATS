#pragma once

#include "Core.h"

namespace VATS::TimeControl
{
	// False when another effect is already changing time.
	bool Set(float a_speed);
	void Release(const char* a_reason);
	void Update();
	bool Owned();
}
