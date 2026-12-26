#include "TimeControl.h"

namespace VATS::TimeControl
{
	namespace
	{
		Core::TimeOwner owner;

		float Current() { return RE::BSTimer::QGlobalTimeMultiplierTarget(); }

		void Apply(float a_speed)
		{
			if (auto* timer = RE::BSTimer::GetSingleton()) {
				timer->SetGlobalTimeMultiplier(a_speed, true);
				SKSE::log::info("game speed set to {:.2f}, game reports {:.2f}", a_speed, Current());
			}
		}
	}

	bool Set(float a_speed)
	{
		if (owner.Owned() && Core::Near(Current(), a_speed)) {
			return true;
		}
		const auto speed = owner.Take(Current(), a_speed);
		if (speed) {
			Apply(*speed);
		}
		return speed.has_value();
	}

	void Release(const char* a_reason)
	{
		if (const auto speed = owner.Release(Current())) {
			SKSE::log::info("returning time to normal: {}", a_reason);
			Apply(*speed);
		}
	}

	void Update()
	{
		if (owner.Refresh(Current())) {
			SKSE::log::warn("something else set the game speed to {:.2f}; letting go", Current());
		}
	}

	bool Owned() { return owner.Owned(); }
}
