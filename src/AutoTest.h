#pragma once

// A hands-free test: brings in every kind of enemy, fights it through the same steps a player
// would take, and writes TEST lines with the outcome to the log. Runs only in the game's own test room.
namespace VATS::AutoTest
{
	void        Toggle();
	void        Cancel();
	bool        Running();
	std::string Update(float a_realDelta);  // text to show, or nothing
}
