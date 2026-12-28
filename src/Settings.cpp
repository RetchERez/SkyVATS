// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Settings.h"

#include "Others.h"

namespace VATS
{
	namespace
	{
		Core::Settings settings;
	}

	const Core::Settings& GetSettings() { return settings; }

	// In the language the game is set to. Without a file for it, the English text in the code stays.
	void LoadWords()
	{
		auto*       list = RE::INISettingCollection::GetSingleton();
		const auto* setting = list ? list->GetSetting("sLanguage:General") : nullptr;
		const char* language = setting ? setting->GetString() : nullptr;
		const auto  path = std::format("Data/Interface/Translations/SkyVATS_{}.txt", language && *language ? language : "ENGLISH");
		std::ifstream     file(path, std::ios::binary);
		const std::string bytes{ std::istreambuf_iterator<char>(file), {} };
		SKSE::log::info("{}: {} texts", path, ReadWords(bytes));
	}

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
		if ((loaded.damageMultipliers || loaded.normalHits) && Others::LimbDamageMod()) {
			loaded.damageMultipliers = loaded.normalHits = false;
			SKSE::log::info("another mod already does limb damage, so our multipliers and our limb damage outside VATS stay off");
		}
		if (loaded.camera != 0 && Others::KeepOwnView()) {
			loaded.camera = 0;
			SKSE::log::info("Improved Camera is running, so the strike camera stays off");
		}
		settings = loaded;
		SKSE::log::info("settings: enter {} / {}, slow speed {:.2f}{}, slicing {}, finisher {}", Core::KeyName(settings.keyEnter),
			Core::KeyName(settings.padEnter), settings.slowSpeed, settings.stopTime ? " (stop)" : "", settings.slicing, settings.finisher);
	}
}
