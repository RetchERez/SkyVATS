// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Others.h"

#include <Windows.h>

#include <Psapi.h>

#include "SmoothCamAPI.h"
#include "TrueDirectionalMovementAPI.h"

#undef PlaySound

namespace VATS::Others
{
	namespace
	{
		TDM_API::IVTDM1* movement = nullptr;
		TDM_API::IVTDM5* targetLock = nullptr;  // only newer versions can let go of the target too
		SmoothCamAPI::IVSmoothCam1* smoothCam = nullptr;
		bool             haveCamera = false;  // SmoothCam gave it to us
		bool             cameraRefused = false;
		bool             ownView = false;
		bool             limbDamage = false;
		bool             asked = false;
		bool             freeMovement = false;  // what we were given, and must give back
		bool             freeLock = false;

		std::string Lower(std::string a_text)
		{
			std::ranges::transform(a_text, a_text.begin(), [](unsigned char a_char) { return static_cast<char>(std::tolower(a_char)); });
			return a_text;
		}

		// The names of all SKSE plugins that are loaded, in small letters.
		std::set<std::string> Plugins()
		{
			std::set<std::string> out;
			std::vector<HMODULE>  modules(2048);
			DWORD                 bytes = 0;
			if (!K32EnumProcessModules(GetCurrentProcess(), modules.data(), static_cast<DWORD>(modules.size() * sizeof(HMODULE)), &bytes)) {
				SKSE::log::warn("cannot see which other mods are running");
				return out;
			}
			modules.resize(std::min(modules.size(), bytes / sizeof(HMODULE)));
			for (const auto module : modules) {
				char       path[1024]{};
				const auto length = GetModuleFileNameA(module, path, sizeof(path));
				const auto text = Lower(std::string(path, std::min<std::size_t>(length, sizeof(path))));
				if (const auto at = text.rfind('\\'); at != std::string::npos && text.contains("\\skse\\plugins\\")) {
					out.insert(text.substr(at + 1));
				}
			}
			return out;
		}

		void OnSmoothCam(SKSE::MessagingInterface::Message* a_message)
		{
			if (!a_message || a_message->type != 0 || a_message->dataLen != sizeof(SmoothCamAPI::PluginResponse) || !a_message->data) {
				return;
			}
			const auto* answer = static_cast<const SmoothCamAPI::PluginResponse*>(a_message->data);
			if (answer->type == 1 && answer->data) {
				smoothCam = static_cast<SmoothCamAPI::IVSmoothCam1*>(static_cast<const SmoothCamAPI::InterfaceContainer*>(answer->data)->instance);
			}
		}

		bool Given(TDM_API::APIResult a_result)
		{
			return a_result == TDM_API::APIResult::OK || a_result == TDM_API::APIResult::AlreadyGiven;
		}
	}

	void Find()
	{
		constexpr std::array kKnown{
			std::pair{ "precision.dll", "Precision" },
			std::pair{ "truedirectionalmovement.dll", "True Directional Movement" },
			std::pair{ "truehud.dll", "TrueHUD" },
			std::pair{ "openanimationreplacer.dll", "Open Animation Replacer" },
			std::pair{ "pairedanimationimprovements.dll", "Paired Animation Improvements" },
			std::pair{ "animationqueuefix.dll", "Animation Queue Fix" },
			std::pair{ "smoothcam.dll", "SmoothCam" },
			std::pair{ "improvedcamerase.dll", "Improved Camera" },
			std::pair{ "skyrimsoulsre.dll", "Skyrim Souls RE" },
			std::pair{ "chocolatepoisereforged.dll", "Chocolate Poise" },
			std::pair{ "loki_poise.dll", "POISE" },
			std::pair{ "scar.dll", "SCAR" },
			std::pair{ "valhallacombat.dll", "Valhalla Combat" },
			std::pair{ "kaputt.dll", "Kaputt" },
		};
		const auto  plugins = Plugins();
		std::string found;
		for (const auto& [file, name] : kKnown) {
			if (plugins.contains(file)) {
				found += (found.empty() ? "" : ", ") + std::string(name);
			}
		}
		if (auto* data = RE::TESDataHandler::GetSingleton(); data && data->LookupModByName("VioLens SE.esp")) {
			found += (found.empty() ? "" : ", ") + std::string("VioLens");
		}
		for (const auto& file : plugins) {
			if (file == "accuracy.dll" || file.contains("locational")) {
				limbDamage = true;
				found += (found.empty() ? "" : ", ") + file + " (limb damage)";
			}
		}
		SKSE::log::info("other mods found: {}", found.empty() ? "none that matter here" : found);

		if (plugins.contains("truedirectionalmovement.dll")) {
			targetLock = static_cast<TDM_API::IVTDM5*>(TDM_API::RequestPluginAPI(TDM_API::InterfaceVersion::V5));
			movement = targetLock ? targetLock : static_cast<TDM_API::IVTDM1*>(TDM_API::RequestPluginAPI(TDM_API::InterfaceVersion::V1));
			SKSE::log::info("True Directional Movement: {}", targetLock ? "connected" : movement ? "connected, but too old to let go of a locked target" : "does not answer");
		}
		if (const auto* messages = SKSE::GetMessagingInterface(); messages && plugins.contains("smoothcam.dll")) {
			// SmoothCam answers while we ask, so the interface is there right after.
			SmoothCamAPI::InterfaceRequest request;
			SmoothCamAPI::PluginCommand    command;
			command.request = &request;
			if (messages->RegisterListener(SmoothCamAPI::kPluginName, OnSmoothCam)) {
				messages->Dispatch(0, &command, sizeof(command), SmoothCamAPI::kPluginName);
			}
			SKSE::log::info("SmoothCam: {}", smoothCam ? "connected" : "does not answer");
		}
		// It turns every switch to third person into its own first person view, and cannot be asked to stop.
		ownView = plugins.contains("improvedcamerase.dll");
	}

	bool LimbDamageMod() { return limbDamage; }

	bool KeepOwnView() { return ownView; }

	void TakeCamera(bool a_please)
	{
		if (!smoothCam || (!a_please && !haveCamera)) {
			cameraRefused = cameraRefused && a_please;
			return;
		}
		const auto me = SKSE::GetPluginHandle();
		if (!a_please) {
			smoothCam->ReleaseCameraControl(me);
			haveCamera = cameraRefused = false;
			SKSE::log::info("SmoothCam has the camera again");
			return;
		}
		if (haveCamera) {
			return;
		}
		const auto answer = smoothCam->RequestCameraControl(me);
		haveCamera = answer == SmoothCamAPI::APIResult::OK || answer == SmoothCamAPI::APIResult::AlreadyGiven;
		if (haveCamera) {
			SKSE::log::info("SmoothCam lets go of the camera");
		} else if (!std::exchange(cameraRefused, true)) {
			SKSE::log::info("SmoothCam keeps the camera, answer {}", static_cast<int>(answer));
		}
	}

	void LetGo(bool a_please)
	{
		if (!movement || (!a_please && !freeMovement && !freeLock)) {
			asked = asked && a_please;
			return;
		}
		const auto me = SKSE::GetPluginHandle();
		if (a_please) {
			// Asked again every frame until given: another mod may hold it for a moment.
			freeMovement = freeMovement || Given(movement->RequestDisableDirectionalMovement(me));
			freeLock = freeLock || (targetLock && Given(targetLock->RequestDisableTargetLock(me)));
			if (!std::exchange(asked, true)) {
				SKSE::log::info("True Directional Movement lets go: movement {}, target lock {}", freeMovement, freeLock);
			}
			return;
		}
		if (std::exchange(freeMovement, false)) {
			movement->ReleaseDisableDirectionalMovement(me);
		}
		if (std::exchange(freeLock, false)) {
			targetLock->ReleaseDisableTargetLock(me);
		}
		asked = false;
		SKSE::log::info("True Directional Movement has control again");
	}
}
