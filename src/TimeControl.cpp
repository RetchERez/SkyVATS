#include "TimeControl.h"

#include "Notify.h"

namespace VATS::TimeControl
{
	namespace
	{
		Core::TimeOwner owner;

		float Current() { return RE::BSTimer::QGlobalTimeMultiplierTarget(); }

		void Apply(const Core::TimeOwner::Change& a_change)
		{
			if (!a_change.apply) {
				return;
			}
			if (auto* timer = RE::BSTimer::GetSingleton()) {
				timer->SetGlobalTimeMultiplier(a_change.speed, true);
				SKSE::log::info("game speed set to {:.2f}, game reports {:.2f}", a_change.speed, Current());
			}
		}
	}

	void Cycle(float a_slowSpeed)
	{
		const auto change = owner.Cycle(Current(), a_slowSpeed);
		if (change.blocked) {
			Notify("VATS: another effect is already changing time");
			return;
		}
		Apply(change);
		switch (owner.Mode()) {
		case Core::TimeMode::kSlow:
			Notify("VATS: time slowed");
			break;
		case Core::TimeMode::kStop:
			Notify("VATS: time stopped");
			break;
		default:
			Notify("VATS: time normal");
			break;
		}
	}

	void Release(const char* a_reason)
	{
		const auto change = owner.Release(Current());
		if (change.apply) {
			SKSE::log::info("returning time to normal: {}", a_reason);
		}
		Apply(change);
	}

	void Update()
	{
		if (owner.Refresh(Current())) {
			SKSE::log::warn("something else set the game speed to {:.2f}; letting go", Current());
		}
	}

	Core::TimeMode Mode() { return owner.Mode(); }
}
