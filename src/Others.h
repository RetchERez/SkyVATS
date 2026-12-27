#pragma once

namespace VATS::Others
{
	void Find();  // looks which known mods are running, once, when the game has loaded
	bool LimbDamageMod();  // another mod already makes some limbs take more damage
	bool KeepOwnView();  // a camera mod is running that fights any switch to third person
	void TakeCamera(bool a_please);  // asks SmoothCam to stand aside while strikes are filmed
	void LetGo(bool a_please);  // asks the target lock of others to let go of the player while VATS is open
}
