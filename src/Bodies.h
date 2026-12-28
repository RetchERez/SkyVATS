// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Core.h"

// What an enemy that is not built like a human has in place of arms and legs, and what its bones are called.
// The names are those in the skeleton files of Skyrim and its add-ons; tools/check_bodies.py compares them.
namespace VATS::Core
{
	enum class Body : std::uint8_t
	{
		kPerson,  // two arms, two legs
		kBeast,   // four legs
		kWinged,  // dragons
		kCrab,    // two claws, and legs on each side
		kSpider,  // many legs; the first and last of each side count as its front and back ones
		kSeal,    // four flippers
		kOther    // a head and a body at most
	};

	using Bones = std::array<const char*, 3>;  // the first is the one to aim at

	struct Part
	{
		Limb  limb;
		Body  body;
		Bones bones;
	};

	// For each limb the first line whose first bone the enemy has is used.
	inline constexpr auto kParts = std::to_array<Part>({
		// Heads
		{ Limb::kHead, Body::kOther, { "NPC Head [Head]", "NPC Neck [Neck]", nullptr } },
		{ Limb::kHead, Body::kOther, { "NPC Head", "NPC Neck", "NPC Neck2" } },
		{ Limb::kHead, Body::kOther, { "Canine_Head", "Canine_Neck2", nullptr } },
		{ Limb::kHead, Body::kOther, { "Sabrecat_Head [Head]", "Sabrecat_Neck[Nek2]", nullptr } },
		{ Limb::kHead, Body::kOther, { "Mammoth Head", "Mammoth Neck", nullptr } },
		{ Limb::kHead, Body::kOther, { "Horker_Head", "Horker_Neck4", nullptr } },
		{ Limb::kHead, Body::kOther, { "Goat_Head", "Goat_Neck4", nullptr } },
		{ Limb::kHead, Body::kOther, { "Boar_Head", "Boar_Neck_2", nullptr } },
		{ Limb::kHead, Body::kOther, { "ElkScull", "ElkNeck4", nullptr } },
		{ Limb::kHead, Body::kOther, { "HorseScull", "HorseNeck4", nullptr } },
		{ Limb::kHead, Body::kOther, { "Scull", "Neck3", nullptr } },
		{ Limb::kHead, Body::kOther, { "HEAD", "Neck", nullptr } },  // skeever, storm atronach
		{ Limb::kHead, Body::kOther, { "FireAtronach_Head [Head]", "FireAtronach_Neck [Neck]", nullptr } },
		{ Limb::kHead, Body::kOther, { "Wisp Head", "Wisp Neck", nullptr } },
		{ Limb::kHead, Body::kOther, { "ChaurusFlyerHead", "ChaurusFlyerNeck", nullptr } },
		{ Limb::kHead, Body::kOther, { "DwarvenSpiderHead_XYZ", nullptr, nullptr } },
		{ Limb::kHead, Body::kOther, { "SlaughterfishHead", "SlaughterfishNeck", nullptr } },
		{ Limb::kHead, Body::kOther, { "Head [Head]", "Neck [Neck]", nullptr } },  // scrib
		{ Limb::kHead, Body::kOther, { "IW Head", nullptr, nullptr } },
		{ Limb::kHead, Body::kOther, { "DragPriestNPC Head [Head]", "DragPriestNPC Neck [Neck]", nullptr } },
		{ Limb::kHead, Body::kOther, { "NPC Head MagicNode [Hmag]", nullptr, nullptr } },  // steam centurion, seeker
		// Bodies
		{ Limb::kTorso, Body::kOther, { "NPC Spine2 [Spn2]", "NPC Spine1 [Spn1]", "NPC Pelvis [Pelv]" } },
		{ Limb::kTorso, Body::kOther, { "NPC Spine2", "NPC Spine1", "NPC Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "Canine_Ribcage", "Canine_Spine2", "Canine_Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "Sabrecat_Ribcage[Spn4]", "Sabrecat_Ribcage[Spn1]", nullptr } },
		{ Limb::kTorso, Body::kOther, { "Mammoth Spine 2", "Mammoth Spine 3", "Mammoth Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "Horker_Ribcage", "Horker_Spine2", "Horker_Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "Goat_Ribcage", "Goat_Spine2", "Goat_Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "Boar_Chest01", "Boar_Spine2", "Boar_Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "ElkRibcage", "ElkSpine2", "ElkPelvis" } },
		{ Limb::kTorso, Body::kOther, { "HorseRibcage", "HorseSpine2", "HorsePelvis" } },
		{ Limb::kTorso, Body::kOther, { "FireAtronach_Spine2 [Spn2]", "FireAtronach_Spine1 [Spn1]", "FireAtronach_Pelvis [Pelv]" } },
		{ Limb::kTorso, Body::kOther, { "Wisp Spine2", "Wisp Spine1", "Wisp Pelvis" } },
		{ Limb::kTorso, Body::kOther, { "DragPriestNPC Spine2 [Spn2]", "DragPriestNPC Spine1 [Spn1]", "DragPriestNPC Pelvis [Pelv]" } },
		{ Limb::kTorso, Body::kOther, { "ChaurusFlyerSpine2", "ChaurusFlyerSpine1", "ChaurusFlyerPelvis [Pelv]" } },
		{ Limb::kTorso, Body::kOther, { "Ribcage[Spn3]", "Pelvis [Pelv]", nullptr } },  // chaurus
		{ Limb::kTorso, Body::kOther, { "Ribcage", "SPINE2", "Pelvis" } },  // cow
		{ Limb::kTorso, Body::kOther, { "[body]", nullptr, nullptr } },  // frostbite spider
		{ Limb::kTorso, Body::kOther, { "Mcrab_Body", nullptr, nullptr } },
		{ Limb::kTorso, Body::kOther, { "DwarvenSpiderBody", nullptr, nullptr } },
		{ Limb::kTorso, Body::kOther, { "MainBody", nullptr, nullptr } },  // ballista
		{ Limb::kTorso, Body::kOther, { "SlaughterfishBody", nullptr, nullptr } },
		{ Limb::kTorso, Body::kOther, { "NetchPelvis [Pelv]", nullptr, nullptr } },
		{ Limb::kTorso, Body::kOther, { "IW Seg03", "IW Seg05", nullptr } },
		{ Limb::kTorso, Body::kOther, { "Witchlight Body", nullptr, nullptr } },
		{ Limb::kTorso, Body::kOther, { "Pelvis [Pelv]", nullptr, nullptr } },  // scrib
		{ Limb::kTorso, Body::kOther, { "SpineUpperSpine", "SpineLowerSpine", "Pelvis" } },  // skeever
		// Right arms, front right legs, right wings and claws
		{ Limb::kRightArm, Body::kPerson, { "NPC R Forearm [RLar]", "NPC R UpperArm [RUar]", "NPC R Hand [RHnd]" } },
		{ Limb::kRightArm, Body::kPerson, { "NPC R Forearm", "NPC R UpperArm", "NPC R Hand" } },
		{ Limb::kRightArm, Body::kPerson, { "FireAtronach_R Forearm [RLar]", "FireAtronach_R UpperArm [RUar]", "FireAtronach_R Hand [RHnd]" } },
		{ Limb::kRightArm, Body::kPerson, { "Wisp R Forearm", "Wisp R Upperarm", "Wisp R Hand" } },
		{ Limb::kRightArm, Body::kPerson, { "DragPriestNPC R Forearm [RLar]", "DragPriestNPC R UpperArm [RUar]", "DragPriestNPC R Hand [RHnd]" } },
		{ Limb::kRightArm, Body::kBeast, { "Canine_RFrontLeg2", "Canine_RFrontLeg1", "Canine_RFrontLegPalm" } },
		{ Limb::kRightArm, Body::kBeast, { "NPC RArm2", "NPC RArm1", "NPC RArmPalm" } },  // bear
		{ Limb::kRightArm, Body::kBeast, { "Sabrecat_RightForearm[RFar]", "Sabrecat_RightUpperArm[RUar]", "Sabrecat_RightHand[RHnd]" } },
		{ Limb::kRightArm, Body::kBeast, { "Mammoth Front R Lowerleg", "Mammoth Front R Upperleg", "Mammoth Front R Foot" } },
		{ Limb::kRightArm, Body::kSeal, { "Horker_RFrontLeg_Upper", "Horker_RFrontLeg_Thigh", "Horker_RFrontLegPalm" } },
		{ Limb::kRightArm, Body::kBeast, { "Goat_RFrontLeg_Lower", "Goat_RFrontLeg_Upper", "Goat_RFrontLegPalm" } },
		{ Limb::kRightArm, Body::kBeast, { "Boar_RFrontLeg_2", "Boar_RFrontLeg_1", "Boar_RFrontLeg_Ankle" } },
		{ Limb::kRightArm, Body::kBeast, { "ElkRRadius", "ElkRHumerus", "ElkRMetacarpus" } },
		{ Limb::kRightArm, Body::kBeast, { "HorseFrontRLegRadius", "HorseFrontRLegHumerus", "HorseFrontRLegMetacarpus" } },
		{ Limb::kRightArm, Body::kBeast, { "R_Radius", "R_Humerus", "R_Metacarpus" } },  // cow
		{ Limb::kRightArm, Body::kBeast, { "RArm_Forearm", "RArm_Upper", "RArm_Palm" } },  // skeever
		{ Limb::kRightArm, Body::kWinged, { "NPC RForearm1", "NPC RUpArm1", "NPC RHand" } },
		{ Limb::kRightArm, Body::kSpider, { "Leg_R[02]", "Leg_R[03]", "Leg_R[12]" } },  // frostbite spider; its "arms" are only feelers
		{ Limb::kRightArm, Body::kBeast, { "R UpperArm[RLar]", "R UpperArm[RUar]", "R UpperArm[RHnd]" } },  // chaurus
		{ Limb::kRightArm, Body::kBeast, { "ChaurusFlyerRArm2", "ChaurusFlyerRArm1", "ChaurusFlyerRArmPalm" } },
		{ Limb::kRightArm, Body::kCrab, { "Mcrab_RClaw", "Mcrab_RArm", nullptr } },
		{ Limb::kRightArm, Body::kSpider, { "DwarvenSpiderRLeg02", "DwarvenSpiderRLeg03", "DwarvenSpiderRLeg01" } },
		{ Limb::kRightArm, Body::kBeast, { "RFrontLeg2", "RFrontLeg1", "RFrontLegFoot" } },  // ballista
		{ Limb::kRightArm, Body::kBeast, { "Leg1Calf[RClf]", "Leg1[RThg]", "Leg1Foot[Rft]" } },  // scrib
		// Left arms, front left legs, left wings and claws
		{ Limb::kLeftArm, Body::kPerson, { "NPC L Forearm [LLar]", "NPC L UpperArm [LUar]", "NPC L Hand [LHnd]" } },
		{ Limb::kLeftArm, Body::kPerson, { "NPC L Forearm [RLar]", "NPC L UpperArm [RUar]", "NPC L Hand [RHnd]" } },  // giant, hagraven, werewolf
		{ Limb::kLeftArm, Body::kPerson, { "NPC L Forearm", "NPC L UpperArm", "NPC L Hand" } },
		{ Limb::kLeftArm, Body::kPerson, { "FireAtronach_L Forearm [LLar]", "FireAtronach_L UpperArm [LUar]", "FireAtronach_L Hand [LHnd]" } },
		{ Limb::kLeftArm, Body::kPerson, { "Wisp L Forearm", "Wisp L Upperarm", "Wisp L Hand" } },
		{ Limb::kLeftArm, Body::kPerson, { "DragPriestNPC L Forearm [LLar]", "DragPriestNPC L UpperArm [LUar]", "DragPriestNPC L Hand [LHnd]" } },
		{ Limb::kLeftArm, Body::kBeast, { "Canine_LFrontLeg2", "Canine_LFrontLeg1", "Canine_LFrontLegPalm" } },
		{ Limb::kLeftArm, Body::kBeast, { "NPC LArm2", "NPC LArm1", "NPC LArmPalm" } },
		{ Limb::kLeftArm, Body::kBeast, { "Sabrecat_LeftForearm[LFar]", "Sabrecat_LeftUpperArm[LUar]", "Sabrecat_LeftHand[LHnd]" } },
		{ Limb::kLeftArm, Body::kBeast, { "Mammoth Front L Lowerleg", "Mammoth Front L Upperleg", "Mammoth Front L Foot" } },
		{ Limb::kLeftArm, Body::kSeal, { "Horker_LFrontLeg_Upper", "Horker_LFrontLeg_Thigh", "Horker_LFrontLegPalm" } },
		{ Limb::kLeftArm, Body::kBeast, { "Goat_LFrontLeg_Lower", "Goat_LFrontLeg_Upper", "Goat_LFrontLegPalm" } },
		{ Limb::kLeftArm, Body::kBeast, { "Boar_LFrontLeg2", "Boar_LFrontLeg1", "Boar_LFrontLegAnkle" } },
		{ Limb::kLeftArm, Body::kBeast, { "ElkLRadius", "ElkLHumerus", "ElkLMetacarpus" } },
		{ Limb::kLeftArm, Body::kBeast, { "HorseLRadius", "HorseLHumerus", "HorseLMetacarpus" } },
		{ Limb::kLeftArm, Body::kBeast, { "L_Radius", "L_Humerus", "L_Metacarpus" } },
		{ Limb::kLeftArm, Body::kBeast, { "LArm_Forearm", "LArm_Upper", "LArm_Palm" } },
		{ Limb::kLeftArm, Body::kWinged, { "NPC LForearm1", "NPC LUpArm1", "NPC LHand" } },
		{ Limb::kLeftArm, Body::kSpider, { "Leg_L[02]", "Leg_L[03]", "Leg_L[12]" } },
		{ Limb::kLeftArm, Body::kBeast, { "L UpperArm[LLar]", "L UpperArm[LUar]", "L UpperArm[LHnd]" } },
		{ Limb::kLeftArm, Body::kBeast, { "ChaurusFlyerLArm2", "ChaurusFlyerLArm1", "ChaurusFlyerLArmPalm" } },
		{ Limb::kLeftArm, Body::kCrab, { "Mcrab_LClaw", "Mcrab_LArm", nullptr } },
		{ Limb::kLeftArm, Body::kSpider, { "DwarvenSpider_LegLeft02", "DwarvenSpider_LegLeft03", "DwarvenSpider_LegLeft01" } },
		{ Limb::kLeftArm, Body::kBeast, { "LFrontLeg2", "LFrontLeg1", "LFrontLegFoot" } },
		{ Limb::kLeftArm, Body::kBeast, { "Leg1Calf[LClf]", "Leg1[LThg]", "Leg1Foot[Lft]" } },
		// Right legs and back right legs
		{ Limb::kRightLeg, Body::kPerson, { "NPC R Calf [RClf]", "NPC R Thigh [RThg]", "NPC R Foot [Rft ]" } },
		{ Limb::kRightLeg, Body::kPerson, { "NPC R Calf [LClf]", "NPC R Thigh [LThg]", "NPC R Foot [Lft ]" } },  // hagraven, werewolf, frost atronach
		{ Limb::kRightLeg, Body::kPerson, { "NPC R Calf", "NPC R Thigh", "NPC R Foot" } },
		{ Limb::kRightLeg, Body::kPerson, { "FireAtronach_R Calf [RClf]", "FireAtronach_R Thigh [RThg]", "FireAtronach_R Foot [RLft]" } },
		{ Limb::kRightLeg, Body::kPerson, { "DragPriestNPC R Calf [RClf]", "DragPriestNPC R Thigh [RThg]", "DragPriestNPC R Foot [Rft ]" } },
		{ Limb::kRightLeg, Body::kBeast, { "Canine_RBackLeg2", "Canine_RBackLeg1", "Canine_RBackLegPalm" } },
		{ Limb::kRightLeg, Body::kBeast, { "NPC RLeg2", "NPC RLeg1", "NPC RLegAnkle" } },
		{ Limb::kRightLeg, Body::kBeast, { "Sabrecat_RightCalf[RClf]", "Sabrecat_RightThigh[RThi]", "Sabrecat_RightFoot[RFot]" } },
		{ Limb::kRightLeg, Body::kBeast, { "Mammoth Back R Lowerleg", "Mammoth Back R Upperleg", "Mammoth Back R Foot" } },
		{ Limb::kRightLeg, Body::kSeal, { "Horker_RBackLeg_Caf", "Horker_RBackLeg_Thigh", "Horker_RBackLegPalm" } },
		{ Limb::kRightLeg, Body::kBeast, { "Goat_RBackLeg_Caf", "Goat_RBackLeg_Thigh", "Goat_RBackLegPalm" } },
		{ Limb::kRightLeg, Body::kBeast, { "Boar_RBackLeg2", "Boar_RBackLeg1", "Boar_RBackLegAnkle" } },
		{ Limb::kRightLeg, Body::kBeast, { "ElkRTibia", "ElkRFemur", nullptr } },
		{ Limb::kRightLeg, Body::kBeast, { "HorseRTibia", "HorseRFemur", nullptr } },
		{ Limb::kRightLeg, Body::kBeast, { "RTibia", "RFemur", nullptr } },
		{ Limb::kRightLeg, Body::kBeast, { "RLeg2", "RLeg1", "RLegAnkle" } },
		{ Limb::kRightLeg, Body::kWinged, { "NPC RLegCalf", "NPC RLegThigh", "NPC RLegFoot" } },
		{ Limb::kRightLeg, Body::kSpider, { "Leg_R[32]", "Leg_R[33]", "Leg_R[22]" } },
		{ Limb::kRightLeg, Body::kBeast, { "R Leg[RClf]", "R Leg[RThg1]", "R Leg[RAnkle]" } },
		{ Limb::kRightLeg, Body::kBeast, { "ChaurusFlyerRLeg2", "ChaurusFlyerRLeg1", "ChaurusFlyerRLegAnkle" } },
		{ Limb::kRightLeg, Body::kCrab, { "RLeg_11", "RLeg_21", "RLeg_01" } },  // mudcrab
		{ Limb::kRightLeg, Body::kSpider, { "DwarvenSpiderRLeg22", "DwarvenSpiderRLeg23", "DwarvenSpiderRLeg12" } },
		{ Limb::kRightLeg, Body::kBeast, { "RBackLeg2", "RBackLeg1", "RBackLegFoot" } },
		{ Limb::kRightLeg, Body::kBeast, { "Leg3Calf[RClf]", "Leg3[RThg]", "Leg3Foot[Rft]" } },
		// Left legs and back left legs
		{ Limb::kLeftLeg, Body::kPerson, { "NPC L Calf [LClf]", "NPC L Thigh [LThg]", "NPC L Foot [Lft ]" } },
		{ Limb::kLeftLeg, Body::kPerson, { "NPC L Calf [RClf]", "NPC L Thigh [RThg]", "NPC L Foot [Rft ]" } },  // giant, lurker
		{ Limb::kLeftLeg, Body::kPerson, { "NPC L Calf", "NPC L Thigh", "NPC L Foot" } },
		{ Limb::kLeftLeg, Body::kPerson, { "FireAtronach_L Calf [LClf]", "FireAtronach_L Thigh [LThg]", "FireAtronach_L Foot [LLft]" } },
		{ Limb::kLeftLeg, Body::kPerson, { "DragPriestNPC L Calf [LClf]", "DragPriestNPC L Thigh [LThg]", "DragPriestNPC L Foot [LLft ]" } },
		{ Limb::kLeftLeg, Body::kBeast, { "Canine_LBackLeg2", "Canine_LBackLeg1", "Canine_LBackLegPalm" } },
		{ Limb::kLeftLeg, Body::kBeast, { "NPC LLeg2", "NPC LLeg1", "NPC LLegAnkle" } },
		{ Limb::kLeftLeg, Body::kBeast, { "Sabrecat_LeftCalf[LClf]", "Sabrecat_LeftThigh[LThi]", "Sabrecat_LeftFoot[LFot]" } },
		{ Limb::kLeftLeg, Body::kBeast, { "Mammoth Back L Lowerleg", "Mammoth Back L Upperleg", "Mammoth Back L Foot" } },
		{ Limb::kLeftLeg, Body::kSeal, { "Horker_LBackLeg_Caf", "Horker_LBackLeg_Thigh", "Horker_LBackLegPalm" } },
		{ Limb::kLeftLeg, Body::kBeast, { "Goat_LBackLeg_Caf", "Goat_LBackLeg_Thigh", "Goat_LBackLegPalm" } },
		{ Limb::kLeftLeg, Body::kBeast, { "Boar_LBackLeg2", "Boar_LBackLeg1", "Boar_LBackLegAnkle" } },
		{ Limb::kLeftLeg, Body::kBeast, { "ElkLTibia", "ElkLFemur", nullptr } },
		{ Limb::kLeftLeg, Body::kBeast, { "HorseLTibia", "HorseLFemur", nullptr } },
		{ Limb::kLeftLeg, Body::kBeast, { "LTibia", "LFemur", nullptr } },
		{ Limb::kLeftLeg, Body::kBeast, { "LLeg2", "LLeg1", "LLegAnkle" } },
		{ Limb::kLeftLeg, Body::kWinged, { "NPC LLegCalf", "NPC LLegThigh", "NPC LLegFoot" } },
		{ Limb::kLeftLeg, Body::kSpider, { "Leg_L[32]", "Leg_L[33]", "Leg_L[22]" } },
		{ Limb::kLeftLeg, Body::kBeast, { "LLeg[LClf]", "LLeg[LThg1]", "LLeg[LAnkle]" } },
		{ Limb::kLeftLeg, Body::kBeast, { "ChaurusFlyerLLeg2", "ChaurusFlyerLLeg1", "ChaurusFlyerLLegAnkle" } },
		{ Limb::kLeftLeg, Body::kCrab, { "LLeg_11", "LLeg_21", "LLeg_01" } },
		{ Limb::kLeftLeg, Body::kSpider, { "DwarvenSpiderLLeg22", "DwarvenSpiderLLeg23", "DwarvenSpider_LLeg12" } },
		{ Limb::kLeftLeg, Body::kBeast, { "LBackLeg2", "LBackLeg1", "LBackLegFoot" } },
		{ Limb::kLeftLeg, Body::kBeast, { "Leg3Calf[LClf]", "Leg3[LThg]", "Leg3Foot[Lft]" } },
	});

	struct Anatomy
	{
		Body                body{ Body::kOther };
		PerLimb<const Part*> parts{};  // null where the enemy has no such limb

		bool Has(Limb a_limb) const { return parts[Index(a_limb)] != nullptr; }
	};

	// a_has tells whether the enemy has a bone of that name.
	template <class F>
	Anatomy AnatomyOf(F&& a_has)
	{
		Anatomy out;
		for (const auto& part : kParts) {
			auto& found = out.parts[Index(part.limb)];
			if (!found && a_has(part.bones[0])) {
				found = &part;
				// The arms are listed before the legs, so they decide.
				if (out.body == Body::kOther) {
					out.body = part.body;
				}
			}
		}
		return out;
	}

	constexpr std::string_view LimbName(Body a_body, Limb a_limb)
	{
		constexpr std::array<PerLimb<std::string_view>, 7> names{ {
			{ "Head", "Torso", "Right Arm", "Left Arm", "Right Leg", "Left Leg" },
			{ "Head", "Body", "Front Right Leg", "Front Left Leg", "Back Right Leg", "Back Left Leg" },
			{ "Head", "Body", "Right Wing", "Left Wing", "Right Leg", "Left Leg" },
			{ "Head", "Body", "Right Claw", "Left Claw", "Right Legs", "Left Legs" },
			{ "Head", "Body", "Front Right Legs", "Front Left Legs", "Back Right Legs", "Back Left Legs" },
			{ "Head", "Body", "Front Right Flipper", "Front Left Flipper", "Back Right Flipper", "Back Left Flipper" },
			{ "Head", "Body", "Right Arm", "Left Arm", "Right Leg", "Left Leg" },
		} };
		return names[static_cast<std::size_t>(a_body)][Index(a_limb)];
	}
}
