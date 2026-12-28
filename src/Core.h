// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Words.h"

// Game-independent logic. Nothing in here touches Skyrim, so tests/ can run it anywhere.

#include <format>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <istream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace VATS::Core
{
	// ---- Limbs ----

	enum class Limb : std::uint8_t
	{
		kHead,
		kTorso,
		kRightArm,
		kLeftArm,
		kRightLeg,
		kLeftLeg,
		kTotal
	};

	inline constexpr std::size_t kLimbCount = static_cast<std::size_t>(Limb::kTotal);

	template <class T>
	using PerLimb = std::array<T, kLimbCount>;

	struct LimbInfo
	{
		std::string_view name;
		// Where the limb is cut. The first entry is the top of the limb. The rest are tried, in
		// order, when the installed Dismembering Framework pack has no cut defined at the top.
		std::array<const char*, 3> cutNodes;
		// Points used for aiming and for checking how much of the limb is in view.
		std::array<const char*, 3> aimNodes;
		float                      baseChance;    // percent
		float                      healthShare;   // limb health as a share of the enemy's maximum; 0 = cannot be crippled
		float                      damageToBody;  // multiplier on the damage to the enemy's health
	};

	// Limb health, damage and the differences in chance between limbs are those of a human in Fallout 4
	// (HumanBodyPartData in Fallout4.esm), but the head takes 1.5 times the damage, not 2: Skyrim's toughest
	// enemies would otherwise fall to a single round of strikes.
	inline constexpr PerLimb<LimbInfo> kLimbs{ {
		{ "Head", { "NPC Head [Head]", "NPC Neck [Neck]", nullptr }, { "NPC Head [Head]", "NPC Neck [Neck]", nullptr }, 40.0f, 0.20f, 1.5f },
		{ "Torso", { nullptr, nullptr, nullptr }, { "NPC Spine2 [Spn2]", "NPC Spine1 [Spn1]", "NPC Pelvis [Pelv]" }, 70.0f, 0.0f, 1.0f },
		{ "Right Arm", { "NPC R UpperArm [RUar]", "NPC R Forearm [RLar]", "NPC R Hand [RHnd]" }, { "NPC R Forearm [RLar]", "NPC R UpperArm [RUar]", "NPC R Hand [RHnd]" }, 55.0f, 0.25f, 1.0f },
		{ "Left Arm", { "NPC L UpperArm [LUar]", "NPC L Forearm [LLar]", "NPC L Hand [LHnd]" }, { "NPC L Forearm [LLar]", "NPC L UpperArm [LUar]", "NPC L Hand [LHnd]" }, 55.0f, 0.25f, 1.0f },
		{ "Right Leg", { "NPC R Thigh [RThg]", "NPC R Calf [RClf]", "NPC R Foot [Rft ]" }, { "NPC R Calf [RClf]", "NPC R Thigh [RThg]", "NPC R Foot [Rft ]" }, 60.0f, 0.35f, 1.0f },
		{ "Left Leg", { "NPC L Thigh [LThg]", "NPC L Calf [LClf]", "NPC L Foot [Lft ]" }, { "NPC L Calf [LClf]", "NPC L Thigh [LThg]", "NPC L Foot [Lft ]" }, 60.0f, 0.35f, 1.0f },
	} };

	constexpr std::size_t     Index(Limb a_limb) { return static_cast<std::size_t>(a_limb); }
	constexpr const LimbInfo& Info(Limb a_limb) { return kLimbs[Index(a_limb)]; }
	constexpr bool            CanBeCut(Limb a_limb) { return Info(a_limb).cutNodes[0] != nullptr; }

	// ---- Weapons ----

	enum class Weapon : std::uint8_t
	{
		kNone,
		kDagger,
		kSword,
		kWarAxe,
		kMace,
		kGreatsword,
		kBattleaxe,
		kWarhammer,
		kBow,
		kCrossbow,
		kSpell,  // aimed magic: a spell, a staff or a scroll
		kFist,
		kClaws,  // of a werewolf or a Vampire Lord
		kTotal
	};

	struct WeaponInfo
	{
		float stamina;
		float limbDamage;  // multiplier on damage to the limb
		bool  cutsOnKill;
		bool  cutsOnCritical;
		bool  ranged;
	};

	inline constexpr std::array<WeaponInfo, static_cast<std::size_t>(Weapon::kTotal)> kWeapons{ {
		{ 0.0f, 1.0f, false, false, false },   // none
		{ 15.0f, 1.0f, false, true, false },   // dagger
		{ 20.0f, 1.0f, true, true, false },    // sword
		{ 22.0f, 1.25f, true, true, false },   // war axe
		{ 24.0f, 1.5f, false, false, false },  // mace
		{ 35.0f, 1.0f, true, true, false },    // greatsword
		{ 35.0f, 1.25f, true, true, false },   // battleaxe
		{ 35.0f, 1.5f, false, false, false },  // warhammer
		{ 25.0f, 1.0f, false, true, true },    // bow
		{ 30.0f, 1.0f, false, true, true },    // crossbow
		{ 0.0f, 1.0f, false, false, true },    // spell; it costs its own magicka
		{ 12.0f, 1.0f, false, false, false },  // fists
		{ 18.0f, 1.25f, true, true, false },   // claws
	} };

	constexpr const WeaponInfo& Info(Weapon a_weapon) { return kWeapons[static_cast<std::size_t>(a_weapon)]; }

	// ---- Settings ----

	// SKSE key codes: keyboard, then mouse from 256, then gamepad from 266.
	inline constexpr std::int32_t kNoKey = -1;
	inline constexpr std::int32_t kFirstPad = 266;
	inline constexpr std::int32_t kLastKey = 281;

	enum class FinisherWhen : std::int32_t
	{
		kLastEnemy,
		kChance,
		kAlways
	};

	struct Settings
	{
		bool  stopTime{ false };
		float slowSpeed{ 0.10f };
		float rangedSpeed{ 0.25f };
		float meleeSpeed{ 0.50f };  // Fallout 4 uses 0.70; slower is the owner's choice

		float maxChance{ 95.0f };
		float staminaCost{ 1.0f };
		float criticalFill{ 100.0f };  // percent of Fallout 4's rate
		float damageTaken{ 0.10f };  // share of a blow the player feels during VATS, as in Fallout 4
		float limbHealth{ 1.0f };
		float damageDone{ 1.0f };  // on every strike in VATS
		float maxStrikes{ 5.0f };  // in one round, if stamina allows
		bool  damageMultipliers{ true };
		bool  showDamage{ true };   // what each strike should take off
		bool  onlyEnemies{ true };  // nobody who has done nothing to the player
		float bluntPierce{ 25.0f };  // percent of armor that maces and warhammers ignore; 0 = none
		bool  limbArmor{ true };   // each limb is protected by the piece worn there
		bool  normalHits{ true };  // hits outside VATS wear limbs down too

		bool slicing{ true };
		bool severStrikes{ true };
		bool keepUnhurt{ true };     // a killing blow does not take off an arm or leg that was unhurt until then
		bool realisticCuts{ false };  // only swords and axes take limbs off
		bool cutHigh{ true };

		bool         finisher{ true };
		std::int32_t finisherWhen{ 0 };
		float        finisherChance{ 50.0f };
		bool         killMoves{ true };
		float        killMoveChance{ 50.0f };  // a killing strike is one of Skyrim's kill animations instead of a swing
		float        finisherTime{ 2.5f };

		float textSize{ 1.25f };
		std::int32_t color{ 0 };  // 0 silver, 1 Fallout 4 green, 2 amber, 3 ice blue, 4 the three below
		float        colorRed{ 190.0f };
		float        colorGreen{ 197.0f };
		float        colorBlue{ 206.0f };
		float soundVolume{ 0.0f };  // off, unless the player wants them
		std::int32_t camera{ 2 };  // while strikes play: 0 own view, 1 third person, 2 cinematic
		bool  vatsSkills{ true };
		bool  testTools{ false };

		// As in Fallout 4's own VATS screen (VATSMenu.swf), except how VATS opens and that a strike can be undone.
		std::int32_t keyEnter{ 47 };       // V; adds a strike once VATS is open, like Fallout 4's Q
		std::int32_t keyCancel{ 15 };      // Tab
		std::int32_t keyAdd{ 256 };        // left mouse
		std::int32_t keyUndo{ 257 };       // right mouse
		std::int32_t keyCritical{ 57 };    // Space
		std::int32_t keyExecute{ 18 };     // E
		std::int32_t keyNextEnemy{ 32 };   // D
		std::int32_t keyPrevEnemy{ 30 };   // A
		std::int32_t keyHand{ 16 };        // Q
		std::int32_t keySelfTest{ 68 };    // F10
		std::int32_t padEnter{ 267 };      // D-pad down
		bool         padHold{ true };
		std::int32_t padAdd{ 281 };        // right trigger
		std::int32_t padUndo{ 280 };       // left trigger
		std::int32_t padCritical{ 278 };   // X
		std::int32_t padExecute{ 276 };    // A
		std::int32_t padCancel{ 277 };     // B
		std::int32_t padHand{ 279 };       // Y
	};

	struct FloatSetting
	{
		std::string_view name;
		float Settings::*member;
		float            min;
		float            max;
	};

	inline constexpr std::array kFloatSettings{
		FloatSetting{ "fSlowSpeed", &Settings::slowSpeed, 0.10f, 0.50f },
		FloatSetting{ "fRangedSpeed", &Settings::rangedSpeed, 0.10f, 1.0f },
		FloatSetting{ "fMeleeSpeed", &Settings::meleeSpeed, 0.10f, 1.0f },
		FloatSetting{ "fMaxChance", &Settings::maxChance, 50.0f, 100.0f },
		FloatSetting{ "fBluntPierce", &Settings::bluntPierce, 0.0f, 100.0f },
		FloatSetting{ "fStaminaCost", &Settings::staminaCost, 0.0f, 3.0f },
		FloatSetting{ "fCriticalFill", &Settings::criticalFill, 0.0f, 500.0f },
		FloatSetting{ "fDamageTaken", &Settings::damageTaken, 0.0f, 1.0f },
		FloatSetting{ "fDamageDone", &Settings::damageDone, 0.25f, 3.0f },
		FloatSetting{ "fMaxStrikes", &Settings::maxStrikes, 1.0f, 5.0f },
		FloatSetting{ "fLimbHealth", &Settings::limbHealth, 0.25f, 4.0f },
		FloatSetting{ "fFinisherChance", &Settings::finisherChance, 0.0f, 100.0f },
		FloatSetting{ "fKillMoveChance", &Settings::killMoveChance, 0.0f, 100.0f },
		FloatSetting{ "fFinisherTime", &Settings::finisherTime, 1.0f, 5.0f },
		FloatSetting{ "fTextSize", &Settings::textSize, 0.75f, 2.0f },
		FloatSetting{ "fColorRed", &Settings::colorRed, 0.0f, 255.0f },
		FloatSetting{ "fColorGreen", &Settings::colorGreen, 0.0f, 255.0f },
		FloatSetting{ "fColorBlue", &Settings::colorBlue, 0.0f, 255.0f },
		FloatSetting{ "fSoundVolume", &Settings::soundVolume, 0.0f, 1.0f },
	};

	inline constexpr std::array<std::pair<std::string_view, bool Settings::*>, 16> kBoolSettings{ {
		{ "bLimbArmor", &Settings::limbArmor },
		{ "bOnlyEnemies", &Settings::onlyEnemies },
		{ "bShowDamage", &Settings::showDamage },
		{ "bNormalHits", &Settings::normalHits },
		{ "bStopTime", &Settings::stopTime },
		{ "bDamageMultipliers", &Settings::damageMultipliers },
		{ "bSlicing", &Settings::slicing },
		{ "bSeverStrikes", &Settings::severStrikes },
		{ "bKeepUnhurt", &Settings::keepUnhurt },
		{ "bRealisticCuts", &Settings::realisticCuts },
		{ "bCutHigh", &Settings::cutHigh },
		{ "bFinisher", &Settings::finisher },
		{ "bKillMoves", &Settings::killMoves },
		{ "bTestTools", &Settings::testTools },
		{ "bPadHold", &Settings::padHold },
		{ "bVatsSkills", &Settings::vatsSkills },
	} };

	inline constexpr std::array<std::pair<std::string_view, std::int32_t Settings::*>, 17> kKeySettings{ {
		{ "iKeyEnter", &Settings::keyEnter },
		{ "iKeyCancel", &Settings::keyCancel },
		{ "iKeyAdd", &Settings::keyAdd },
		{ "iKeyUndo", &Settings::keyUndo },
		{ "iKeyCritical", &Settings::keyCritical },
		{ "iKeyExecute", &Settings::keyExecute },
		{ "iKeyNextEnemy", &Settings::keyNextEnemy },
		{ "iKeyPrevEnemy", &Settings::keyPrevEnemy },
		{ "iKeyHand", &Settings::keyHand },
		{ "iKeySelfTest", &Settings::keySelfTest },
		{ "iPadEnter", &Settings::padEnter },
		{ "iPadAdd", &Settings::padAdd },
		{ "iPadUndo", &Settings::padUndo },
		{ "iPadCritical", &Settings::padCritical },
		{ "iPadExecute", &Settings::padExecute },
		{ "iPadCancel", &Settings::padCancel },
		{ "iPadHand", &Settings::padHand },
	} };

	inline std::string_view Trim(std::string_view a_text)
	{
		constexpr std::string_view blank{ " \t\r\n" };
		const auto                 first = a_text.find_first_not_of(blank);
		if (first == std::string_view::npos) {
			return {};
		}
		return a_text.substr(first, a_text.find_last_not_of(blank) - first + 1);
	}

	template <class T>
	bool ParseNumber(std::string_view a_text, T& a_out)
	{
		T          value{};
		const auto end = a_text.data() + a_text.size();
		const auto [ptr, ec] = std::from_chars(a_text.data(), end, value);
		if (ec != std::errc{} || ptr != end) {
			return false;
		}
		a_out = value;
		return true;
	}

	inline bool ApplySetting(Settings& a_settings, std::string_view a_key, std::string_view a_value)
	{
		for (const auto& setting : kFloatSettings) {
			if (setting.name == a_key) {
				float value{};
				if (!ParseNumber(a_value, value) || !std::isfinite(value)) {
					return false;
				}
				a_settings.*setting.member = std::clamp(value, setting.min, setting.max);
				return true;
			}
		}
		std::int32_t value{};
		if (!ParseNumber(a_value, value)) {
			return false;
		}
		for (const auto& [name, member] : kBoolSettings) {
			if (name == a_key) {
				a_settings.*member = value != 0;
				return true;
			}
		}
		for (const auto& [name, member] : kKeySettings) {
			if (name == a_key) {
				if (value == 0 || value < kNoKey || value > kLastKey) {
					return false;
				}
				a_settings.*member = value;
				return true;
			}
		}
		if (a_key == "iCamera") {
			a_settings.camera = std::clamp(value, 0, 2);
			return true;
		}
		if (a_key == "iColor") {
			a_settings.color = std::clamp(value, 0, 4);
			return true;
		}
		if (a_key == "iFinisherWhen") {
			a_settings.finisherWhen = std::clamp(value, 0, 2);
			return true;
		}
		return false;
	}

	// Changes only what the file sets. Bad lines are skipped and reported in a_problems.
	inline void ReadSettings(std::istream& a_in, Settings& a_settings, std::vector<std::string>& a_problems)
	{
		std::string raw;
		bool        first = true;
		while (std::getline(a_in, raw)) {
			std::string_view line{ raw };
			// MCM Helper saves its file with a UTF-8 marker in front.
			if (std::exchange(first, false) && line.starts_with("\xEF\xBB\xBF")) {
				line.remove_prefix(3);
			}
			line = Trim(line.substr(0, line.find(';')));
			if (line.empty() || line.front() == '[') {
				continue;
			}
			const auto equals = line.find('=');
			if (equals == std::string_view::npos || !ApplySetting(a_settings, Trim(line.substr(0, equals)), Trim(line.substr(equals + 1)))) {
				a_problems.emplace_back(line);
			}
		}
	}

	// The whole screen is drawn in shades of one colour.
	struct Palette
	{
		int   base{};
		int   bright{};  // what is chosen
		int   mid{};     // what is still to come
		int   dim{};     // what is out of reach
		float cast{};    // how much the world is tinted, in percent

		bool operator==(const Palette&) const = default;
	};

	inline Palette PaletteFor(const Settings& a_settings)
	{
		if (a_settings.color == 1) {
			return { 0x14FF17, 0xC4FFC5, 0x10B813, 0x0B7A0D, 7.0f };  // the Fallout 4 HUD
		}
		std::array<float, 3> base{ 214.0f, 219.0f, 225.0f };
		if (a_settings.color == 2) {
			base = { 255.0f, 182.0f, 66.0f };
		} else if (a_settings.color == 3) {
			base = { 110.0f, 190.0f, 255.0f };
		} else if (a_settings.color == 4) {
			base = { a_settings.colorRed, a_settings.colorGreen, a_settings.colorBlue };
			// Black on black would leave nothing to see.
			const float strongest = std::max({ base[0], base[1], base[2] });
			for (auto& part : base) {
				part = strongest < 1.0f ? 120.0f : strongest < 120.0f ? part * 120.0f / strongest : part;
			}
		}
		const auto shade = [&](float a_times, float a_white) {
			int out = 0;
			for (const float part : base) {
				out = out << 8 | static_cast<int>(std::lround(std::clamp(part * a_times + (255.0f - part * a_times) * a_white, 0.0f, 255.0f)));
			}
			return out;
		};
		const bool grey = a_settings.color == 0;
		return { shade(1.0f, 0.0f), shade(1.0f, grey ? 1.0f : 0.76f), shade(0.75f, 0.0f), shade(0.5f, 0.0f), grey ? 3.0f : 6.0f };
	}

	inline std::string KeyName(std::int32_t a_key)
	{
		constexpr std::array<std::string_view, 16> pad{
			"D-pad up", "D-pad down", "D-pad left", "D-pad right", "Start", "Back", "LS", "RS",
			"LB", "RB", "A", "B", "X", "Y", "LT", "RT"
		};
		if (a_key >= kFirstPad && a_key <= kLastKey) {
			return std::string{ pad[static_cast<std::size_t>(a_key - kFirstPad)] };
		}
		switch (a_key) {
		case 256: return "LMB";
		case 257: return "RMB";
		case 258: return "MMB";
		case 57: return "Space";
		case 28: return "Enter";
		case 15: return "Tab";
		case 1: return "Esc";
		case 42: return "Shift";
		case 29: return "Ctrl";
		case 56: return "Alt";
		default: break;
		}
		constexpr std::string_view row1{ "1234567890" }, row2{ "QWERTYUIOP" }, row3{ "ASDFGHJKL" }, row4{ "ZXCVBNM" };
		const auto                 from = [a_key](std::string_view a_row, std::int32_t a_first) {
			const auto at = a_key - a_first;
			return at >= 0 && at < static_cast<std::int32_t>(a_row.size()) ? std::string(1, a_row[static_cast<std::size_t>(at)]) : std::string{};
		};
		for (const auto& name : { from(row1, 2), from(row2, 16), from(row3, 30), from(row4, 44) }) {
			if (!name.empty()) {
				return name;
			}
		}
		if (a_key >= 59 && a_key <= 68) {
			return "F" + std::to_string(a_key - 58);
		}
		return "Key " + std::to_string(a_key);
	}

	// ---- Odds and costs ----

	struct Shot
	{
		Weapon weapon{ Weapon::kNone };
		float  skill{ 0.0f };       // 0 to 100
		float  metres{ 0.0f };
		float  visibility{ 1.0f };  // 0 to 1
		bool   sprinting{ false };
	};

	// You strike from arm's length and can pay for only a few strikes, so a blade misses less than a bow.
	inline constexpr float kMeleeBonus = 20.0f;

	// Seconds that one strike with a held spell, such as Flames, lasts. Two make it worth about as much
	// damage for its magicka as Firebolt, and give a beginner three strikes.
	inline constexpr float kSprayTime = 2.0f;

	// Whole percent, because that is what the screen shows and what the roll uses.
	inline int HitChance(Limb a_limb, const Shot& a_shot, float a_max)
	{
		if (a_shot.visibility <= 0.0f || a_shot.weapon == Weapon::kNone) {
			return 0;
		}
		const bool  ranged = Info(a_shot.weapon).ranged;
		const float range = ranged ? 1.0f - 0.7f * std::clamp((a_shot.metres - 10.0f) / 50.0f, 0.0f, 1.0f) : 1.0f;
		const float chance = (Info(a_limb).baseChance + (ranged ? 0.0f : kMeleeBonus) + 0.4f * std::clamp(a_shot.skill, 0.0f, 100.0f)) * range *
		                     std::min(a_shot.visibility, 1.0f) * (a_shot.sprinting ? 0.8f : 1.0f);
		return static_cast<int>(std::lround(std::clamp(chance, 5.0f, a_max)));
	}

	// a_roll is a whole number from 0 to 99.
	constexpr bool RollHits(int a_chance, int a_roll) { return a_roll < a_chance; }

	// Percent of a weapon's damage that armor stops. Every worn piece counts a little, whatever its rating.
	inline float ArmorStops(float a_rating, float a_pieces, float a_perPoint, float a_most)
	{
		return std::clamp(a_rating * a_perPoint + a_pieces * 100.0f, 0.0f, std::max(a_most, 0.0f));
	}

	// What an enemy wears, as plain armor ratings. The shield is on the left arm.
	struct Worn
	{
		float head{ 0.0f };
		float torso{ 0.0f };
		float hands{ 0.0f };
		float feet{ 0.0f };
		float shield{ 0.0f };
	};

	// The game has one armor rating for the whole enemy. This gives every limb the part its own piece
	// earns: a full matching set protects everywhere as the game does, a missing helmet leaves the head
	// bare. a_natural is what does not come from clothing, such as thick skin; it protects everywhere.
	inline PerLimb<float> LimbArmor(float a_total, float a_natural, const Worn& a_worn)
	{
		PerLimb<float> out;
		out.fill(std::max(a_total, 0.0f));
		const float pieces = a_worn.head + a_worn.torso + a_worn.hands + a_worn.feet + a_worn.shield;
		if (pieces <= 0.0f || a_total <= 0.0f) {
			return out;
		}
		const float natural = std::clamp(a_natural, 0.0f, a_total);
		const float scale = (a_total - natural) / pieces;  // skill, perks and smithing
		// The usual share of each piece in a set without a shield: 15, 25, 10 and 10 of 60.
		const float head = a_worn.head / 0.25f;
		const float torso = a_worn.torso / 0.41667f;
		const float hands = a_worn.hands / 0.16667f;
		const float feet = a_worn.feet / 0.16667f;
		const float rest = a_worn.shield * 0.75f;
		out[Index(Limb::kHead)] = head + rest;
		out[Index(Limb::kTorso)] = torso + a_worn.shield;
		out[Index(Limb::kRightArm)] = hands + rest;
		out[Index(Limb::kLeftArm)] = hands + a_worn.shield * 2.0f;
		out[Index(Limb::kRightLeg)] = out[Index(Limb::kLeftLeg)] = feet + rest;
		for (auto& limb : out) {
			limb = natural + limb * scale;
		}
		return out;
	}

	// The share of a spell that gets through, with resistances in percent. Below 0 is a weakness.
	inline float SpellShare(float a_element, float a_magic)
	{
		return (1.0f - std::min(a_element, 100.0f) / 100.0f) * (1.0f - std::min(a_magic, 100.0f) / 100.0f);
	}

	// Only said when there is something to say.
	inline std::string ResistText(std::string_view a_what, float a_share)
	{
		const int percent = static_cast<int>(std::lround((1.0f - a_share) * 100.0f));
		return percent >= 100 ? T("Immune to {}", a_what) : percent > 0 ? T("Resists {} {}%", a_what, percent) : percent < 0 ? T("Weak to {} {}%", a_what, -percent) : std::string{};
	}

	// What the screen shows: the value of the piece itself, as in the inventory. The shield belongs to the
	// arm that holds it. Whoever wears nothing, such as an animal, has one value for the whole body.
	inline PerLimb<float> ShownArmor(float a_total, float a_natural, const Worn& a_worn)
	{
		PerLimb<float> out;
		out.fill(std::max(a_total, 0.0f));
		if (a_total <= 0.0f || a_worn.head + a_worn.torso + a_worn.hands + a_worn.feet + a_worn.shield <= 0.0f) {
			return out;
		}
		out[Index(Limb::kHead)] = a_worn.head;
		out[Index(Limb::kTorso)] = a_worn.torso;
		out[Index(Limb::kRightArm)] = a_worn.hands;
		out[Index(Limb::kLeftArm)] = a_worn.hands + a_worn.shield;
		out[Index(Limb::kRightLeg)] = out[Index(Limb::kLeftLeg)] = a_worn.feet;
		for (auto& limb : out) {
			limb += std::clamp(a_natural, 0.0f, a_total);
		}
		return out;
	}

	// The game already took off what armor stops everywhere; this changes it to what the limb's own armor stops.
	inline float ArmorCorrection(float a_stopsHere, float a_stopsOverall)
	{
		return (100.0f - std::clamp(a_stopsHere, 0.0f, 95.0f)) / (100.0f - std::clamp(a_stopsOverall, 0.0f, 95.0f));
	}

	constexpr bool IsBlunt(Weapon a_weapon) { return a_weapon == Weapon::kMace || a_weapon == Weapon::kWarhammer; }

	// Percent of the damage that armor stops, once maces and warhammers ignore their part of it.
	constexpr float StopsAgainst(float a_stops, Weapon a_weapon, float a_pierce)
	{
		return IsBlunt(a_weapon) ? a_stops * (1.0f - a_pierce / 100.0f) : a_stops;
	}

	// The same correction for maces and warhammers. a_share is the part of the damage the game let through.
	// More than its armor allows means that a perk or another mod ignores armor already. Ours then works
	// on what is left, so that every rank of a perk still helps and it never gets past no armor at all.
	inline float BluntCorrection(float a_stopsHere, float a_stopsOverall, float a_share, float a_pierce)
	{
		const float overall = std::clamp(a_stopsOverall, 0.0f, 95.0f);
		const float already = overall > 0.0f ? std::clamp(1.0f - (1.0f - a_share) * 100.0f / overall, 0.0f, 1.0f) : 0.0f;
		const float ignored = 1.0f - (1.0f - already) * (1.0f - std::clamp(a_pierce / 100.0f, 0.0f, 1.0f));
		return (100.0f - std::clamp(a_stopsHere, 0.0f, 95.0f) * (1.0f - ignored)) / (100.0f - overall * (1.0f - already));
	}

	// ---- Growing with skill ----

	// A beginner tires quickly: two or three strikes at first, a long queue for a master.
	inline float StrikeCost(Weapon a_weapon, float a_skill)
	{
		return Info(a_weapon).stamina * (1.4f - 0.6f * std::clamp((a_skill - 15.0f) / 85.0f, 0.0f, 1.0f));
	}

	// Percent of the critical meter per hit: 5 + 1.5 per point of Luck in Fallout 4, with skill 100 as Luck 10.
	inline float CriticalPerHit(float a_skill, float a_rate) { return (5.0f + 0.15f * std::clamp(a_skill, 0.0f, 100.0f)) * a_rate / 100.0f; }

	// How many criticals can be saved up.
	constexpr int StoredCriticals(float a_skill) { return 1 + (a_skill >= 50.0f); }

	// Percent chance that a kill gives all stamina back.
	constexpr int SecondWindChance(float a_skill) { return a_skill >= 90.0f ? 35 : a_skill >= 60.0f ? 25 : a_skill >= 30.0f ? 15 : 0; }

	// Every further strike at the same limb is easier than the one before.
	constexpr int FocusBonus(float a_skill) { return a_skill >= 80.0f ? 10 : a_skill >= 40.0f ? 5 : 0; }

	constexpr int FocusedChance(int a_chance, int a_bonus, std::size_t a_before, float a_max)
	{
		return a_chance <= 0 ? 0 : std::max(a_chance, std::min(a_chance + a_bonus * static_cast<int>(a_before), static_cast<int>(a_max)));
	}

	// ---- Camera ----

	struct Vector
	{
		float x{ 0.0f };
		float y{ 0.0f };
		float z{ 0.0f };
	};

	// Rows of the rotation for a camera looking along a_way: right, forward and up are its columns.
	inline std::optional<std::array<std::array<float, 3>, 3>> LookAxes(Vector a_way)
	{
		const float length = std::sqrt(a_way.x * a_way.x + a_way.y * a_way.y + a_way.z * a_way.z);
		const float flat = std::hypot(a_way.x, a_way.y);
		if (length < 0.001f || flat < 0.001f * length) {
			return std::nullopt;  // straight up or down has no right side
		}
		const Vector f{ a_way.x / length, a_way.y / length, a_way.z / length };
		const Vector r{ a_way.y / flat, -a_way.x / flat, 0.0f };
		const Vector u{ r.y * f.z - r.z * f.y, r.z * f.x - r.x * f.z, r.x * f.y - r.y * f.x };
		return std::array<std::array<float, 3>, 3>{ { { r.x, f.x, u.x }, { r.y, f.y, u.y }, { r.z, f.z, u.z } } };
	}

	// The same rotation as w, x, y, z.
	inline std::array<float, 4> ToQuaternion(const std::array<std::array<float, 3>, 3>& m)
	{
		const float trace = m[0][0] + m[1][1] + m[2][2];
		if (trace > 0.0f) {
			const float s = 2.0f * std::sqrt(trace + 1.0f);
			return { 0.25f * s, (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s };
		}
		const std::size_t    i = m[0][0] > m[1][1] && m[0][0] > m[2][2] ? 0 : m[1][1] > m[2][2] ? 1 : 2;
		const std::size_t    j = (i + 1) % 3, k = (i + 2) % 3;
		const float          s = 2.0f * std::sqrt(std::max(1e-6f, 1.0f + m[i][i] - m[j][j] - m[k][k]));
		std::array<float, 4> q{};
		q[0] = (m[k][j] - m[j][k]) / s;
		q[i + 1] = 0.25f * s;
		q[j + 1] = (m[j][i] + m[i][j]) / s;
		q[k + 1] = (m[k][i] + m[i][k]) / s;
		return q;
	}

	// ---- Speed ----

	// Each one's speed on top of the game speed.
	struct Pace
	{
		float you{ 1.0f };
		float target{ 1.0f };
		float others{ 1.0f };
	};

	enum class Moment
	{
		kChoosing,
		kSwing,   // stepping in and swinging
		kPair,    // an animation for two: both must keep the same time, or the blade misses the neck
		kDraw,    // turning, drawing and letting go
		kFlight,  // the arrow is on its way
		kAfter,   // what it did
		kImpact   // slow motion on a heavy hit
	};

	// The numbers are those in Fallout 4's own data: choosing runs at 0.04, its melee cameras use
	// you 1.4, target 0.7, world 0.7 and its shooting cameras you 1.5, target 0.1, world 0.75. Ours leaves
	// out your own extra speed: the owner wants all of VATS slow, your swing included.
	inline Pace PaceFor(Moment a_moment, float a_gameSpeed)
	{
		// The game speed itself should not go below 0.10, so the last bit is taken from the people.
		if (a_moment == Moment::kChoosing) {
			const float all = a_gameSpeed > 0.0f && a_gameSpeed <= 0.101f ? 0.4f : 1.0f;
			return { all, all, all };
		}
		switch (a_moment) {
		case Moment::kSwing:
			return { 1.0f, 0.7f, 1.0f };
		case Moment::kDraw:
			return { 1.0f, 0.1f, 1.0f };
		default:
			return {};
		}
	}

	// ---- Queue ----

	struct Strike
	{
		std::uint32_t target{ 0 };
		Limb          limb{ Limb::kTorso };
		bool          critical{ false };
		float         cost{ 0.0f };
		int           chance{ 100 };  // what the screen promised when it was queued
		bool          left{ false };  // which hand makes it
		int           pool{ 0 };      // what pays for it: stamina, magicka, the charge of a staff or scrolls
	};

	class Queue
	{
	public:
		static constexpr std::size_t kMax = 5;  // stamina is the limit early on, this is later

		enum class Add
		{
			kOk,
			kFull,
			kNoStamina
		};

		Add Push(const Strike& a_strike, float a_stamina)
		{
			if (strikes_.size() >= kMax) {
				return Add::kFull;
			}
			if (Reserved(a_strike.pool) + a_strike.cost > a_stamina + 0.01f) {
				return Add::kNoStamina;
			}
			strikes_.push_back(a_strike);
			return Add::kOk;
		}

		bool Pop()
		{
			if (strikes_.empty()) {
				return false;
			}
			strikes_.pop_back();
			return true;
		}

		std::optional<Strike> Take()
		{
			if (strikes_.empty()) {
				return std::nullopt;
			}
			const auto strike = strikes_.front();
			strikes_.erase(strikes_.begin());
			return strike;
		}

		// Turns the next waiting strike into the critical one.
		bool MakeNextCritical()
		{
			const auto next = std::ranges::find_if(strikes_, [](const Strike& s) { return !s.critical; });
			if (next == strikes_.end()) {
				return false;
			}
			next->critical = true;
			next->chance = 100;
			return true;
		}

		std::size_t DropTarget(std::uint32_t a_target)
		{
			return std::erase_if(strikes_, [a_target](const Strike& s) { return s.target == a_target; });
		}

		float Reserved(int a_pool = 0) const
		{
			float total = 0.0f;
			for (const auto& strike : strikes_) {
				total += strike.pool == a_pool ? strike.cost : 0.0f;
			}
			return total;
		}

		int Criticals() const { return static_cast<int>(std::ranges::count_if(strikes_, &Strike::critical)); }

		bool HasCritical() const
		{
			return std::ranges::any_of(strikes_, &Strike::critical);
		}

		std::size_t Count(std::uint32_t a_target, Limb a_limb) const
		{
			return static_cast<std::size_t>(std::ranges::count_if(strikes_, [&](const Strike& s) { return s.target == a_target && s.limb == a_limb; }));
		}

		void                       Clear() { strikes_.clear(); }
		std::size_t                Size() const { return strikes_.size(); }
		const std::vector<Strike>& Strikes() const { return strikes_; }

	private:
		std::vector<Strike> strikes_;
	};

	// ---- What a hit does ----

	struct Hit
	{
		Limb   limb{ Limb::kTorso };
		Weapon weapon{ Weapon::kNone };
		bool   critical{ false };
		float  damage{ 0.0f };     // after armor and difficulty
		float  health{ 0.0f };     // the enemy's health now
		float  maxHealth{ 0.0f };
		float  limbLeft{ 1.0f };   // 1 = unhurt, 0 = crippled
		bool   cutAllowed{ false };
		bool   essential{ false };
		bool   boss{ false };
	};

	struct CutRule
	{
		bool onKill{ false };
		bool onCritical{ false };
	};

	// Blunt weapons and spells never cut. The realistic setting also takes it from daggers, arrows and bolts.
	constexpr CutRule CutsWith(Weapon a_weapon, const Settings& a_settings)
	{
		const auto& info = Info(a_weapon);
		if (a_settings.realisticCuts && (a_weapon == Weapon::kDagger || info.ranged)) {
			return {};
		}
		return { info.cutsOnKill, info.cutsOnCritical };
	}

	struct Outcome
	{
		float bodyDamage{ 0.0f };
		float limbLeft{ 1.0f };
		bool  cripples{ false };
		bool  sever{ false };  // a critical that takes a crippled limb and the enemy's life
		bool  kills{ false };
		bool  cuts{ false };
	};

	// Whether a killing blow may take this limb off. A head may always go.
	constexpr bool MayGo(Limb a_limb, float a_left, const Settings& a_settings)
	{
		return a_limb == Limb::kHead || a_left < 1.0f || !a_settings.keepUnhurt;
	}

	inline Outcome Resolve(const Hit& a_hit, const Settings& a_settings)
	{
		const auto& limb = Info(a_hit.limb);
		const auto& weapon = Info(a_hit.weapon);
		const float damage = a_hit.damage * a_settings.damageDone * (a_hit.critical ? 2.0f : 1.0f);
		const bool  mayCut = a_hit.cutAllowed && a_settings.slicing && CanBeCut(a_hit.limb) && !a_hit.essential;

		const auto  cuts = CutsWith(a_hit.weapon, a_settings);

		Outcome out;
		out.bodyDamage = damage * (a_settings.damageMultipliers ? limb.damageToBody : 1.0f);
		out.limbLeft = a_hit.limbLeft;

		const float limbHealth = a_hit.maxHealth * limb.healthShare * a_settings.limbHealth;
		if (limbHealth > 0.0f && a_hit.limbLeft > 0.0f) {
			out.limbLeft = std::max(0.0f, a_hit.limbLeft - damage * weapon.limbDamage / limbHealth);
			out.cripples = out.limbLeft <= 0.0f;
		}

		const bool alreadyCrippled = limbHealth > 0.0f && a_hit.limbLeft <= 0.0f;
		if (a_hit.critical && alreadyCrippled && mayCut && a_settings.severStrikes && cuts.onCritical) {
			if (a_hit.boss) {
				out.bodyDamage *= 1.5f;  // bosses only take heavy damage
			} else {
				out.sever = true;
				out.bodyDamage = std::max(out.bodyDamage, a_hit.health + 1.0f);
			}
		}

		out.kills = !a_hit.essential && out.bodyDamage >= a_hit.health;
		const bool wasHurt = limbHealth <= 0.0f || MayGo(a_hit.limb, a_hit.limbLeft, a_settings);
		out.cuts = out.kills && mayCut && wasHurt && (cuts.onKill || (a_hit.critical && cuts.onCritical));
		return out;
	}

	// The enemy as it should be after some strikes that all hit.
	struct Outlook
	{
		float          health{ 0.0f };
		PerLimb<float> limbs{};
	};

	// Adds one strike and returns the damage it should do.
	inline float Expect(Outlook& a_outlook, Hit a_hit, const Settings& a_settings)
	{
		a_hit.health = a_outlook.health;
		a_hit.limbLeft = a_outlook.limbs[Index(a_hit.limb)];
		const auto  out = Resolve(a_hit, a_settings);
		const float damage = out.sever ? a_hit.health : out.bodyDamage;
		a_outlook.limbs[Index(a_hit.limb)] = out.limbLeft;
		a_outlook.health = std::max(0.0f, a_hit.health - damage);
		return damage;
	}

	// How crippled limbs weaken an enemy.
	struct Weakness
	{
		float moveSpeed{ 0.0f };    // points taken from 100
		float weaponDamage{ 1.0f };
		float attackSpeed{ 1.0f };
		bool  noBlock{ false };

		bool operator==(const Weakness&) const = default;
	};

	inline Weakness WeaknessFrom(const PerLimb<bool>& a_crippled, bool a_person = true)
	{
		Weakness   out;
		const auto lost = [&](Limb a_limb) { return a_crippled[Index(a_limb)]; };
		if (lost(Limb::kRightLeg) && lost(Limb::kLeftLeg)) {
			out.moveSpeed = 60.0f;
		} else if (lost(Limb::kRightLeg) || lost(Limb::kLeftLeg)) {
			out.moveSpeed = 40.0f;
		}
		if (lost(Limb::kRightArm)) {
			out.weaponDamage = 0.5f;
		}
		if (lost(Limb::kHead)) {
			out.attackSpeed = 0.75f;
		}
		out.noBlock = lost(Limb::kLeftArm);
		if (!a_person) {
			// Front legs, wings and claws: each is a quarter of the attack, and none holds a shield.
			out.weaponDamage = 1.0f - 0.25f * static_cast<float>(lost(Limb::kRightArm) + lost(Limb::kLeftArm));
			out.noBlock = false;
		}
		return out;
	}

	// ---- Choosing on screen ----

	struct Point
	{
		float x{ 0.0f };
		float y{ 0.0f };  // down is positive
	};

	// The next limb in the list that can be chosen, for keys that only go up and down.
	inline Limb StepLimb(const PerLimb<bool>& a_usable, Limb a_from, int a_step)
	{
		constexpr int count = static_cast<int>(kLimbCount);
		int           at = static_cast<int>(a_from);
		for (int i = 0; i < count && a_step != 0; ++i) {
			at = (at + (a_step > 0 ? 1 : count - 1)) % count;
			if (a_usable[static_cast<std::size_t>(at)]) {
				return static_cast<Limb>(at);
			}
		}
		return a_from;
	}

	// The limb you reach by pushing the mouse or stick in a direction. Null when there is none.
	inline std::optional<Limb> PickInDirection(const PerLimb<Point>& a_points, const PerLimb<bool>& a_usable, Limb a_from, Point a_push)
	{
		const float length = std::hypot(a_push.x, a_push.y);
		if (length <= 0.0f) {
			return std::nullopt;
		}
		const auto          origin = a_points[Index(a_from)];
		std::optional<Limb> best;
		float               bestScore = 0.0f;
		for (std::size_t i = 0; i < kLimbCount; ++i) {
			if (i == Index(a_from) || !a_usable[i]) {
				continue;
			}
			const float dx = a_points[i].x - origin.x;
			const float dy = a_points[i].y - origin.y;
			const float distance = std::hypot(dx, dy);
			if (distance < 1.0f) {
				continue;
			}
			const float straight = (dx * a_push.x + dy * a_push.y) / (distance * length);
			if (straight < 0.35f) {
				continue;
			}
			const float score = std::pow(straight, 4.0f) / distance;  // direction matters more than closeness
			if (score > bestScore) {
				bestScore = score;
				best = static_cast<Limb>(i);
			}
		}
		return best;
	}

	// Moves the labels off the body and apart from each other, however far away the enemy is.
	inline PerLimb<Point> LabelLayout(const PerLimb<Point>& a_limbs, float a_scale)
	{
		const auto torso = a_limbs[Index(Limb::kTorso)];
		const auto side = [&](Limb a_limb, Limb a_other) {
			// Facing us, the enemy's right is on our left.
			const float dx = a_limbs[Index(a_limb)].x - a_limbs[Index(a_other)].x;
			if (std::fabs(dx) > 1.0f) {
				return dx > 0.0f ? 1.0f : -1.0f;
			}
			return a_limb == Limb::kRightArm || a_limb == Limb::kRightLeg ? -1.0f : 1.0f;
		};
		PerLimb<Point> out;
		out[Index(Limb::kTorso)] = torso;
		out[Index(Limb::kHead)] = { torso.x, std::min(a_limbs[Index(Limb::kHead)].y - 45.0f * a_scale, torso.y - 80.0f * a_scale) };
		const auto place = [&](Limb a_limb, Limb a_other, float a_minX, float a_minY) {
			const auto& limb = a_limbs[Index(a_limb)];
			const float reach = std::max(std::fabs(limb.x - torso.x) + 70.0f * a_scale, a_minX * a_scale);
			out[Index(a_limb)] = { torso.x + side(a_limb, a_other) * reach, a_minY > 0.0f ? std::max(limb.y, torso.y + a_minY * a_scale) : torso.y };
		};
		place(Limb::kRightArm, Limb::kLeftArm, 170.0f, 0.0f);
		place(Limb::kLeftArm, Limb::kRightArm, 170.0f, 0.0f);
		place(Limb::kRightLeg, Limb::kLeftLeg, 110.0f, 80.0f);
		place(Limb::kLeftLeg, Limb::kRightLeg, 110.0f, 80.0f);
		return out;
	}

	// Moves the whole set of labels into the free part of the screen, keeping their pattern.
	inline PerLimb<Point> FitLabels(PerLimb<Point> a_labels, Point a_min, Point a_max)
	{
		const auto shift = [&](float Point::*a_axis) {
			float low = a_labels[0].*a_axis, high = low;
			for (const auto& label : a_labels) {
				low = std::min(low, label.*a_axis);
				high = std::max(high, label.*a_axis);
			}
			const float first = a_min.*a_axis, last = a_max.*a_axis;
			const float squeeze = high - low > last - first ? (last - first) / (high - low) : 1.0f;  // an enemy right in front of you
			const float start = squeeze < 1.0f ? first : std::clamp(low, first, last - (high - low));
			for (auto& label : a_labels) {
				label.*a_axis = start + (label.*a_axis - low) * squeeze;
			}
		};
		shift(&Point::x);
		shift(&Point::y);
		return a_labels;
	}

	// Lets the camera rest: it starts to turn when the target is well off, and stops once it is there.
	class Steady
	{
	public:
		// a_off is the angle to the target, in degrees.
		bool ShouldTurn(float a_off)
		{
			turning_ = turning_ ? a_off > 0.5f : a_off > 4.0f;
			return turning_;
		}
		void Start() { turning_ = true; }

	private:
		bool turning_{ false };
	};

	// ---- Time ownership ----

	constexpr bool Near(float a, float b) { return (a > b ? a - b : b - a) < 0.005f; }

	// Decides when we may change the game speed. We only take over from normal speed, and only
	// give back a speed that is still ours, so other slow motion mods are never overwritten.
	class TimeOwner
	{
	public:
		// The speed to set, or nothing when we must keep our hands off.
		std::optional<float> Take(float a_current, float a_speed)
		{
			Refresh(a_current);
			if (!owned_ && !Near(a_current, 1.0f)) {
				return std::nullopt;
			}
			owned_ = true;
			applied_ = a_speed;
			return a_speed;
		}

		std::optional<float> Release(float a_current)
		{
			Refresh(a_current);
			if (!std::exchange(owned_, false)) {
				return std::nullopt;
			}
			return 1.0f;
		}

		// Returns true when something else changed the speed and we just lost control of it.
		bool Refresh(float a_current)
		{
			if (owned_ && !Near(a_current, applied_)) {
				owned_ = false;
				return true;
			}
			return false;
		}

		bool Owned() const { return owned_; }

	private:
		bool  owned_{ false };
		float applied_{ 1.0f };
	};

	// ---- Checking a cut ----

	enum class CutResult
	{
		kRight,    // the chosen limb came off and nothing else did
		kWrong,    // some other limb came off
		kNothing,  // no limb came off
	};

	// a_cut[i] is true when limb i is missing. The head can be removed without its bone being
	// hidden, so for the head the framework's own "something was cut" flag also counts.
	constexpr CutResult Classify(Limb a_chosen, const PerLimb<bool>& a_cut, bool a_anythingCut)
	{
		for (std::size_t i = 0; i < kLimbCount; ++i) {
			if (i != Index(a_chosen) && a_cut[i]) {
				return CutResult::kWrong;
			}
		}
		if (a_cut[Index(a_chosen)]) {
			return CutResult::kRight;
		}
		if (!a_anythingCut) {
			return CutResult::kNothing;
		}
		return a_chosen == Limb::kHead ? CutResult::kRight : CutResult::kWrong;
	}
}
