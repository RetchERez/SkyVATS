#pragma once

namespace VATS::Others
{
	void Find();  // looks which known mods are running, once, when the game has loaded
	bool LimbDamageMod();  // another mod already makes some limbs take more damage
	void LetGo(bool a_please);  // asks the target lock of others to let go of the player while VATS is open
}
