#pragma once

#include "Slicing.h"

// One key that makes 20 test cuts on bandits it brings in itself, and writes the score to the log.
namespace VATS::SelfTest
{
	void        Toggle();
	void        Cancel();
	bool        Running();
	int         Right();  // cuts that came off where they should, so far
	std::string Update(float a_realDelta);  // text to show, or nothing
	void        OnReport(const Slicing::Report& a_report);
}
