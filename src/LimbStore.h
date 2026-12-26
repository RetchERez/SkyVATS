#pragma once

#include "Core.h"

// Limb health, crippling and the critical meter. Everything here is kept in the save.
namespace VATS::LimbStore
{
	Core::PerLimb<float> Left(RE::Actor* a_actor);  // 1 = unhurt, 0 = crippled
	void                 SetLeft(RE::Actor* a_actor, Core::Limb a_limb, float a_left);
	void                 HideWholeLimb(RE::Actor* a_actor, Core::Limb a_limb);
	void                 Drop(RE::FormID a_id);  // forget without undoing anything
	void                 Update(float a_realDelta);

	float Critical();
	void  AddCritical(float a_points, int a_stored);
	void  SpendCritical();

	void Register();
}
