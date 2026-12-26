#include "DismemberingAPI.h"

namespace DismemberingFramework
{
	API* Get()
	{
		static API* api = nullptr;
		if (api) {
			return api;
		}

		API* found = nullptr;
		// The framework registers its listener for std::byteswap(uint32_t('DF')).
		SKSE::GetMessagingInterface()->Dispatch(std::byteswap(kMessageType), &found, sizeof(void*), nullptr);
		if (!found) {
			return nullptr;
		}
		if (const auto version = found->GetVersion(); version != kVersion) {
			static bool reported = false;
			if (!std::exchange(reported, true)) {
				SKSE::log::error("Dismembering Framework interface is version {:X}, but this build needs {:X}", version, kVersion);
			}
			return nullptr;
		}
		api = found;
		return api;
	}
}
