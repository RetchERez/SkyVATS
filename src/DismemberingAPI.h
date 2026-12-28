// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Client side of the Dismembering Framework plugin interface, version 1.0.2.
// The order of these functions must match src/API.h in
// https://github.com/Seb263/SkyrimSE_DismemberingFramework (GPL-3.0, by Seb263).

namespace DismemberingFramework
{
	// Must match DismembermentParams in the framework's API, member for member.
	struct DismembermentParams
	{
		bool         forceExecution = false;
		std::string  specificNode;
		bool         ignoreArmorClass = false;
		bool         noLimbImpulse = false;
		bool         noSoundEffect = false;
		bool         noPlayerEffect = false;
		RE::HitData* hitData = nullptr;
	};

	class API
	{
	public:
		virtual std::size_t GetVersion() const = 0;
		// Passing no params forces the cut, with no sound and no extra slow motion.
		virtual void Dismember(RE::Actor* a_target, const RE::BSFixedString& a_node, RE::Actor* a_aggressor, RE::TESObjectWEAP* a_weapon, const DismembermentParams* a_params) const = 0;
		virtual bool IsDismembered(RE::Actor* a_actor) const = 0;
		virtual bool IsDismemberedNode(RE::Actor* a_actor, const RE::BSFixedString& a_node) const = 0;
		virtual void PostDecapitate(RE::Actor* a_actor, RE::Actor* a_head) const = 0;
		virtual void RefreshActorDismemberedState(RE::Actor* a_actor) const = 0;

	protected:
		~API() = default;
	};

	inline constexpr std::uint32_t kMessageType = ('D' << 8) | 'F';
	inline constexpr std::size_t   kVersion = (1 << 16) | (0 << 8) | 2;

	// Null when the framework is missing or its interface version is not the one above.
	// Call after kDataLoaded.
	API* Get();
}
