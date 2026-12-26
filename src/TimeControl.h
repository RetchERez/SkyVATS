#pragma once

#include "Core.h"

namespace VATS::TimeControl
{
	void Cycle(float a_slowSpeed);
	void Release(const char* a_reason);
	void Update();
	Core::TimeMode Mode();
}
