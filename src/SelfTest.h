#pragma once

#include "Slicing.h"

// One key that makes 20 test cuts on bandits it brings in itself, and writes the score to the log.
namespace VATS::SelfTest
{
	void        Toggle();
	void        Cancel();
	std::string Update(float a_realDelta);  // text to show, or nothing
	void        OnReport(const Slicing::Report& a_report);
}
