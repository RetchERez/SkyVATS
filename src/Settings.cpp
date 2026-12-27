#include "Settings.h"

#include "Others.h"

namespace VATS
{
	namespace
	{
		Core::Settings settings;
	}

	const Core::Settings& GetSettings() { return settings; }

	// The first file holds our defaults. MCM Helper writes the second one, with only the
	// settings the player has changed in the menu.
	void LoadSettings()
	{
		Core::Settings loaded;
		for (const auto* path : { "Data/MCM/Config/SkyVATS/settings.ini", "Data/MCM/Settings/SkyVATS.ini" }) {
			std::ifstream file(path);
			if (!file) {
				SKSE::log::info("{} not found", path);
				continue;
			}
			std::vector<std::string> problems;
			Core::ReadSettings(file, loaded, problems);
			for (const auto& line : problems) {
				SKSE::log::warn("{}: ignored setting: {}", path, line);
			}
		}
		if (loaded.damageMultipliers && Others::LimbDamageMod()) {
			loaded.damageMultipliers = false;
			SKSE::log::info("another mod already changes the damage to limbs, so ours stays off");
		}
		settings = loaded;
		SKSE::log::info("settings: enter {} / {}, slow speed {:.2f}{}, slicing {}, finisher {}", Core::KeyName(settings.keyEnter),
			Core::KeyName(settings.padEnter), settings.slowSpeed, settings.stopTime ? " (stop)" : "", settings.slicing, settings.finisher);
	}
}
