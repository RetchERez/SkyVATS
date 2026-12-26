#include "DismemberingAPI.h"

namespace DismemberingFramework
{
	API* Get()
	{
		// Asked once. Whether it is installed does not change while the game runs.
		static API* api = nullptr;
		static bool asked = false;
		if (std::exchange(asked, true)) {
			return api;
		}

		API* found = nullptr;
		// The framework registers its listener for std::byteswap(uint32_t('DF')).
		SKSE::GetMessagingInterface()->Dispatch(std::byteswap(kMessageType), &found, sizeof(void*), nullptr);
		if (!found) {
			return nullptr;
		}
		if (const auto version = found->GetVersion(); version != kVersion) {
			SKSE::log::error("Dismembering Framework interface is version {:X}, but this build needs {:X}", version, kVersion);
			return nullptr;
		}
		api = found;
		return api;
	}
}
