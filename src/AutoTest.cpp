// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "AutoTest.h"

#include "Game.h"
#include "Input.h"
#include "KillMoves.h"
#include "LimbStore.h"
#include "SelfTest.h"
#include "Session.h"
#include "Slicing.h"

#include <thread>

namespace VATS::AutoTest
{
	namespace
	{
		using Core::Limb;

		// A flat, empty field in daylight that the makers of the game left behind: cell TestCWRiverwood.
		constexpr RE::FormID   kTestField = 0x0001B44A;  // CWTestHold
		constexpr RE::NiPoint3 kMiddle{ 7450.0f, 4600.0f, 10.0f };  // level all around; west of it is a hill
		constexpr RE::FormID kArrow = 0x0001397D;
		constexpr RE::FormID kSword = 0x000139B1;     // ebony, so the tougher ones feel it
		constexpr RE::FormID kBow = 0x000139AD;
		constexpr RE::FormID kChief = 0x0003DF09;
		constexpr RE::FormID kDragon = 0x0001CA03;

		enum class Kind
		{
			kFight,
			kMiss,      // every strike is made to miss: the enemy must not be hurt
			kSever,     // a critical on a crippled limb
			kFinisher,  // a killing blow outside VATS
			kDrop,      // a crippled arm lets go of its weapon
			kEffect,    // a spell that does no damage must take hold
			kNothing,   // a spell that this enemy is immune to: the strike must end properly
			kKillMove,  // the last strike must play one of the game's kill animations
			kNoKill,    // kills, and the game has no animation for it, so an ordinary strike must do it
			kImmortal,  // the strike would kill, but this one cannot die: no animation, and it lives
			kFirst,     // the first of the strikes kills with an animation, the others are dropped
			kSneakHit,  // from hiding; the game must count it as a sneak attack
			kKneel,     // the same with an enemy hurt so badly that it kneels
			kFriend,    // someone who is no enemy: VATS must not open
			kBeast,     // as a werewolf or Vampire Lord; the weapon is the race
			kArmor,     // its helmet is taken off: the head must be the weak spot
			kResist,    // the screen must name the resistance, and the spell must do the damage that follows from it
			kMenu,      // a menu opens while choosing: VATS must end, and must work again afterwards
			kStays,     // kills with a strike at an unhurt arm or leg, which must stay on
			kDies,      // kills with an ordinary strike
			kGoes,      // the same with one that was hurt before: it must come off
			kPierce,    // one strike against armor, which maces and warhammers partly ignore; "move" is a perk to have
			kFly,       // a dragon that may take off: the arrows must catch it
			kGone,      // it gets out of range after the strikes were chosen: VATS must give up at once
			kCuts       // the 20 cuts of SelfTest
		};

		enum class Pose
		{
			kFacing,
			kBehind,  // the player stands behind it, in the open
			kSneak,   // and sneaks
			kShield,  // facing, the player with a shield
			kLeftOnly // facing, the player with nothing in the right hand
		};

		struct Test
		{
			const char* name;
			RE::FormID  enemy;
			RE::FormID  weapon;
			int         limbs{ 6 };  // how many the enemy should have
			int         strikes{ 2 };
			Limb        first{ Limb::kHead };
			Kind        kind{ Kind::kFight };
			bool        still{ false };  // no mind of its own
			bool        again{ false };  // run this one; when none is marked, all are run
			bool        left{ false };   // with the left hand
			Pose        pose{ Pose::kFacing };
			const char* line{ "" };  // what the screen must say about resistances, or the menu to open
			RE::FormID  move{ 0 };   // this kill animation and no other
		};

		constexpr auto kAll = std::to_array<Test>({
			{ "Enemy drops its weapon", kChief, kSword, 6, 0, Limb::kRightArm, Kind::kDrop },
			{ "Critical takes an arm", 0x0003DE8A, kSword, 6, 1, Limb::kRightArm, Kind::kSever, false, false },
			{ "Critical takes a leg", 0x0003DE8A, kSword, 6, 1, Limb::kLeftLeg, Kind::kSever, false, false },
			{ "Critical takes a head", 0x0003DE8A, kSword, 6, 1, Limb::kHead, Kind::kSever, false, false },
			{ "Finisher moment", 0x0003DE8A, kSword, 6, 0, Limb::kLeftArm, Kind::kFinisher, false, false },
			{ "Sword kills, unhurt arm stays on", kChief, 0x00012EB7, 6, 1, Limb::kRightArm, Kind::kStays, false, false },
			{ "Battleaxe kills, unhurt leg stays on", kChief, 0x00013980, 6, 1, Limb::kRightLeg, Kind::kStays, false, false },
			{ "Sword kills, hurt arm comes off", kChief, 0x00012EB7, 6, 1, Limb::kRightArm, Kind::kGoes, false, false },
			{ "Sword against armor", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kPierce, false, false },
			{ "Warhammer against armor", kChief, 0x00013981, 6, 1, Limb::kTorso, Kind::kPierce, false, false },
			{ "Mace against armor", kChief, 0x00013982, 6, 1, Limb::kTorso, Kind::kPierce, false, false },
			{ "Mace, perk that ignores 25%", kChief, 0x00013982, 6, 1, Limb::kTorso, Kind::kPierce, false, false, false, Pose::kFacing, "", 0x0005F592 },
			{ "Mace, perk that ignores 75%", kChief, 0x00013982, 6, 1, Limb::kTorso, Kind::kPierce, false, false, false, Pose::kFacing, "", 0x000C1E93 },
			{ "Wolf", 0x00023ABE, kSword, 6, 2, Limb::kHead, Kind::kFight, false, false },
			{ "Skeever", 0x00023AB7, kSword },
			{ "Mudcrab", 0x000E4010, kSword, 5, 2, Limb::kRightArm },
			{ "Frostbite spider", 0x00023AAA, kSword },
			{ "Chaurus", 0x000A5600, kSword },
			{ "Bear", 0x00023A8A, kSword },
			{ "Sabre cat", 0x00023AB5, kSword },
			{ "Troll", 0x00023ABA, kSword, 6, 2, Limb::kHead, Kind::kFight, false, false },
			{ "Giant", 0x00023AAE, kSword, 6, 2, Limb::kRightLeg, Kind::kFight, false, false },
			{ "Mammoth", 0x00023AB4, kSword, 6, 2, Limb::kRightLeg, Kind::kFight, false },
			{ "Horker", 0x00023AB1, kSword },
			{ "Draugr", 0x0005593B, kSword, 6, 2, Limb::kHead, Kind::kFight, false, false },
			{ "Falmer", 0x00052382, kSword },
			{ "Hagraven", 0x00023AB0, kSword },
			{ "Spriggan", 0x00023AB9, kSword },
			{ "Werewolf", 0x00023ABC, kSword },
			{ "Dragon priest", 0x00023A93, kBow, 6, 2, Limb::kHead, Kind::kFight, false },
			{ "Flame atronach", 0x00023AA6, kSword },
			{ "Frost atronach", 0x00023AA7, kSword },
			{ "Storm atronach", 0x00023AA8, kSword },
			{ "Ice wraith", 0x00023AB3, kSword, 2 },
			{ "Dwarven spider", 0x0010EC86, kSword },
			{ "Dwarven sphere", 0x0010EC89, kSword },
			{ "Dwarven centurion", 0x0010F9B9, kSword, 6, 2, Limb::kRightLeg },
			{ "Dragon, with a bow", kDragon, kBow, 6, 2, Limb::kRightArm, Kind::kFight, true },
			{ "Dragon that may fly off, with a bow", kDragon, kBow, 6, 2, Limb::kHead, Kind::kFly, false, true },
			{ "Dragon out of range", kDragon, kBow, 6, 2, Limb::kHead, Kind::kGone, true, true },
			{ "Dragon, with a sword", kDragon, kSword, 6, 2, Limb::kRightArm, Kind::kFight, false, false },
			{ "Twenty cuts", 0, 0, 0, 0, Limb::kHead, Kind::kCuts },
			{ "Sword on a bandit chief", kChief, 0x00012EB7, 6, 3, Limb::kRightArm },
			{ "War axe", kChief, 0x00013790, 6, 2, Limb::kLeftArm, Kind::kFight, false, false },
			{ "Dagger", kChief, 0x0001397E, 6, 2, Limb::kHead, Kind::kFight, false, false },
			{ "Mace", kChief, 0x00013982, 6, 2, Limb::kRightLeg, Kind::kFight, false, false },
			{ "Greatsword", kChief, 0x0001359D, 6, 2, Limb::kLeftLeg, Kind::kFight, false, false },
			{ "Battleaxe", kChief, 0x00013980, 6, 2, Limb::kTorso, Kind::kFight, false, false },
			{ "Warhammer", kChief, 0x00013981, 6, 2, Limb::kRightArm, Kind::kFight, false, false },
			{ "Bow", kChief, 0x00013985, 6, 3, Limb::kHead, Kind::kFight, false, true },
			{ "Crossbow", kChief, 0x02000801, 6, 2, Limb::kHead, Kind::kFight, false },
			{ "Firebolt", kChief, 0x00012FD0, 6, 2, Limb::kHead, Kind::kFight, false, false },
			{ "Ice Spike", kChief, 0x0002B96C, 6, 2, Limb::kRightLeg, Kind::kFight, false },
			{ "Lightning Bolt", kChief, 0x0002DD29, 6, 2, Limb::kLeftArm, Kind::kFight, false, false },
			{ "Misses with a spell", kChief, 0x00012FD0, 6, 2, Limb::kHead, Kind::kMiss, false },
			{ "Flames", kChief, 0x00012FCD, 6, 2, Limb::kHead, Kind::kFight, false },
			{ "Frostbite", kChief, 0x0002B96B, 6, 2, Limb::kRightLeg, Kind::kFight, false },
			{ "Sparks", kChief, 0x0002DD2A, 6, 2, Limb::kLeftArm, Kind::kFight, false },
			{ "Misses with Flames", kChief, 0x00012FCD, 6, 2, Limb::kTorso, Kind::kMiss, false },
			{ "Fireball", kChief, 0x0001C789, 6, 2, Limb::kTorso, Kind::kFight, false },
			{ "Chain Lightning", kChief, 0x00045F9D, 6, 2, Limb::kHead, Kind::kFight, false },
			{ "Lightning Storm", kChief, 0x0007E8E5, 6, 1, Limb::kTorso, Kind::kFight, false },
			{ "Vampire's Bane", 0x0005593B, 0x020038B6, 6, 2, Limb::kHead, Kind::kFight, false },
			{ "Left-hand sword", kChief, kSword, 6, 2, Limb::kRightArm, Kind::kFight, false, false, true },
			{ "Fists", kChief, 0, 6, 3, Limb::kHead, Kind::kFight, false, false },
			{ "Left-hand Firebolt", kChief, 0x00012FD0, 6, 2, Limb::kHead, Kind::kFight, false, false, true },
			{ "Staff of Firebolts", kChief, 0x0004C6CA, 6, 2, Limb::kHead, Kind::kFight, false },
			{ "Staff of Flames", kChief, 0x0004DEE0, 6, 2, Limb::kLeftArm, Kind::kFight, false },
			{ "Scroll of Firebolt", kChief, 0x00096598, 6, 2, Limb::kTorso, Kind::kFight, false },
			{ "Paralyze", kChief, 0x0005AD5F, 6, 1, Limb::kTorso, Kind::kEffect, false },
			{ "Calm", 0x00023ABE, 0x0004DEE9, 6, 1, Limb::kTorso, Kind::kEffect, false },
			{ "Soul Trap", kChief, 0x0004DBA4, 6, 1, Limb::kTorso, Kind::kEffect, false },
			{ "Ice Storm", kChief, 0x00045F9C, 6, 2, Limb::kTorso, Kind::kFight, false },
			{ "Weak to fire, frost troll", 0x00023ABB, 0x00012FD0, 6, 1, Limb::kTorso, Kind::kResist, false, false, false, Pose::kFacing, "Weak to Fire 50%" },
			{ "Resists frost, frost troll", 0x00023ABB, 0x0002B96C, 6, 1, Limb::kTorso, Kind::kResist, false, false, false, Pose::kFacing, "Resists Frost 33%" },
			{ "Immune to fire, flame atronach", 0x00023AA6, 0x00012FD0, 6, 1, Limb::kTorso, Kind::kResist, false, false, false, Pose::kFacing, "Immune to Fire" },
			{ "Resists fire and magic, bandit", 0x0003DE8A, 0x00012FD0, 6, 1, Limb::kTorso, Kind::kResist, false, false, false, Pose::kFacing, "Resists Fire 75%" },
			{ "Armor on each limb", kChief, kSword, 6, 2, Limb::kHead, Kind::kArmor, true },
			{ "Banish Daedra", 0x00023AA6, 0x0006D22C, 6, 1, Limb::kTorso, Kind::kNothing, false },
			{ "Heal Other on the undead", 0x0005593B, 0x00012FD2, 6, 1, Limb::kTorso, Kind::kNothing, false },
			{ "Hunting a deer", 0x000CF89D, kSword, 6, 1, Limb::kTorso, Kind::kFight, true },
			{ "A friend is left alone", 0x00013BAB, kSword, 6, 0, Limb::kTorso, Kind::kFriend, true },
			{ "Standing, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, dagger", kChief, 0x0001397E, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, war axe", kChief, 0x00013790, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, mace", kChief, 0x00013982, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, greatsword", kChief, 0x0001359D, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, battleaxe", kChief, 0x00013980, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, warhammer", kChief, 0x00013981, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, fists", kChief, 0, 6, 1, Limb::kTorso, Kind::kKillMove, false, false },
			{ "Standing, two weapons", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, true },
			{ "Standing, beheading, sword", kChief, 0x00012EB7, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Standing, beheading, greatsword", kChief, 0x0001359D, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Kneeling, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, dagger", kChief, 0x0001397E, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, war axe", kChief, 0x00013790, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, mace", kChief, 0x00013982, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, greatsword", kChief, 0x0001359D, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, battleaxe", kChief, 0x00013980, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, warhammer", kChief, 0x00013981, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, fists", kChief, 0, 6, 1, Limb::kTorso, Kind::kKneel, false, false },
			{ "Kneeling, two weapons", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKneel, false, false, true },
			{ "Kneeling, beheading, sword", kChief, 0x00012EB7, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Kneeling, beheading, greatsword", kChief, 0x0001359D, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Standing, head, dagger", kChief, 0x0001397E, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Standing, beheading, war axe", kChief, 0x00013790, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Standing, beheading, battleaxe", kChief, 0x00013980, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Standing, beheading, two weapons", kChief, 0x00012EB7, 6, 1, Limb::kHead, Kind::kKillMove, false, false, true },
			{ "Standing, head, mace", kChief, 0x00013982, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Standing, head, warhammer", kChief, 0x00013981, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Standing, head, fists", kChief, 0, 6, 1, Limb::kHead, Kind::kKillMove, false, false },
			{ "Kneeling, head, dagger", kChief, 0x0001397E, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Kneeling, beheading, war axe", kChief, 0x00013790, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Kneeling, beheading, battleaxe", kChief, 0x00013980, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Kneeling, head, mace", kChief, 0x00013982, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Kneeling, head, warhammer", kChief, 0x00013981, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Kneeling, head, fists", kChief, 0, 6, 1, Limb::kHead, Kind::kKneel, false, false },
			{ "Ordinary kill, bow", kChief, 0x00013985, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, crossbow", kChief, 0x02000801, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, Firebolt", kChief, 0x00012FD0, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, Ice Spike", kChief, 0x0002B96C, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, Lightning Bolt", kChief, 0x0002DD29, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, Flames", kChief, 0x00012FCD, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, staff", kChief, 0x0004C6CA, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Ordinary kill, scroll", kChief, 0x00096598, 6, 1, Limb::kTorso, Kind::kNoKill, false, false },
			{ "Kill animation A, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x00050DA6 },
			{ "Kill animation B, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x0005169F },
			{ "Kill animation C, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x0002FF92 },
			{ "Kill animation D, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x0005474A },
			{ "Kill animation F, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x00055706 },
			{ "Kill animation G, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x00055707 },
			{ "Kill animation H, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x00055708 },
			{ "Kill animation I, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x00055709 },
			{ "Kill animation J, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x00108A45 },
			{ "Kill animation K, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x0005570B },
			{ "Kill animation L, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x0005570C },
			{ "Kill animation M, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x0005570D },
			{ "Standing, beheading, battleaxe, right name", kChief, 0x00013980, 6, 1, Limb::kHead, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x000E519C },
			{ "Draugr, third animation", 0x0005593B, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing, "", 0x000BDA9F },
			{ "Ordinary kill, spriggan", 0x00023AB9, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kNoKill, false, false, false, Pose::kFacing, "", 0x00000000 },
			{ "Kill animation, wolf", 0x00023ABE, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, death hound", 0x02008D76, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, bear", 0x00023A8A, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, sabre cat", 0x00023AB5, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, troll", 0x00023ABA, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, giant", 0x00023AAE, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, spider", 0x00023AAA, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, large spider", 0x00041FB4, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, draugr", 0x0005593B, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, Falmer", 0x00052382, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, hagraven", 0x00023AB0, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, spriggan", 0x00023AB9, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, Dwarven centurion", 0x0010F9B9, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, dragon", kDragon, 0x00012EB7, 0, 1, Limb::kRightArm, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, gargoyle", 0x0200A2CC, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, chaurus hunter", 0x02005204, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, Dwarven ballista", 0x04033251, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, lurker", 0x0401B640, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, boar", 0x0402403B, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, ash hopper", 0x0401B657, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Kill animation, riekling", 0x0403CBA3, 0x00012EB7, 0, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Werewolf kill", kChief, 0x000CDD84, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Vampire Lord kill", kChief, 0x0200283A, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kFacing },
			{ "Vampire Lord kill, from behind", kChief, 0x0200283A, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kBehind },
			{ "Sword and shield", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kShield },
			{ "Mace and shield", kChief, 0x00013982, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kShield },
			{ "From behind, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kBehind },
			{ "From behind, greatsword", kChief, 0x0001359D, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kBehind },
			{ "From behind, warhammer", kChief, 0x00013981, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kBehind },
			{ "From behind, fists", kChief, 0, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kBehind },
			{ "Sneak kill, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kSneak },
			{ "Sneak kill, dagger", kChief, 0x0001397E, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kSneak },
			{ "Sneak kill, fists", kChief, 0, 6, 1, Limb::kTorso, Kind::kKillMove, false, false, false, Pose::kSneak },
			{ "Sneak ordinary kill, war axe", kChief, 0x00013790, 6, 1, Limb::kTorso, Kind::kNoKill, false, false, false, Pose::kSneak },
			{ "Sneak ordinary kill, bow", kChief, 0x00013985, 6, 1, Limb::kTorso, Kind::kNoKill, false, false, false, Pose::kSneak },
			{ "Sneak ordinary kill, crossbow", kChief, 0x02000801, 6, 1, Limb::kTorso, Kind::kNoKill, false, false, false, Pose::kSneak },
			{ "Sneak ordinary kill, Firebolt", kChief, 0x00012FD0, 6, 1, Limb::kTorso, Kind::kNoKill, false, false, false, Pose::kSneak },
			{ "Sneak attack damage, sword", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kSneakHit, false, false, false, Pose::kSneak },
			{ "Sneak attack damage, greatsword", kChief, 0x0001359D, 6, 1, Limb::kTorso, Kind::kSneakHit, false, false, false, Pose::kSneak },
			{ "Sneak attack damage, bow", kChief, 0x00013985, 6, 1, Limb::kTorso, Kind::kSneakHit, false, false, false, Pose::kSneak },
			{ "Sneak attack damage, crossbow", kChief, 0x02000801, 6, 1, Limb::kTorso, Kind::kSneakHit, false, false, false, Pose::kSneak },
			{ "Left hand only", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kDies, false, false, true, Pose::kLeftOnly },
			{ "An enemy that cannot die", kChief, 0x00012EB7, 6, 1, Limb::kTorso, Kind::kImmortal, false, false, false, Pose::kFacing },
			{ "First of three strikes kills", kChief, 0x00012EB7, 6, 3, Limb::kTorso, Kind::kFirst, false, false, false, Pose::kFacing },
			{ "Werewolf claws", kChief, 0x000CDD84, 6, 3, Limb::kHead, Kind::kBeast, false, false },
			{ "Vampire Lord claws", kChief, 0x0200283A, 6, 3, Limb::kRightArm, Kind::kBeast, false, false },
			{ "Inventory opens during VATS", kChief, kSword, 6, 1, Limb::kTorso, Kind::kMenu, false, false, false, Pose::kFacing, "InventoryMenu" },
			{ "Pause menu opens during VATS", kChief, kSword, 6, 1, Limb::kTorso, Kind::kMenu, false, false, false, Pose::kFacing, "Journal Menu" },
			{ "Misses with a sword", kChief, 0x00012EB7, 6, 2, Limb::kHead, Kind::kMiss, false, false },
			{ "Misses with a bow", kChief, 0x00013985, 6, 2, Limb::kHead, Kind::kMiss, false, true },
		});

		enum class Step
		{
			kPrepare,
			kArrive,
			kEnter,
			kChoose,
			kMenu,
			kPlay,
			kKill,
			kDropped,
			kFinish,
			kAfter,
			kCuts
		};

		bool                     running = false;
		bool                     madeImmortal = false;
		std::size_t              at = 0;
		std::size_t              passed = 0;
		Step                     step{};
		float                    time = 0.0f;
		float                    since = 0.0f;  // the last key press
		bool                     cutShot = false;
		float                    sinceCut = -1.0f;
		float                    placeAt = 0.0f;  // how far off the enemy must still be put
		int                      added = 0;
		int                      blocks = 0;
		bool                     noticed = false;
		bool                     repeated = false;  // this test already had its second chance
		bool                     stripped = false;  // the hands have been emptied
		bool                     shot = false;
		bool                     menuDone = false;
		float                    healthBefore = 0.0f;
		RE::ActorHandle          enemy;
		std::string              logCopy;
		std::vector<std::pair<RE::ActorHandle, float>> leaving;  // and the seconds until they go
		std::string              text;
		std::vector<std::string> wrong;
		std::vector<std::string> failed;

		RE::TESRace* ownRace = nullptr;  // the player's, while they are a beast

		std::vector<Test> tests;  // the ones of this run

		const Test& Now() { return tests[at]; }

		void Go(Step a_step)
		{
			step = a_step;
			time = since = 0.0f;
		}

		void Wrong(std::string a_what)
		{
			SKSE::log::warn("TEST   {}: {}", Now().name, a_what);
			wrong.push_back(std::move(a_what));
		}

		void Photo(const char* a_what)
		{
			auto* menus = RE::MenuControls::GetSingleton();
			if (menus && menus->screenshotHandler) {
				menus->screenshotHandler->screenshotQueued = true;
				SKSE::log::info("TEST   screenshot: {}, {}", Now().name, a_what);
			}
		}

		void Command(const char* a_text)
		{
			auto* factory = RE::IFormFactory::GetConcreteFormFactoryByType<RE::Script>();
			if (auto* script = factory ? factory->Create() : nullptr) {
				script->SetCommand(a_text);
				script->CompileAndRun(RE::PlayerCharacter::GetSingleton());
				delete script;
			}
		}

		// Taking an enemy away while the game is still moving it crashes. So it is frozen first, taken
		// away a moment later, and never deleted: this world is thrown away anyway.
		void Remove()
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			for (const RE::FormID id : { 0x0005F592, 0x000C1E93 }) {
				if (auto* perk = Now().kind == Kind::kPierce ? RE::TESForm::LookupByID<RE::BGSPerk>(id) : nullptr; perk && player->HasPerk(perk)) {
					player->RemovePerk(perk);
				}
			}
			if (const auto actor = enemy.get()) {
				if (auto* base = Now().kind == Kind::kImmortal ? actor->GetActorBase() : nullptr) {
					base->actorData.actorBaseFlags.reset(RE::ACTOR_BASE_DATA::Flag::kEssential);
				}
				actor->StopCombat();
				actor->EnableAI(false);
				leaving.push_back({ enemy, 1.0f });
			}
			enemy = {};
		}

		void SendAway(float a_delta)
		{
			for (auto& [handle, left] : leaving) {
				left -= a_delta;
				if (const auto actor = left <= 0.0f ? handle.get() : nullptr) {
					actor->Disable();
				}
			}
			std::erase_if(leaving, [](const auto& a_one) { return a_one.second <= 0.0f; });
		}

		// Kept on disk, so that after a crash the next run goes on with the test after it.
		std::filesystem::path Notes(const char* a_name)
		{
			const auto folder = SKSE::log::log_directory();
			return folder ? *folder / a_name : std::filesystem::path(a_name);
		}

		void Record(const std::string& a_line)
		{
			SKSE::log::info("{}", a_line);
			std::ofstream(Notes("SkyVATS-tests.txt"), std::ios::app) << a_line << '\n';
		}

		void Remember(std::size_t a_at) { std::ofstream(Notes("SkyVATS-test-at.txt")) << a_at; }

		void Forget()
		{
			std::error_code ignored;
			std::filesystem::remove(Notes("SkyVATS-test-at.txt"), ignored);
		}

		RE::NiPoint3 InFront(float a_distance)
		{
			const auto* player = RE::PlayerCharacter::GetSingleton();
			const float yaw = player->data.angle.z;
			return player->GetPosition() + RE::NiPoint3{ std::sin(yaw) * a_distance, std::cos(yaw) * a_distance, 5.0f };
		}

		bool Crossbow() { return Now().weapon == 0x02000801; }
		// A spell, a scroll or what a staff shoots.
		RE::MagicItem* Magic()
		{
			auto* form = RE::TESForm::LookupByID(Now().weapon);
			if (auto* weapon = form ? form->As<RE::TESObjectWEAP>() : nullptr) {
				return weapon->IsStaff() ? weapon->formEnchanting : nullptr;
			}
			if (auto* scroll = form ? form->As<RE::ScrollItem>() : nullptr) {
				return scroll;
			}
			return form ? form->As<RE::SpellItem>() : nullptr;
		}
		bool Spell() { return Magic() != nullptr; }
		bool Beast() { return Now().weapon == 0x000CDD84 || Now().weapon == 0x0200283A; }
		bool Blunt() { return Now().weapon == 0x00013982 || Now().weapon == 0x00013981 || Now().weapon == 0 || Now().weapon == 0x0001397E; }  // a dagger only cuts with a critical
		bool Unaware() { return Now().pose == Pose::kBehind || Now().pose == Pose::kSneak; }
		bool KillTest() { return Now().kind == Kind::kKillMove || Now().kind == Kind::kKneel || Now().kind == Kind::kFirst; }
		bool Spray() { return Game::IsSpray(Magic()); }
		// Anything that is shot from a distance.
		bool Bow() { return Now().weapon == kBow || Now().weapon == 0x00013985 || Crossbow() || Spell(); }

		void BackToSpot()
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			// Each test a few steps further, away from what the last ones left on the ground.
			player->SetPosition(kMiddle + RE::NiPoint3{ (static_cast<float>(at % 5) - 2.0f) * 200.0f, (static_cast<float>(at / 5 % 5) - 2.0f) * 200.0f, 0.0f }, true);
			player->SetHeading(0.0f);
			player->SetLooking(0.0f);
		}

		// Each start of the game empties the log, so keep one for each run.
		void KeepLog()
		{
			std::error_code ignored;
			spdlog::default_logger()->flush();
			std::filesystem::copy_file(Notes("SkyVATS.log"), Notes(logCopy.c_str()), std::filesystem::copy_options::overwrite_existing, ignored);
		}

		void ChangeBack()
		{
			if (ownRace) {
				RE::PlayerCharacter::GetSingleton()->SwitchRace(ownRace, true);
				ownRace = nullptr;
			}
		}

		// Empties both hands, and makes a beast of the player for the tests that want one.
		void Strip()
		{
			stripped = true;
			auto* player = RE::PlayerCharacter::GetSingleton();
			for (const bool left : { false, true }) {
				auto* held = player->GetEquippedObject(left);
				if (auto* weapon = held ? held->As<RE::TESObjectWEAP>() : nullptr) {
					RE::ActorEquipManager::GetSingleton()->UnequipObject(player, weapon, nullptr, 1, RE::TESForm::LookupByID<RE::BGSEquipSlot>(left ? 0x13F43 : 0x13F42), false, true, false, true);
				}
			}
			if (Beast()) {
				if (auto* race = RE::TESForm::LookupByID<RE::TESRace>(Now().weapon)) {
					ownRace = player->GetRace();
					player->SwitchRace(race, true);
				}
			}
		}

		void Prepare()
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			const bool beast = Beast();
			ChangeBack();
			auto* values = player->AsActorValueOwner();
			auto* equip = RE::ActorEquipManager::GetSingleton();
			for (const auto skill : { RE::ActorValue::kOneHanded, RE::ActorValue::kTwoHanded, RE::ActorValue::kArchery, RE::ActorValue::kDestruction, RE::ActorValue::kIllusion, RE::ActorValue::kAlteration, RE::ActorValue::kConjuration }) {
				values->SetActorValue(skill, 50.0f);
			}
			values->SetActorValue(RE::ActorValue::kStamina, 400.0f);
			values->RestoreActorValue(RE::ActorValue::kStamina, 1000.0f);
			values->SetActorValue(RE::ActorValue::kMagicka, 2000.0f);
			values->RestoreActorValue(RE::ActorValue::kMagicka, 3000.0f);
			values->RestoreActorValue(RE::ActorValue::kHealth, 1000.0f);
			auto* weapon = RE::TESForm::LookupByID<RE::TESBoundObject>(Now().weapon);
			auto* arrows = RE::TESForm::LookupByID<RE::TESBoundObject>(Crossbow() ? 0x02000BB3 : kArrow);
			const auto* rightSlot = RE::TESForm::LookupByID<RE::BGSEquipSlot>(0x13F42);
			const auto* leftSlot = RE::TESForm::LookupByID<RE::BGSEquipSlot>(0x13F43);
			const bool  fists = Now().weapon == 0 || beast;
			stripped = !fists;
			if (fists && equip) {
				// Arms first, which push out any spell; Strip then takes them away again.
				for (const bool left : { false, true }) {
					if (auto* arm = RE::TESForm::LookupByID<RE::TESBoundObject>(left ? 0x00013790 : kSword)) {
						player->AddObjectToContainer(arm, nullptr, 1, nullptr);
						equip->EquipObject(player, arm, nullptr, 1, left ? leftSlot : rightSlot, true, false, false);
					}
				}
			} else if ((!weapon && !Spell()) || !equip) {
				Wrong("the weapon does not exist");
				return;
			}
			if (weapon && !weapon->Is(RE::FormType::Spell)) {
				player->AddObjectToContainer(weapon, nullptr, weapon->Is(RE::FormType::Scroll) ? 5 : 1, nullptr);
			}
			if (Now().left && !Spell()) {
				// Something else in the right hand, so that VATS has to change hands.
				if (auto* axe = RE::TESForm::LookupByID<RE::TESBoundObject>(0x00013790)) {
					player->AddObjectToContainer(axe, nullptr, 1, nullptr);
					equip->EquipObject(player, axe, nullptr, 1, rightSlot, true, false, false);
				}
			}
			if (Bow() && !Spell() && arrows) {
				player->AddObjectToContainer(arrows, nullptr, 50, nullptr);
				equip->EquipObject(player, arrows, nullptr, 50, nullptr, true, false, false);
			}
			if (auto* spell = RE::TESForm::LookupByID<RE::SpellItem>(Now().weapon)) {
				player->AddSpell(spell);
				// The right hand, or both for the greatest spells.
				const auto* slot = spell->GetEquipSlot();
				equip->EquipSpell(player, spell, slot && slot->GetFormID() == 0x13F45 ? slot : Now().left ? leftSlot : rightSlot);
			} else if (!fists) {
				const bool aimedMagic = Spell();
				equip->EquipObject(player, weapon, nullptr, 1, Now().left ? leftSlot : aimedMagic ? rightSlot : nullptr, true, false, false);
			}
			if (Now().pose == Pose::kShield) {
				if (auto* shield = RE::TESForm::LookupByID<RE::TESBoundObject>(0x00012EB6)) {
					player->AddObjectToContainer(shield, nullptr, 1, nullptr);
					equip->EquipObject(player, shield, nullptr, 1, nullptr, true, false, false);
				}
			}
			if (Now().pose == Pose::kLeftOnly) {
				if (auto* axe = RE::TESForm::LookupByID<RE::TESBoundObject>(0x00013790)) {
					equip->UnequipObject(player, axe, nullptr, 1, rightSlot, false, true, false, true);
				}
			}
			const bool sneak = Now().pose == Pose::kSneak;
			values->SetActorValue(RE::ActorValue::kSneak, sneak ? 100.0f : 50.0f);
			if (player->IsSneaking() != sneak) {
				player->AsActorState()->actorState1.sneaking = sneak;
				player->NotifyAnimationGraph(sneak ? "SneakStart" : "SneakStop");
			}
			player->DrawWeaponMagicHands(true);
			player->SetLooking(0.0f);
			// Every test starts in first person, and must end there.
			if (auto* camera = RE::PlayerCamera::GetSingleton(); camera && beast) {
				camera->ForceThirdPerson();  // beasts have no other view
			} else if (camera && !camera->IsInFirstPerson()) {
				camera->ForceFirstPerson();
			}
		}

		void Bring()
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			auto* base = RE::TESForm::LookupByID<RE::TESNPC>(Now().enemy);
			const auto ref = base ? player->PlaceObjectAtMe(base, false) : nullptr;
			auto*      actor = ref ? ref->As<RE::Actor>() : nullptr;
			if (!actor) {
				Wrong("the enemy could not be brought in");
				return;
			}
			// The head of a dragon is 400 in front of its middle.
			const bool dragon = Now().enemy == kDragon;
			const float away = Spray() ? 400.0f : Bow() ? (dragon ? 1100.0f : 700.0f) : dragon ? 520.0f : Now().pose == Pose::kSneak ? 320.0f : 260.0f;
			actor->SetPosition(InFront(away), true);
			actor->SetHeading(player->data.angle.z + (Unaware() ? 0.0f : 3.1415927f));
			placeAt = away;
			if (std::string_view(Now().line) == "Resists Fire 75%") {
				// Half against fire, and half of the rest against all magic.
				actor->AsActorValueOwner()->SetActorValue(RE::ActorValue::kResistFire, 50.0f);
				actor->AsActorValueOwner()->SetActorValue(RE::ActorValue::kResistMagic, 50.0f);
			}
			enemy = actor->GetHandle();
		}

		void Finish()
		{
			Session::Rig(std::nullopt);
			// A live enemy may block, and then its armor cannot be measured: up to three more tries.
			if (!wrong.empty() && blocks < 3 && ((Now().kind == Kind::kPierce && Session::LastRound().blocked) || noticed)) {
				++blocks;
				SKSE::log::info("TEST   {}: it {}, once more", Now().name, noticed ? "noticed the player" : "blocked");
				noticed = false;
				wrong.clear();
				Remove();
				Go(Step::kPrepare);
				return;
			}
			blocks = 0;
			noticed = false;
			if (!wrong.empty() && Session::LastRound().reason == "a menu opened" && !std::exchange(repeated, true)) {
				SKSE::log::info("TEST   {}: a menu got in the way, once more", Now().name);
				wrong.clear();
				Remove();
				Go(Step::kPrepare);
				return;
			}
			repeated = false;
			passed += wrong.empty() ? 1 : 0;
			if (wrong.empty()) {
				Record(std::format("TEST PASS {}/{} {}", at + 1, tests.size(), Now().name));
			} else {
				std::string all;
				for (const auto& what : wrong) {
					all += (all.empty() ? "" : "; ") + what;
				}
				Record(std::format("TEST FAIL {}/{} {}: {}", at + 1, tests.size(), Now().name, all));
				failed.emplace_back(Now().name);
			}
			wrong.clear();
			Remove();
			KeepLog();
			if (++at >= tests.size()) {
				std::string all;
				for (const auto& name : failed) {
					all += (all.empty() ? "" : ", ") + name;
				}
				Record(std::format("TEST DONE: {} of {} passed. Failed: {}", passed, tests.size(), all.empty() ? "none" : all));
				Forget();
				text = std::format("All tests finished: {} of {} passed. Quit without saving.", passed, tests.size());
				Cancel();
				return;
			}
			Go(Step::kPrepare);
		}

		// Presses a key as the player would, not more often than a person.
		bool Press(Input::Action a_action, float a_every = 0.25f)
		{
			if (since < a_every) {
				return false;
			}
			since = 0.0f;
			Input::Press(a_action);
			return true;
		}

		void CheckEnemy(RE::Actor* a_actor)
		{
			const auto anatomy = Game::AnatomyOf(a_actor);
			const auto count = static_cast<int>(std::ranges::count_if(anatomy.parts, [](const auto* a_part) { return a_part != nullptr; }));
			if (Now().limbs != 0 && count != Now().limbs) {
				Wrong(std::format("{} limbs instead of {}", count, Now().limbs));
			}
			std::string where;
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				if (anatomy.parts[i]) {
					const auto off = Game::LimbPosition(a_actor, static_cast<Limb>(i)) - a_actor->GetPosition();
					where += std::format(" {} ({:.0f},{:.0f},{:.0f})", Core::LimbName(anatomy.body, static_cast<Limb>(i)), off.x, off.y, off.z);
				}
			}
			SKSE::log::info("TEST   {}: health {:.0f}, armor {:.0f} stops {:.0f}%, limbs{}", Now().name, Game::Health(a_actor), Game::ArmorRating(a_actor), Game::ArmorStops(a_actor), where);
		}

		// The game may stand still while the menu is open, and this test with it. So a clock of its own closes it.
		void OpenMenu()
		{
			auto* messages = RE::UIMessageQueue::GetSingleton();
			if (!messages) {
				return;
			}
			messages->AddMessage(Now().line, RE::UI_MESSAGE_TYPE::kShow, nullptr);
			std::thread([name = std::string(Now().line)]() {
				for (const auto how : { RE::UI_MESSAGE_TYPE::kHide, RE::UI_MESSAGE_TYPE::kForceHide }) {
					std::this_thread::sleep_for(std::chrono::seconds(2));
					auto* queue = RE::UIMessageQueue::GetSingleton();
					auto* ui = RE::UI::GetSingleton();
					if (queue && ui && ui->IsMenuOpen(name)) {
						SKSE::log::info("TEST   {} was open, closing it", name);
						queue->AddMessage(name, how, nullptr);
					}
				}
			}).detach();
		}

		void Choose(RE::Actor* a_actor)
		{
			const auto now = Session::Now();
			if (now.doing != Session::Doing::kChoosing) {
				Wrong(std::format("VATS closed while choosing ({})", Session::LastRound().reason));
				Go(Step::kAfter);
				return;
			}
			if (time < 0.9f) {
				return;
			}
			if (Now().kind == Kind::kMenu && !menuDone) {
				OpenMenu();
				Go(Step::kMenu);
				return;
			}
			if (added == 0 && now.left != Now().left) {
				if (time > 5.0f) {
					Wrong("VATS did not change hands");
					Session::Interrupt("test");
					Go(Step::kAfter);
				} else if (since > 0.6f) {
					since = 0.0f;
					Input::Press(Input::Action::kHand);
				}
				return;
			}
			if (added < Now().strikes) {
				if (since < 0.3f) {
					return;
				}
				if (Now().kind == Kind::kSever && !cutShot) {
					cutShot = true;  // before the critical is called, which puts Sever there instead
					since = 0.0f;
					Session::Select(Limb::kTorso);
					Photo("the word Crippled");
					return;
				}
				since = 0.0f;
				// The chosen limb first, then any others in reach.
				const auto from = Core::Index(Now().first);
				std::optional<Limb> pick;
				for (std::size_t i = 0; i < Core::kLimbCount && !pick; ++i) {
					const auto limb = (from + static_cast<std::size_t>(added) + i) % Core::kLimbCount;
					if (now.usable[limb]) {
						pick = static_cast<Limb>(limb);
					}
				}
				if (!pick) {
					Wrong("no limb can be chosen");
					Session::Interrupt("test");
					Go(Step::kAfter);
					return;
				}
				if (added == 0 && Core::Index(*pick) != from) {
					SKSE::log::info("TEST   {}: {} is out of reach or sight, taking {}", Now().name, Game::LimbName(a_actor, Now().first), Game::LimbName(a_actor, *pick));
				}
				Session::Select(*pick);
				if (Now().kind == Kind::kSever) {
					Input::Press(Input::Action::kCritical);
				}
				Input::Press(Input::Action::kAdd);
				++added;
				return;
			}
			if (!shot && since > 0.3f) {
				shot = true;
				since = 0.0f;
				if (now.queued != static_cast<std::size_t>(Now().strikes)) {
					Wrong(std::format("{} strikes queued instead of {}", now.queued, Now().strikes));
				}
				if (Now().kind == Kind::kResist) {
					const auto said = Session::Resists();
					SKSE::log::info("TEST   {}: the screen says \"{}\"", Now().name, said);
					if (said != Now().line) {
						Wrong(std::format("the screen says \"{}\" instead of \"{}\"", said, Now().line));
					}
				}
				if (Beast() && Game::InHand(RE::PlayerCharacter::GetSingleton(), false).weapon != Core::Weapon::kClaws) {
					Wrong("it is not a beast, so these are not claws");
				}
				Photo("choosing");
				return;
			}
			if (shot && since > 0.6f) {
				healthBefore = Game::Health(a_actor);
				shot = cutShot = false;
				std::string  line;
				const auto   armor = Game::ArmorOf(a_actor);
				for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
					line += std::format(" {} shows {:.0f}, rating {:.0f} ({:.0f}%)", Game::LimbName(a_actor, static_cast<Limb>(i)), armor.shown[i], armor.rating[i], armor.stops[i]);
				}
				SKSE::log::info("TEST   {}: whole armor {:.0f}, base {:.0f}, by limb{}", Now().name, Game::ArmorRating(a_actor),
					a_actor->AsActorValueOwner()->GetBaseActorValue(RE::ActorValue::kDamageResist), line);
				if (Now().kind == Kind::kArmor && armor.stops[Core::Index(Limb::kHead)] >= armor.stops[Core::Index(Limb::kTorso)]) {
					Wrong("the bare head is not weaker than the body");
				}
				if (Now().kind == Kind::kKneel) {
					// It has healed a little since.
					a_actor->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kHealth, std::max(0.0f, Game::Health(a_actor) - 1.0f));
				}
				if (Now().pose == Pose::kSneak) {
					SKSE::log::info("TEST   {}: you sneak {}, it notices you {}", Now().name, RE::PlayerCharacter::GetSingleton()->IsSneaking(), a_actor->RequestDetectionLevel(RE::PlayerCharacter::GetSingleton()));
				}
				if (KillTest() && (a_actor->AsActorState()->GetLifeState() == RE::ACTOR_LIFE_STATE::kBleedout) != (Now().kind == Kind::kKneel)) {
					Wrong(Now().kind == Kind::kKneel ? "the enemy was not kneeling" : "the enemy was kneeling");
				}
				if (Now().pose == Pose::kSneak && a_actor->RequestDetectionLevel(RE::PlayerCharacter::GetSingleton()) > 0) {
					noticed = true;
					Wrong("it noticed you, so this is no sneak attack");
				}
				if (Unaware()) {
					a_actor->EnableAI(true);  // it stood still only so that it would not turn round before
				}
				Input::Press(Input::Action::kExecute);
				if (Now().kind == Kind::kGone) {
					a_actor->SetPosition(InFront(1100.0f) + RE::NiPoint3{ 0.0f, 0.0f, 5500.0f }, true);
				}
				Go(Step::kPlay);
			}
		}

		// Compares the health it lost with what its armor should let through.
		void CheckArmor(RE::Actor* a_actor, float a_lost)
		{
			auto*       player = RE::PlayerCharacter::GetSingleton();
			const float stops = Game::ArmorOf(a_actor).stops[Core::Index(Limb::kTorso)];
			const float plain = Game::RawDamage(Game::InHand(player, false)) * Game::PlayerDamageMult();
			const auto  through = [&](float a_ignored) { return plain * (1.0f - stops * (1.0f - a_ignored) / 100.0f); };
			const float ignored = Blunt() ? 0.25f : 0.0f;
			SKSE::log::info("TEST   {}: armor stops {:.0f}%; {:.1f} damage without armor, {:.1f} with all of it, {:.1f} with a quarter ignored; it lost {:.1f}", Now().name, stops, plain,
				through(0.0f), through(0.25f), a_lost);
			if (stops < 5.0f) {
				Wrong("the enemy has too little armor for this test");
			} else if (Now().move) {
				// Ours works on what the perk leaves of the armor.
				const float perk = Now().move == 0x000C1E93 ? 0.75f : 0.25f;
				const float most = through(1.0f - (1.0f - perk) * 0.75f);
				SKSE::log::info("TEST   {}: {:.1f} with the perk alone, {:.1f} with both", Now().name, through(perk), most);
				if (a_lost < (through(0.25f) + most) / 2.0f || a_lost > most * 1.03f + 0.4f) {
					Wrong(std::format("it lost {:.1f} instead of {:.1f} with the perk", a_lost, most));
				}
			} else if (std::abs(a_lost - through(ignored)) > std::max(0.4f, through(ignored) * 0.03f)) {
				Wrong(std::format("it lost {:.1f} instead of {:.1f}", a_lost, through(ignored)));
			}
		}

		void CheckRound(RE::Actor* a_actor)
		{
			const auto  round = Session::LastRound();
			const float after = Game::Health(a_actor);
			SKSE::log::info("TEST   {}: {} of {} strikes landed in {:.1f} s, health {:.0f} -> {:.0f}{}, ended: {}", Now().name, round.landed, round.done, time, healthBefore, after,
				a_actor->IsDead() ? " (dead)" : "", round.reason);
			if (Now().kind == Kind::kMiss) {
				if (round.landed != 0 || after < healthBefore - 0.5f) {
					Wrong("a strike that should miss did damage");
				}
				return;
			}
			if (Now().kind == Kind::kResist) {
				SKSE::log::info("TEST   {}: damage expected {:.1f}, was {:.1f}", Now().name, round.spellExpected, round.spellWas);
				if (round.reason != "strikes done" || round.done != 1) {
					Wrong("the strike did not end properly: " + round.reason);
				} else if (round.spellWas < 0.0f) {
					Wrong("the spell did not hit");
				} else if (std::abs(round.spellWas - round.spellExpected) > std::max(1.0f, round.spellExpected * 0.1f)) {
					Wrong(std::format("the spell did {:.1f} damage instead of {:.1f}", round.spellWas, round.spellExpected));
				}
				return;
			}
			if (Now().kind == Kind::kGone) {
				if (round.reason != "strikes done" || round.landed != 0 || after < healthBefore - 0.5f) {
					Wrong("it was still shot at: " + round.reason);
				} else if (time > 8.0f) {
					Wrong(std::format("VATS took {:.0f} s to give up", time));
				}
				return;
			}
			if (Now().kind == Kind::kFly) {
				const float away = RE::PlayerCharacter::GetSingleton()->GetPosition().GetDistance(a_actor->GetPosition());
				SKSE::log::info("TEST   {}: flying: {}, {:.0f} units away at the end", Now().name, a_actor->AsActorState()->IsFlying(), away);
				if (round.reason != "strikes done" || round.landed == 0 || after >= healthBefore) {
					Wrong("the arrows did not catch it: " + round.reason);
				} else if (round.landed < round.done && away < 4000.0f) {
					Wrong(std::format("only {} of {} strikes landed although it was in range", round.landed, round.done));
				}
				return;
			}
			if (Now().kind == Kind::kNothing) {
				if (round.reason != "strikes done" || round.done != 1) {
					Wrong("the strike did not end properly: " + round.reason);
				}
				return;
			}
			if (Now().kind == Kind::kKneel) {
				// The game refuses these for someone who is down, so an ordinary strike must do.
				SKSE::log::info("TEST   {}: {} kill animations", Now().name, round.killMoves);
				if (!a_actor->IsDead()) {
					Wrong("the enemy did not die");
				}
			} else if (KillTest() && (round.killMoves != 1 || !a_actor->IsDead())) {
				Wrong("no kill animation was played");
			}
			if (KillTest() && Now().first == Limb::kHead && Slicing::IsCut(a_actor, Limb::kHead) == Blunt()) {
				Wrong(Blunt() ? "the head came off, and this weapon should not do that" : "the head did not come off");
			}
			if (Now().kind == Kind::kSneakHit && round.sneaks == 0) {
				Wrong("the game did not count it as a sneak attack");
			}
			if (Now().kind == Kind::kImmortal) {
				if (round.killMoves != 0 || a_actor->IsDead()) {
					Wrong(a_actor->IsDead() ? "it died" : "a kill animation was played");
				}
				return;
			}
			if (Now().kind == Kind::kNoKill && (round.killMoves != 0 || !a_actor->IsDead())) {
				Wrong(round.killMoves != 0 ? "a kill animation was played" : "the enemy did not die");
			}
			if (round.landed == 0) {
				Wrong("no strike landed");
			} else if (round.landed < round.done) {
				Wrong(std::format("only {} of {} strikes landed although all should", round.landed, round.done));
			}
			if (Now().kind != Kind::kEffect && round.landed > 0 && after >= healthBefore && !a_actor->IsDead()) {
				Wrong("the strikes did no damage");
			}
			if (round.reason != "strikes done") {
				Wrong("ended early: " + round.reason);
			}
			if (Now().kind == Kind::kDies && !a_actor->IsDead()) {
				Wrong("the enemy did not die");
			}
			if (Now().kind == Kind::kStays || Now().kind == Kind::kGoes) {
				const bool cut = Slicing::IsCut(a_actor, Now().first);
				if (!a_actor->IsDead()) {
					Wrong("the enemy did not die");
				} else if (cut != (Now().kind == Kind::kGoes)) {
					Wrong(cut ? "an unhurt limb came off" : "the hurt limb did not come off");
				}
			}
			// Someone alive and moving: the blade must really have been at the body when the blow counted.
			if (round.landed > 0 && round.killMoves == 0 && !Bow()) {
				SKSE::log::info("TEST   {}: the blade was {:.0f} from the nearest bone when the blow counted, {} given by us{}", Now().name, round.bladeAway, round.given, round.blocked ? ", blocked" : "");
				// A creature is thicker around its bones than a person.
				if (round.bladeAway > (Game::AnatomyOf(a_actor).body == Core::Body::kPerson ? 45.0f : 90.0f)) {
					Wrong(std::format("the blow counted with the blade {:.0f} units away", round.bladeAway));
				}
			}
			if (Now().kind == Kind::kPierce && round.blocked) {
				Wrong("it blocked, so the armor could not be measured");
			} else if (Now().kind == Kind::kPierce) {
				CheckArmor(a_actor, healthBefore - after);
			}
			if (Now().kind == Kind::kSever && (!Slicing::IsCut(a_actor, Now().first) || !a_actor->IsDead())) {
				Wrong("the limb did not come off");
			}
		}

		// A limb must come off with the blow, not before and not after.
		void CheckCut(RE::Actor* a_actor)
		{
			const bool wanted = Now().kind == Kind::kSever || Now().kind == Kind::kGoes || Now().kind == Kind::kFinisher || (KillTest() && Now().first == Limb::kHead && !Blunt());
			const auto cut = Session::LastCut();
			if (!wanted) {
				return;
			}
			if (!cut || cut->actor != a_actor->GetFormID()) {
				Wrong("the cut could not be timed");
			} else {
				SKSE::log::info("TEST   {}: the limb came off {:.3f} seconds after the blow", Now().name, cut->late);
				if (cut->late < -0.1f || cut->late > 0.6f || cut->world > 0.07f) {
					Wrong(std::format("the limb came off {:.2f} seconds {} the blow, {:.2f} in the slowed world", std::abs(cut->late), cut->late < 0.0f ? "before" : "after", cut->world));
				}
			}
		}

		void CheckNormal()
		{
			const auto* camera = RE::PlayerCamera::GetSingleton();
			if (Session::Now().doing != Session::Doing::kNothing) {
				Wrong("VATS is still running");
			}
			if (!Core::Near(RE::BSTimer::QGlobalTimeMultiplierTarget(), 1.0f)) {
				Wrong("time is still slow");
			}
			if (camera && !camera->IsInFirstPerson() && !Beast()) {
				Wrong("the view did not return to first person");
			}
			if (const float down = RE::PlayerCharacter::GetSingleton()->data.angle.x * 57.29578f; std::abs(down) > 35.0f) {
				Wrong(std::format("left looking {:.0f} degrees {}", std::abs(down), down > 0.0f ? "down" : "up"));
			}
		}

		void Run(float a_delta)
		{
			time += a_delta;
			since += a_delta;
			// Two minutes without a key and the game starts its idle camera, which does not let go again.
			if (auto* camera = RE::PlayerCamera::GetSingleton()) {
				camera->GetRuntimeData2().idleTimer = 0.0f;
			}
			auto*      player = RE::PlayerCharacter::GetSingleton();
			const auto actor = enemy.get();
			const bool needsEnemy = step == Step::kEnter || step == Step::kChoose || step == Step::kPlay || step == Step::kKill || step == Step::kFinish || step == Step::kDropped;
			if (needsEnemy && !actor) {
				Wrong("the enemy vanished");
				Finish();
				return;
			}
			switch (step) {
			case Step::kPrepare:
				if (time < 0.4f) {
					return;
				}
				added = 0;
				cutShot = false;
				sinceCut = -1.0f;
				shot = menuDone = false;
				text = std::format("Test {} of {}: {}", at + 1, tests.size(), Now().name);
				SKSE::log::info("TEST START {}/{} {}", at + 1, tests.size(), Now().name);
				Remember(at);
				if (Now().kind == Kind::kCuts) {
					BackToSpot();
					SelfTest::Toggle();
					Go(Step::kCuts);
					return;
				}
				BackToSpot();
				Prepare();
				Bring();
				if (!enemy) {
					Finish();
					return;
				}
				Go(Step::kArrive);
				break;
			case Step::kArrive:
				if (placeAt > 0.0f && time > 0.5f && actor && actor->Is3DLoaded()) {
					// It was made where we stand. Before it has a body, moving it can leave the solid part of it here.
					actor->SetPosition(InFront(placeAt), true);
					actor->SetHeading(player->data.angle.z + (Unaware() ? 0.0f : 3.1415927f));
					if (Now().still || Unaware()) {
						actor->EnableAI(false);
					}
					placeAt = 0.0f;
				}
				if (!stripped && time > 1.2f) {
					Strip();
				}
				if (time > 2.0f && since > 1.0f && !player->AsActorState()->IsWeaponDrawn()) {
					since = 0.0f;
					player->DrawWeaponMagicHands(true);
				}
				if (actor && actor->Is3DLoaded() && placeAt == 0.0f && time > (Beast() ? 5.0f : Now().weapon == 0 ? 2.4f : 1.6f) && player->AsActorState()->IsWeaponDrawn()) {
					if (Now().pose == Pose::kSneak && time < 12.0f) {
						// Wait until it has lost sight of the player.
						const auto seen = actor->RequestDetectionLevel(player);
						if (seen > 0) {
							if (since > 1.0f) {
								since = 0.0f;
								SKSE::log::info("TEST   {}: waiting, it notices you {}, in combat {} / {}", Now().name, seen, actor->IsInCombat(), player->IsInCombat());
								RE::ProcessLists::GetSingleton()->StopCombatAndAlarmOnActor(actor.get(), false);
							}
							return;
						}
					}
					CheckEnemy(actor.get());
					Session::Rig(Now().kind != Kind::kMiss);
					Session::RigKill(KillTest() || Now().kind == Kind::kNoKill || Now().kind == Kind::kImmortal);
					if (Now().kind == Kind::kImmortal) {
						actor->GetActorRuntimeData().boolFlags.set(RE::Actor::BOOL_FLAGS::kEssential);
						if (auto* base = actor->GetActorBase()) {
							base->actorData.actorBaseFlags.set(RE::ACTOR_BASE_DATA::Flag::kEssential);  // the game asks this one too
						}
					}
					if (Now().kind == Kind::kKillMove || Now().kind == Kind::kNoKill || Now().kind == Kind::kFirst || Now().kind == Kind::kImmortal || Now().kind == Kind::kStays || Now().kind == Kind::kDies) {
						// So weak that any strike kills, yet unhurt, so that it stays on its feet.
						actor->AsActorValueOwner()->SetActorValue(RE::ActorValue::kHealth, 2.0f);
						SKSE::log::info("TEST   {}: health is now {:.0f} of {:.0f}", Now().name, Game::Health(actor.get()), Game::MaxHealth(actor.get()));
					}
					if (Now().kind == Kind::kGoes) {
						// Unhurt enemies heal their limbs at once.
						actor->AsActorValueOwner()->SetActorValue(RE::ActorValue::kHealth, 3.0f);
						actor->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kHealth, 1.0f);
						LimbStore::SetLeft(actor.get(), Now().first, 0.9f);
					}
					if (Now().kind == Kind::kPierce || (Beast() && Now().kind == Kind::kFight)) {
						// With a crippled left arm it cannot block, so that its armor or the reach of claws can be measured. It fights on.
						actor->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kHealth, 0.3f * Game::Health(actor.get()));
						LimbStore::SetLeft(actor.get(), Limb::kLeftArm, 0.0f);
					}
					if (auto* perk = Now().kind == Kind::kPierce && Now().move ? RE::TESForm::LookupByID<RE::BGSPerk>(Now().move) : nullptr) {
						player->AddPerk(perk, 1);
						SKSE::log::info("TEST   {}: the player has the perk {}: {}", Now().name, perk->GetName(), player->HasPerk(perk));
					}
					if (Now().kind == Kind::kKneel) {
						actor->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kHealth, std::max(0.0f, Game::Health(actor.get()) - 2.0f));
					}
					if (Now().kind == Kind::kSever) {
						// Unhurt enemies heal their limbs at once.
						actor->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kHealth, std::max(1.0f, 0.3f * Game::Health(actor.get())));
						LimbStore::SetLeft(actor.get(), Now().first, 0.0f);
						LimbStore::AddCritical(100.0f, 1);
					}
					if (Now().enemy == kDragon && Now().kind != Kind::kFly) {
						actor->AsActorState()->actorState2.allowFlying = 0;  // on the ground, where a sword can reach it
					}
					if (!Now().still && !Unaware()) {
						actor->StartCombat(player);
					}
					if (Now().kind == Kind::kArmor) {
						using Slot = RE::BGSBipedObjectForm::BipedObjectSlot;
						for (const auto slot : { Slot::kHead, Slot::kHair, Slot::kCirclet }) {
							if (auto* helmet = actor->GetWornArmor(slot)) {
								RE::ActorEquipManager::GetSingleton()->UnequipObject(actor.get(), helmet, nullptr, 1, nullptr, false, true, false, true);
							}
						}
					}
					if (Now().kind == Kind::kDrop) {
						if (!Game::HeldWeaponForm(actor.get())) {
							Wrong("it holds no weapon to drop");
						}
						if (!Game::DropWeapon(actor.get())) {
							Wrong("no weapon appeared on the ground");
						}
						Go(Step::kDropped);
						return;
					}
					Go(Now().kind == Kind::kFinisher ? Step::kKill : Step::kEnter);
				} else if (time > 14.0f) {
					Wrong(actor && actor->Is3DLoaded() ? "the weapon was not drawn" : "the enemy did not appear");
					Finish();
				}
				break;
			case Step::kEnter:
				KillMoves::Only(Now().kind == Kind::kPierce ? 0 : Now().move);
				Game::TurnTowards(player, Game::LimbPosition(actor.get(), Limb::kTorso), 0.3f);
				if (Now().kind == Kind::kFriend && (Session::Now().doing != Session::Doing::kNothing || time > 3.5f)) {
					if (time <= 3.5f) {
						Wrong("VATS opened on someone who is no enemy");
						Session::Interrupt("test");
					}
					Go(Step::kAfter);
				} else if (Session::Now().doing == Session::Doing::kChoosing) {
					Go(Step::kChoose);
				} else if (actor->IsDead()) {
					Wrong("the enemy died before VATS opened");
					Finish();
				} else if (time > 12.0f) {
					Wrong(std::format("VATS did not open, enemy {:.0f} units away", player->GetPosition().GetDistance(actor->GetPosition())));
					Photo("VATS did not open");
					Go(Step::kAfter);
				} else if (time > 0.5f && Press(Input::Action::kEnter, 1.2f) && time > 4.0f) {
					// It wandered off or cannot reach us.
					actor->SetPosition(InFront(Spray() ? 300.0f : Bow() ? 500.0f : Now().enemy == kDragon ? 480.0f : 230.0f), true);
				}
				break;
			case Step::kChoose:
				Choose(actor.get());
				break;
			case Step::kMenu:
				if (time > 2.5f && !RE::UI::GetSingleton()->IsMenuOpen(Now().line)) {
					menuDone = true;
					if (const auto reason = Session::LastRound().reason; reason != "a menu opened") {
						Wrong(std::format("the menu did not end VATS ({})", reason));
						Session::Interrupt("test");
						Go(Step::kAfter);
						return;
					}
					SKSE::log::info("TEST   {}: the menu ended VATS, now opening VATS again", Now().name);
					CheckNormal();
					Go(Step::kEnter);
				} else if (time > 12.0f) {
					Wrong("the menu did not close");
					Session::Interrupt("test");
					Go(Step::kAfter);
				}
				break;
			case Step::kPlay:
				if (const auto cut = Session::LastCut(); !cutShot && cut && cut->actor == actor->GetFormID()) {
					cutShot = true;
					Photo("the moment of the cut");
					sinceCut = 0.0f;
				} else if (cutShot && sinceCut >= 0.0f && (sinceCut += a_delta) > 0.4f) {
					sinceCut = -1.0f;
					Photo("just after the cut");
				}
				if (!shot && time > 1.3f) {
					shot = true;
					SKSE::log::info("TEST   you are {:.2f} solid (1.00 is fully)", player->GetAlpha());
					Photo("striking");
				}
				if (time > 0.5f && Session::Now().doing == Session::Doing::kNothing) {
					CheckRound(actor.get());
					Go(Step::kAfter);
				} else if (time > 60.0f) {
					Wrong("the strikes never ended");
					Session::Interrupt("test");
					Go(Step::kAfter);
				}
				break;
			case Step::kKill:
				Game::TurnTowards(player, Game::LimbPosition(actor.get(), Limb::kTorso), 0.3f);
				if (Session::Now().doing == Session::Doing::kFinisher) {
					Go(Step::kFinish);
				} else if (actor->IsDead()) {
					Wrong("the enemy died without a finisher moment");
					Go(Step::kAfter);
				} else if (time > 15.0f) {
					Wrong("the killing blow never landed");
					Go(Step::kAfter);
				} else if (since > 1.3f) {
					since = 0.0f;
					const float health = Game::Health(actor.get());
					if (health > 2.0f) {
						actor->AsActorValueOwner()->DamageActorValue(RE::ActorValue::kHealth, health - 2.0f);
					}
					if (player->GetPosition().GetDistance(actor->GetPosition()) > 130.0f) {
						actor->SetPosition(InFront(100.0f), true);
					}
					Game::StartAttack();
				}
				break;
			case Step::kDropped:
				if (time > 0.7f) {
					// It may draw another one, as it would in a fight.
					const auto* now = Game::HeldWeaponForm(actor.get());
					SKSE::log::info("TEST   it now holds {}", now ? now->GetName() : "nothing");
					Photo("weapon dropped");
					Go(Step::kAfter);
				}
				break;
			case Step::kFinish:
				if (!shot && time > 0.8f) {
					shot = true;
					Photo("finisher");
				} else if (shot && time > 1.4f && Session::Now().doing == Session::Doing::kFinisher) {
					Press(Input::Action::kExecute, 0.5f);
				} else if (Session::Now().doing == Session::Doing::kNothing && time > 2.5f) {
					const bool cut = std::ranges::any_of(std::array{ Limb::kHead, Limb::kRightArm, Limb::kLeftArm, Limb::kRightLeg, Limb::kLeftLeg },
						[&](Limb a_limb) { return Slicing::IsCut(actor.get(), a_limb); });
					if (!cut) {
						Wrong("nothing came off");
					}
					Go(Step::kAfter);
				} else if (time > 10.0f) {
					Wrong("the finisher never ended");
					Session::Interrupt("test");
					Go(Step::kAfter);
				}
				break;
			case Step::kAfter:
				if (time > 1.0f) {
					CheckNormal();
					CheckCut(actor.get());
					if (at < 3 || Now().kind == Kind::kSever || Now().kind == Kind::kFinisher) {
						Photo("afterwards");
					}
					Finish();
				}
				break;
			case Step::kCuts:
				if (!SelfTest::Running()) {
					if (SelfTest::Right() < 20) {
						Wrong(std::format("{} of 20 cuts right", SelfTest::Right()));
					}
					Finish();
				} else if (time > 240.0f) {
					Wrong("the cuts never ended");
					SelfTest::Cancel();
					Finish();
				}
				break;
			}
		}
	}

	bool Running() { return running; }

	void Toggle()
	{
		if (running) {
			SKSE::log::info("TEST stopped by hand at {} of {}", at + 1, tests.size());
			text = "Tests stopped";
			Forget();
			Cancel();
			return;
		}
		// Anywhere else it would litter someone's real game.
		const auto* world = RE::PlayerCharacter::GetSingleton()->GetWorldspace();
		if (!world || world->GetFormID() != kTestField) {
			text = "The tests only run in the test field. In the main menu, open the console and type: coc testcwriverwood";
			return;
		}
		running = true;
		// Noon and a clear sky, so the screenshots show something.
		Command("set gamehour to 12");
		Command("fw 81a");
		logCopy = std::format("SkyVATS-run-{}.log", std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());
		Input::OnlyPress(true);
		at = passed = 0;
		tests.clear();
		std::ranges::copy_if(kAll, std::back_inserter(tests), &Test::again);
		if (tests.empty()) {
			tests.assign(kAll.begin(), kAll.end());
		}
		wrong.clear();
		failed.clear();
		std::size_t crashed = 0;
		if (std::ifstream(Notes("SkyVATS-test-at.txt")) >> crashed && crashed < tests.size()) {
			at = crashed + 1;
			Record(std::format("TEST FAIL {}/{} {}: the game crashed or was closed", crashed + 1, tests.size(), tests[crashed].name));
			failed.emplace_back(tests[crashed].name);
			if (at >= tests.size()) {
				at = 0;
			}
		}
		if (!RE::PlayerCharacter::IsGodMode()) {
			Command("tgm");
			madeImmortal = RE::PlayerCharacter::IsGodMode();
		}
		Record(std::format("TEST RUN from {} of {}, cannot die: {}", at + 1, tests.size(), RE::PlayerCharacter::IsGodMode()));
		Go(Step::kPrepare);
	}

	void Cancel()
	{
		if (!running) {
			return;
		}
		running = false;
		Input::OnlyPress(false);
		Session::Rig(std::nullopt);
		SelfTest::Cancel();
		Remove();
		ChangeBack();
		if (std::exchange(madeImmortal, false) && RE::PlayerCharacter::IsGodMode()) {
			Command("tgm");
		}
	}

	std::string Update(float a_realDelta)
	{
		SendAway(a_realDelta);
		if (running) {
			Run(a_realDelta);
		}
		return std::exchange(text, {});
	}
}
