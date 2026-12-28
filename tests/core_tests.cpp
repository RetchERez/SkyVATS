// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Bodies.h"
#include "Core.h"

#include <iostream>
#include <set>
#include <sstream>

using namespace VATS::Core;

static int failures = 0;
#define CHECK(x) \
	do { \
		if (!(x)) { \
			++failures; \
			std::cerr << __LINE__ << ": " #x "\n"; \
		} \
	} while (false)

static void Limbs()
{
	std::set<std::string_view> names, cuts, aims;
	for (std::size_t i = 0; i < kLimbCount; ++i) {
		const auto& info = kLimbs[i];
		names.insert(info.name);
		aims.insert(info.aimNodes[0]);
		if (info.cutNodes[0]) {
			cuts.insert(info.cutNodes[0]);
		}
	}
	CHECK(names.size() == kLimbCount && aims.size() == kLimbCount && cuts.size() == kLimbCount - 1);
	CHECK(!CanBeCut(Limb::kTorso) && CanBeCut(Limb::kHead));
}

static void Odds()
{
	// The example in docs/DESIGN.md: bow, Archery 50, 30 m.
	const Shot bow{ Weapon::kBow, 50.0f, 30.0f, 1.0f, false };
	CHECK(HitChance(Limb::kHead, bow, 95.0f) == 43);
	CHECK(HitChance(Limb::kTorso, bow, 95.0f) == 65);
	CHECK(HitChance(Limb::kRightArm, bow, 95.0f) == 54);
	CHECK(HitChance(Limb::kLeftLeg, bow, 95.0f) == 58);

	auto shot = bow;
	shot.visibility = 0.0f;
	CHECK(HitChance(Limb::kTorso, shot, 95.0f) == 0);
	shot.visibility = 0.01f;
	CHECK(HitChance(Limb::kTorso, shot, 95.0f) == 5);
	CHECK(HitChance(Limb::kTorso, { Weapon::kBow, 100.0f, 5.0f }, 95.0f) == 95);
	CHECK(HitChance(Limb::kTorso, { Weapon::kBow, 100.0f, 5.0f }, 60.0f) == 60);
	CHECK(HitChance(Limb::kTorso, { Weapon::kNone, 100.0f, 5.0f }, 95.0f) == 0);
	// Range does not matter for melee, and sprinting costs a fifth.
	CHECK(HitChance(Limb::kHead, { Weapon::kSword, 50.0f, 60.0f }, 95.0f) == 80);
	CHECK(HitChance(Limb::kLeftArm, { Weapon::kWarAxe, 20.0f, 1.0f }, 95.0f) == 83);
	CHECK(HitChance(Limb::kTorso, { Weapon::kWarAxe, 20.0f, 1.0f }, 95.0f) == 95);
	CHECK(HitChance(Limb::kHead, { Weapon::kSword, 50.0f, 1.0f, 1.0f, true }, 95.0f) == 64);

	for (int chance : { 0, 5, 50, 95, 100 }) {
		int hits = 0;
		for (int roll = 0; roll < 100; ++roll) {
			hits += RollHits(chance, roll) ? 1 : 0;
		}
		CHECK(hits == chance);
	}
}

static void QueueRules()
{
	Queue      queue;
	const auto cost = Info(Weapon::kBow).stamina;
	for (int i = 0; i < 4; ++i) {
		CHECK(queue.Push({ 1, Limb::kRightArm, i == 1, cost }, 100.0f) == Queue::Add::kOk);
	}
	CHECK(queue.Push({ 1, Limb::kHead, false, cost }, 100.0f) == Queue::Add::kNoStamina);
	CHECK(queue.Push({ 2, Limb::kHead, false, cost }, 500.0f) == Queue::Add::kOk);
	for (std::size_t i = queue.Size(); i < Queue::kMax; ++i) {
		CHECK(queue.Push({ 2, Limb::kHead, false, 0.0f }, 500.0f) == Queue::Add::kOk);
	}
	CHECK(queue.Push({ 2, Limb::kHead, false, 0.0f }, 500.0f) == Queue::Add::kFull);
	while (queue.Size() > 5) {
		queue.Pop();
	}
	CHECK(queue.HasCritical() && queue.Count(1, Limb::kRightArm) == 4 && queue.Reserved() == 125.0f);
	CHECK(queue.Take()->target == 1 && queue.Size() == 4);
	CHECK(queue.DropTarget(1) == 3 && queue.Size() == 1 && queue.Reserved() == 25.0f && !queue.HasCritical());
	CHECK(queue.Pop() && !queue.Pop() && !queue.Take());

	// Both hands share the queue, but a sword and a spell are not paid from the same purse.
	Queue both;
	CHECK(both.Push({ 1, Limb::kHead, false, 60.0f, 100, false, 0 }, 100.0f) == Queue::Add::kOk);
	CHECK(both.Push({ 1, Limb::kHead, false, 60.0f, 100, true, 1 }, 100.0f) == Queue::Add::kOk);
	CHECK(both.Push({ 1, Limb::kHead, false, 60.0f, 100, true, 1 }, 100.0f) == Queue::Add::kNoStamina);
	CHECK(both.Reserved(0) == 60.0f && both.Reserved(1) == 60.0f && both.Strikes().back().left);

	Queue heavy;
	CHECK(heavy.Push({ 1, Limb::kHead, false, 35.0f }, 100.0f) == Queue::Add::kOk);
	CHECK(heavy.Push({ 1, Limb::kHead, false, 35.0f }, 100.0f) == Queue::Add::kOk);
	CHECK(heavy.Push({ 1, Limb::kHead, false, 35.0f }, 100.0f) == Queue::Add::kNoStamina);
}

static void Hits()
{
	const Settings settings;
	// The example in docs/DESIGN.md: 100 health, 20 damage, two hits cripple the arm and take 40.
	Hit        hit{ Limb::kRightArm, Weapon::kSword, false, 20.0f, 100.0f, 100.0f, 1.0f, true, false, false };
	const auto one = Resolve(hit, settings);
	CHECK(Near(one.bodyDamage, 20.0f) && Near(one.limbLeft, 0.2f) && !one.cripples && !one.kills);
	hit.health = 80.0f;
	hit.limbLeft = one.limbLeft;
	const auto two = Resolve(hit, settings);
	CHECK(two.cripples && two.limbLeft == 0.0f && !two.sever && !two.cuts);
	hit.health = 61.0f;
	hit.limbLeft = 0.0f;
	CHECK(!Resolve(hit, settings).cripples && !Resolve(hit, settings).kills);
	hit.critical = true;
	const auto three = Resolve(hit, settings);
	CHECK(three.sever && three.kills && three.cuts && three.bodyDamage > 61.0f);

	// A killing blow leaves an unhurt arm or leg on, whatever the weapon; a head may always go.
	for (const auto limb : { Limb::kRightArm, Limb::kLeftArm, Limb::kRightLeg, Limb::kLeftLeg, Limb::kHead }) {
		Hit last{ limb, Weapon::kSword, false, 200.0f, 50.0f, 100.0f, 1.0f, true, false, false };
		for (const bool critical : { false, true }) {
			last.critical = critical;
			last.limbLeft = 1.0f;
			CHECK(Resolve(last, settings).kills && Resolve(last, settings).cuts == (limb == Limb::kHead));
			last.limbLeft = 0.99f;
			CHECK(Resolve(last, settings).kills && Resolve(last, settings).cuts);
		}
	}

	{
		Settings any;
		CHECK(any.keepUnhurt && ApplySetting(any, "bKeepUnhurt", "0") && !any.keepUnhurt);
		CHECK(Resolve({ Limb::kRightLeg, Weapon::kSword, false, 200.0f, 50.0f, 100.0f, 1.0f, true, false, false }, any).cuts);
		CHECK(any.bluntPierce == 25.0f && ApplySetting(any, "fBluntPierce", "40") && any.bluntPierce == 40.0f);
	}

	// Bosses take 1.5 times as much and live. A killing blow still takes the limb.
	auto boss = hit;
	boss.boss = true;
	CHECK(!Resolve(boss, settings).sever && !Resolve(boss, settings).kills && Near(Resolve(boss, settings).bodyDamage, 60.0f));
	boss.health = 40.0f;
	CHECK(Resolve(boss, settings).kills && Resolve(boss, settings).cuts && !Resolve(boss, settings).sever);

	auto essential = hit;
	essential.essential = true;
	essential.health = 1.0f;
	CHECK(!Resolve(essential, settings).kills && !Resolve(essential, settings).cuts && !Resolve(essential, settings).sever);

	auto off = settings;
	off.severStrikes = false;
	CHECK(!Resolve(hit, off).sever);
	off = settings;
	off.slicing = false;
	CHECK(!Resolve(hit, off).sever && !Resolve(hit, off).cuts);
	off = settings;
	off.damageMultipliers = false;
	hit.critical = false;
	CHECK(Near(Resolve(hit, off).bodyDamage, 20.0f));

	// Which weapons take a limb with a killing blow.
	const auto cuts = [&](Weapon a_weapon, bool a_critical) {
		return Resolve({ Limb::kLeftLeg, a_weapon, a_critical, 200.0f, 50.0f, 100.0f, 0.9f, true, false, false }, settings).cuts;
	};
	for (const auto weapon : { Weapon::kSword, Weapon::kGreatsword, Weapon::kWarAxe, Weapon::kBattleaxe }) {
		CHECK(cuts(weapon, false) && cuts(weapon, true));
	}
	for (const auto weapon : { Weapon::kDagger, Weapon::kBow, Weapon::kCrossbow }) {
		CHECK(!cuts(weapon, false) && cuts(weapon, true));
	}
	for (const auto weapon : { Weapon::kMace, Weapon::kWarhammer }) {
		CHECK(!cuts(weapon, false) && !cuts(weapon, true));
	}
	const auto torso = Resolve({ Limb::kTorso, Weapon::kSword, true, 200.0f, 50.0f, 100.0f, 1.0f, true, false, false }, settings);
	CHECK(torso.kills && !torso.cuts && !torso.cripples && torso.limbLeft == 1.0f);
	CHECK(!Resolve({ Limb::kHead, Weapon::kSword, true, 200.0f, 50.0f, 100.0f, 1.0f, false, false, false }, settings).cuts);
}

static void Weaknesses()
{
	PerLimb<bool> lost{};
	CHECK(WeaknessFrom(lost) == Weakness{});
	lost[Index(Limb::kLeftLeg)] = true;
	CHECK(WeaknessFrom(lost).moveSpeed == 40.0f);
	lost[Index(Limb::kRightLeg)] = true;
	CHECK(WeaknessFrom(lost).moveSpeed == 60.0f);
	lost[Index(Limb::kRightArm)] = lost[Index(Limb::kLeftArm)] = lost[Index(Limb::kHead)] = true;
	const auto all = WeaknessFrom(lost);
	CHECK(all.weaponDamage == 0.5f && all.attackSpeed == 0.75f && all.noBlock);
	const auto beast = WeaknessFrom(lost, false);
	CHECK(beast.weaponDamage == 0.5f && !beast.noBlock && beast.moveSpeed == 60.0f);

	// A human must be found by exactly the bones it always was.
	std::set<std::string> human;
	for (const auto& limb : kLimbs) {
		human.insert(limb.aimNodes[0]);
	}
	const auto person = AnatomyOf([&](const char* a_bone) { return human.contains(a_bone); });
	CHECK(person.body == Body::kPerson);
	for (std::size_t i = 0; i < kLimbCount; ++i) {
		CHECK(person.parts[i] && std::string_view(person.parts[i]->bones[0]) == kLimbs[i].aimNodes[0]);
		CHECK(LimbName(person.body, static_cast<Limb>(i)) == kLimbs[i].name);
	}
	const std::set<std::string> wolf{ "Canine_Head", "Canine_Ribcage", "Canine_RFrontLeg2", "Canine_LFrontLeg2", "Canine_RBackLeg2", "Canine_LBackLeg2" };
	const auto                  canine = AnatomyOf([&](const char* a_bone) { return wolf.contains(a_bone); });
	const auto spider = AnatomyOf([](std::string_view a_name) { return a_name == "[body]" || a_name == "NPC Head [Head]" || a_name.starts_with("Leg_") || a_name.starts_with("Arm"); });
	CHECK(spider.body == Body::kSpider && LimbName(spider.body, Limb::kRightArm) == "Front Right Legs" && LimbName(spider.body, Limb::kLeftLeg) == "Back Left Legs");
	CHECK(std::string_view(spider.parts[Index(Limb::kRightArm)]->bones[0]) == "Leg_R[02]");
	CHECK(LimbName(Body::kCrab, Limb::kLeftArm) == "Left Claw" && LimbName(Body::kSeal, Limb::kRightArm) == "Front Right Flipper" && LimbName(Body::kOther, Limb::kHead) == "Head");
	CHECK(canine.body == Body::kBeast && canine.Has(Limb::kLeftLeg) && LimbName(canine.body, Limb::kRightArm) == "Front Right Leg");
	CHECK(!AnatomyOf([](const char*) { return false; }).Has(Limb::kTorso));
}

static void Choosing()
{
	// Facing us, near and very far away.
	const PerLimb<Point> near{ { { 640, 200 }, { 640, 330 }, { 570, 340 }, { 710, 340 }, { 610, 520 }, { 670, 520 } } };
	const PerLimb<Point> far{ { { 640, 352 }, { 640, 360 }, { 637, 361 }, { 643, 361 }, { 639, 370 }, { 641, 370 } } };
	for (const auto& body : { near, far }) {
		const auto     labels = LabelLayout(body, 1.0f);
		PerLimb<bool>  all;
		all.fill(true);
		const auto from = [&](Limb a_limb, float x, float y) { return PickInDirection(labels, all, a_limb, { x, y }); };
		CHECK(from(Limb::kTorso, 0, -1) == Limb::kHead);
		CHECK(from(Limb::kTorso, -1, 0) == Limb::kRightArm);
		CHECK(from(Limb::kTorso, 1, 0) == Limb::kLeftArm);
		CHECK(from(Limb::kTorso, -1, 1) == Limb::kRightLeg);
		CHECK(from(Limb::kTorso, 1, 1) == Limb::kLeftLeg);
		CHECK(from(Limb::kRightLeg, 1, 0) == Limb::kLeftLeg);
		CHECK(from(Limb::kRightArm, 1, 0) == Limb::kTorso);
		CHECK(from(Limb::kHead, 0, 1) == Limb::kTorso);
		CHECK(!from(Limb::kHead, 0, -1) && !from(Limb::kTorso, 0, 0));
		all[Index(Limb::kHead)] = false;
		CHECK(!from(Limb::kTorso, 0, -1));
		for (std::size_t a = 0; a < kLimbCount; ++a) {
			for (std::size_t b = a + 1; b < kLimbCount; ++b) {
				CHECK(std::fabs(labels[a].x - labels[b].x) >= 95.0f || std::fabs(labels[a].y - labels[b].y) >= 40.0f);
			}
		}
	}
	// An enemy at the very bottom of the screen, like in the first test game: nothing may overlap.
	{
		const PerLimb<Point> low{ { { 640, 760 }, { 640, 770 }, { 637, 771 }, { 643, 771 }, { 639, 790 }, { 641, 790 } } };
		const auto           fitted = FitLabels(LabelLayout(low, 1.25f), { 90, 130 }, { 1190, 530 });
		for (std::size_t a = 0; a < kLimbCount; ++a) {
			CHECK(fitted[a].x >= 90 && fitted[a].x <= 1190 && fitted[a].y >= 130 && fitted[a].y <= 530);
			for (std::size_t b = a + 1; b < kLimbCount; ++b) {
				CHECK(std::fabs(fitted[a].x - fitted[b].x) >= 162.0f || std::fabs(fitted[a].y - fitted[b].y) >= 67.0f);
			}
		}
	}
	CHECK(std::fabs(ArmorStops(100.0f, 0.12f, 0.12f, 80.0f) - 24.0f) < 0.01f && ArmorStops(2000.0f, 0.12f, 0.12f, 80.0f) == 80.0f && ArmorStops(-50.0f, 0.0f, 0.12f, 80.0f) == 0.0f);
	{
		const auto full = LimbArmor(60.0f, 0.0f, { 15, 25, 10, 10, 0 });
		CHECK(std::ranges::all_of(full, [](float a) { return std::fabs(a - 60.0f) < 0.1f; }));
		const auto bare = LimbArmor(90.0f, 0.0f, { 0, 25, 10, 10, 0 });  // twice as good through skill
		CHECK(bare[0] == 0.0f && std::fabs(bare[Index(Limb::kTorso)] - 120.0f) < 0.1f);
		const auto skin = LimbArmor(25.0f, 25.0f, {});
		CHECK(skin[0] == 25.0f && skin[5] == 25.0f && LimbArmor(0.0f, 0.0f, { 15, 0, 0, 0, 0 })[0] == 0.0f);
		CHECK(ResistText("Fire", SpellShare(50.0f, 0.0f)) == "Resists Fire 50%" && ResistText("Fire", SpellShare(-50.0f, 0.0f)) == "Weak to Fire 50%");
		CHECK(ResistText("Frost", SpellShare(100.0f, 0.0f)) == "Immune to Frost" && ResistText("Frost", SpellShare(120.0f, 20.0f)) == "Immune to Frost");
		CHECK(ResistText("Shock", SpellShare(50.0f, 50.0f)) == "Resists Shock 75%" && ResistText("Shock", SpellShare(0.0f, 0.0f)).empty());
		const auto shown = ShownArmor(120.0f, 0.0f, { 0, 25, 7, 10, 20 });
		CHECK(shown[Index(Limb::kHead)] == 0.0f && shown[Index(Limb::kTorso)] == 25.0f && shown[Index(Limb::kRightArm)] == 7.0f && shown[Index(Limb::kLeftArm)] == 27.0f && shown[Index(Limb::kLeftLeg)] == 10.0f);
		CHECK(ShownArmor(60.0f, 40.0f, { 0, 25, 7, 10, 0 })[Index(Limb::kRightArm)] == 47.0f && ShownArmor(25.0f, 0.0f, {})[0] == 25.0f);
		const auto guard = LimbArmor(80.0f, 0.0f, { 15, 25, 10, 10, 20 });
		CHECK(guard[Index(Limb::kLeftArm)] > guard[Index(Limb::kRightArm)] && guard[Index(Limb::kTorso)] > guard[Index(Limb::kHead)]);
		CHECK(std::fabs(ArmorCorrection(0.0f, 20.0f) - 1.25f) < 0.001f && ArmorCorrection(20.0f, 20.0f) == 1.0f && ArmorCorrection(40.0f, 20.0f) < 1.0f);
		// Maces and warhammers ignore a quarter of the armor, everything else nothing.
		CHECK(Near(StopsAgainst(40.0f, Weapon::kMace, 25.0f), 30.0f) && Near(StopsAgainst(40.0f, Weapon::kWarhammer, 25.0f), 30.0f));
		CHECK(StopsAgainst(40.0f, Weapon::kSword, 25.0f) == 40.0f && StopsAgainst(40.0f, Weapon::kSpell, 25.0f) == 40.0f && StopsAgainst(40.0f, Weapon::kMace, 0.0f) == 40.0f);
		CHECK(Near(0.6f * BluntCorrection(40.0f, 40.0f, 0.6f, 25.0f), 0.7f));    // no perk
		CHECK(Near(0.7f * BluntCorrection(40.0f, 40.0f, 0.7f, 25.0f), 0.775f));  // with Skyrim's own perks: 25%
		CHECK(Near(0.8f * BluntCorrection(40.0f, 40.0f, 0.8f, 25.0f), 0.85f));   // 50%
		CHECK(Near(0.9f * BluntCorrection(40.0f, 40.0f, 0.9f, 25.0f), 0.925f));  // 75%
		CHECK(Near(BluntCorrection(40.0f, 40.0f, 1.0f, 25.0f), 1.0f));           // one that ignores it all
		CHECK(Near(BluntCorrection(40.0f, 40.0f, 0.6f, 0.0f), 1.0f) && Near(BluntCorrection(0.0f, 0.0f, 1.0f, 25.0f), 1.0f));
		CHECK(Near(0.3f * BluntCorrection(40.0f, 40.0f, 0.3f, 25.0f), 0.35f));   // blocked: still only half gets through
		for (const float here : { 0.0f, 30.0f, 80.0f }) {
			for (const float overall : { 0.0f, 30.0f, 80.0f }) {
				for (const float pierce : { 0.0f, 25.0f, 100.0f }) {
					for (float share = 1.0f - overall / 100.0f; share <= 1.001f; share += 0.05f) {
						CHECK(share * BluntCorrection(here, overall, share, pierce) <= 1.001f);  // never more than without armor
					}
				}
			}
		}
	}
	{
		Settings real;
		CHECK(CutsWith(Weapon::kBow, real).onCritical && !CutsWith(Weapon::kMace, real).onKill && !CutsWith(Weapon::kWarhammer, real).onCritical && !CutsWith(Weapon::kSpell, real).onCritical);
		CHECK(ApplySetting(real, "bRealisticCuts", "1") && !CutsWith(Weapon::kBow, real).onCritical && !CutsWith(Weapon::kCrossbow, real).onCritical && !CutsWith(Weapon::kDagger, real).onCritical);
		CHECK(CutsWith(Weapon::kSword, real).onKill && CutsWith(Weapon::kBattleaxe, real).onCritical);
	}
	// Colours: silver unless the file says otherwise, and never too dark to see.
	{
		Settings look;
		CHECK(PaletteFor(look).base == 0xD6DBE1 && PaletteFor(look).bright == 0xFFFFFF);
		CHECK(ApplySetting(look, "iColor", "1") && PaletteFor(look).base == 0x14FF17);
		CHECK(ApplySetting(look, "iColor", "9") && look.color == 4 && ApplySetting(look, "fColorRed", "255") && ApplySetting(look, "fColorGreen", "0") && ApplySetting(look, "fColorBlue", "300"));
		CHECK(PaletteFor(look).base == 0xFF00FF);
		look.colorRed = look.colorGreen = look.colorBlue = 0.0f;
		CHECK(PaletteFor(look).base == 0x787878);
	}
	// A critical called while the strikes play lands on the next one, once.
	{
		Queue queue;
		CHECK(!queue.MakeNextCritical());
		CHECK(queue.Push({ 1, Limb::kHead, false, 10.0f, 40 }, 100.0f) == Queue::Add::kOk && queue.Push({ 1, Limb::kTorso, false, 10.0f, 60 }, 100.0f) == Queue::Add::kOk);
		CHECK(queue.MakeNextCritical() && queue.Criticals() == 1);
		const auto first = queue.Take();
		const auto second = queue.Take();
		CHECK(first && first->limb == Limb::kHead && first->critical && first->chance == 100 && second && second->limb == Limb::kTorso && !second->critical && !queue.Take());
	}
	// A new character with 100 stamina gets a few strikes, a master many.
	{
		const auto strikes = [](Weapon a_weapon, float a_skill, float a_stamina) { return static_cast<int>(a_stamina / StrikeCost(a_weapon, a_skill)); };
		CHECK(strikes(Weapon::kSword, 15, 100) == 3 && strikes(Weapon::kWarAxe, 15, 100) == 3 && strikes(Weapon::kDagger, 15, 100) == 4);
		CHECK(strikes(Weapon::kBow, 15, 100) == 2 && strikes(Weapon::kBattleaxe, 15, 100) == 2 && strikes(Weapon::kGreatsword, 15, 100) == 2);
		CHECK(strikes(Weapon::kBow, 50, 150) == 5 && strikes(Weapon::kSword, 100, 200) == 12);
		CHECK(StoredCriticals(15) == 1 && StoredCriticals(50) == 2 && StoredCriticals(100) == 2 && SecondWindChance(15) == 0 && SecondWindChance(95) == 35);
		CHECK(FocusedChance(46, 5, 2, 95) == 56 && FocusedChance(94, 10, 3, 95) == 95 && FocusedChance(0, 10, 3, 95) == 0 && FocusedChance(46, 0, 3, 95) == 46);
	}
	// The camera looks where it should, with its head up.
	{
		for (const Vector way : { Vector{ 0, 1, 0 }, Vector{ 3, -4, 2 }, Vector{ -1, 0.2f, -5 }, Vector{ 0.1f, -1, 0 }, Vector{ -2, -1, 0.5f } }) {
			const auto axes = LookAxes(way);
			CHECK(axes.has_value());
			const auto& m = *axes;
			const auto  dot = [&](int a, int b) { return m[0][a] * m[0][b] + m[1][a] * m[1][b] + m[2][a] * m[2][b]; };
			for (int a = 0; a < 3; ++a) {
				for (int b = 0; b < 3; ++b) {
					CHECK(std::fabs(dot(a, b) - (a == b ? 1.0f : 0.0f)) < 0.001f);
				}
			}
			// Turned back into rows the way the game does it, it must be the same rotation.
			const auto  q = ToQuaternion(m);
			const float w = q[0], x = q[1], y = q[2], z = q[3];
			const float back[3][3]{ { 1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y) }, { 2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x) },
				{ 2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y) } };
			for (int a = 0; a < 3; ++a) {
				for (int b = 0; b < 3; ++b) {
					CHECK(std::fabs(back[a][b] - m[a][b]) < 0.001f);
				}
			}
			CHECK(m[0][1] * way.x + m[1][1] * way.y + m[2][1] * way.z > 0.0f && m[2][2] > 0.0f && std::fabs(m[2][0]) < 0.001f);
		}
		const auto north = LookAxes({ 0, 1, 0 });
		CHECK((*north)[0][0] == 1.0f && (*north)[1][1] == 1.0f && (*north)[2][2] == 1.0f && !LookAxes({ 0, 0, 1 }));
	}
	// The camera settles and then stays put while the enemy only sways.
	{
		Steady steady;
		steady.Start();
		CHECK(steady.ShouldTurn(30.0f) && steady.ShouldTurn(2.0f) && !steady.ShouldTurn(0.4f));
		CHECK(!steady.ShouldTurn(1.0f) && !steady.ShouldTurn(3.5f) && steady.ShouldTurn(5.0f));
	}
	// Seen from behind, their right arm is on our right.
	auto back = near;
	std::swap(back[Index(Limb::kRightArm)], back[Index(Limb::kLeftArm)]);
	const auto labels = LabelLayout(back, 1.0f);
	CHECK(labels[Index(Limb::kRightArm)].x > labels[Index(Limb::kLeftArm)].x);
}

static void Time()
{
	TimeOwner owner;
	CHECK(!owner.Release(1.0f));
	CHECK(owner.Take(1.0f, 0.1f) == 0.1f && owner.Owned());
	CHECK(owner.Take(0.1f, 0.25f) == 0.25f);
	CHECK(!owner.Refresh(0.25f));
	CHECK(owner.Release(0.25f) == 1.0f && !owner.Owned());
	// Someone else is slowing time: leave it alone.
	CHECK(!owner.Take(0.5f, 0.1f) && !owner.Owned());
	// Someone else takes over while we hold it: let go and do not touch it.
	CHECK(owner.Take(1.0f, 0.0f) == 0.0f);
	CHECK(owner.Refresh(0.3f) && !owner.Owned() && !owner.Release(0.3f));
	// A killmove resets the speed to normal: we may take it again.
	CHECK(owner.Take(1.0f, 0.1f) && owner.Refresh(1.0f) && owner.Take(1.0f, 0.1f));
}

static void SettingsFile()
{
	std::vector<std::string> problems;
	Settings                 settings;
	{
		CHECK(Near(CriticalPerHit(100.0f, 100.0f), 20.0f) && Near(CriticalPerHit(15.0f, 100.0f), 7.25f) && CriticalPerHit(50.0f, 0.0f) == 0.0f);
		const auto swing = PaceFor(Moment::kSwing, 0.50f);
		CHECK(swing.you == 1.0f && Near(swing.target * 0.50f, 0.35f) && swing.others == 1.0f);
		CHECK(PaceFor(Moment::kPair, 0.50f).you == PaceFor(Moment::kPair, 0.50f).target);
		CHECK(PaceFor(Moment::kDraw, 0.50f).you == 1.0f && Near(PaceFor(Moment::kDraw, 0.50f).target * 0.50f, 0.05f));
		CHECK(std::fabs(PaceFor(Moment::kChoosing, 0.10f).target * 0.10f - 0.04f) < 0.001f && PaceFor(Moment::kChoosing, 0.30f).you == 1.0f);
		for (const float speed : { 0.0f, 0.1f, 0.5f, 0.75f, 1.0f }) {
			for (const auto moment : { Moment::kSwing, Moment::kDraw, Moment::kFlight, Moment::kAfter, Moment::kImpact }) {
				const auto pace = PaceFor(moment, speed);
				CHECK(pace.you == 1.0f && pace.others == 1.0f && pace.target > 0.0f && pace.target <= 1.0f);
			}
		}
	}

	std::istringstream       menu("\xEF\xBB\xBF[Time]\r\nfSlowSpeed = 0.25\r\nbStopTime = 1\r\n[Keys]\niKeyEnter=258 ; mouse\niPadCancel = -1\niFinisherWhen = 2\n");
	ReadSettings(menu, settings, problems);
	CHECK(problems.empty() && settings.slowSpeed == 0.25f && settings.stopTime && settings.keyEnter == 258);
	CHECK(settings.padCancel == kNoKey && settings.finisherWhen == 2 && settings.keyExecute == Settings{}.keyExecute);

	std::istringstream bad("iKeyEnter = 0\niKeyAdd = 999\nfSlowSpeed = fast\nnonsense\niUnknown = 3\nfSlowSpeed = 9\nfStaminaCost = nan\n");
	Settings           after;
	ReadSettings(bad, after, problems);
	CHECK(problems.size() == 6 && after.keyEnter == Settings{}.keyEnter && after.keyAdd == Settings{}.keyAdd);
	CHECK(after.slowSpeed == 0.5f && after.staminaCost == 1.0f);

	CHECK(KeyName(47) == "V" && KeyName(18) == "E" && KeyName(30) == "A" && KeyName(32) == "D" && KeyName(68) == "F10");
	CHECK(KeyName(256) == "LMB" && KeyName(267) == "D-pad down" && KeyName(276) == "A" && KeyName(281) == "RT" && KeyName(279) == "Y");

	PerLimb<bool> all;
	all.fill(true);
	CHECK(StepLimb(all, Limb::kHead, 1) == Limb::kTorso && StepLimb(all, Limb::kHead, -1) == Limb::kLeftLeg && StepLimb(all, Limb::kLeftLeg, 1) == Limb::kHead);
	all[Index(Limb::kTorso)] = false;
	CHECK(StepLimb(all, Limb::kHead, 1) == Limb::kRightArm && StepLimb(all, Limb::kHead, 0) == Limb::kHead && StepLimb({}, Limb::kHead, 1) == Limb::kHead);
	CHECK(KeyName(Settings{}.padCritical) == "X" && KeyName(Settings{}.keyCancel) == "Tab");

	// No key does two jobs.
	std::set<std::int32_t> used;
	for (const auto& [name, member] : kKeySettings) {
		CHECK(used.insert(Settings{}.*member).second);
	}
}

static void Cuts()
{
	for (std::size_t chosen = 0; chosen < kLimbCount; ++chosen) {
		const auto limb = static_cast<Limb>(chosen);
		CHECK(Classify(limb, {}, false) == CutResult::kNothing);
		for (std::size_t lost = 0; lost < kLimbCount; ++lost) {
			PerLimb<bool> cut{};
			cut[lost] = true;
			CHECK(Classify(limb, cut, true) == (lost == chosen ? CutResult::kRight : CutResult::kWrong));
			cut[chosen] = true;  // the right limb plus an extra one is still a failure
			CHECK(Classify(limb, cut, true) == (lost == chosen ? CutResult::kRight : CutResult::kWrong));
		}
	}
	CHECK(Classify(Limb::kHead, {}, true) == CutResult::kRight);
	CHECK(Classify(Limb::kLeftArm, {}, true) == CutResult::kWrong);
}

static void Forecast()
{
	Settings half;
	half.damageDone = 0.5f;
	Outlook weak{ 100.0f, {} };
	weak.limbs.fill(1.0f);
	Hit     blow;
	blow.weapon = Weapon::kSword;
	blow.damage = 20.0f;
	blow.maxHealth = 100.0f;
	CHECK(Expect(weak, blow, half) == 10.0f && weak.health == 90.0f);
	CHECK(ApplySetting(half, "bKillMoves", "0") && !half.killMoves && ApplySetting(half, "fMaxStrikes", "3") && half.maxStrikes == 3.0f);

	Settings settings;
	Outlook  outlook{ 100.0f, {} };
	outlook.limbs.fill(1.0f);
	Hit hit;
	hit.weapon = Weapon::kSword;
	hit.damage = 20.0f;
	hit.maxHealth = 100.0f;
	hit.limb = Limb::kHead;
	CHECK(Expect(outlook, hit, settings) == 30.0f && outlook.health == 70.0f && outlook.limbs[Index(Limb::kHead)] == 0.0f);
	hit.limb = Limb::kTorso;
	CHECK(Expect(outlook, hit, settings) == 20.0f && outlook.health == 50.0f && outlook.limbs[Index(Limb::kTorso)] == 1.0f);
	// A severing critical takes exactly what is left.
	hit.limb = Limb::kHead;
	hit.critical = hit.cutAllowed = true;
	CHECK(Expect(outlook, hit, settings) == 50.0f && outlook.health == 0.0f);
}

static void Languages()
{
	using namespace VATS;
	CHECK(WordKey("Too Far Away") == "$SkyVATS_TooFarAway" && WordKey("{} Crippled") == "$SkyVATS_NCrippled" && WordKey("Skyrim's own") == "$SkyVATS_SkyrimsOwn" && WordKey("{:.2g}x Damage") == "$SkyVATS_NXDamage");
	CHECK(WordKey(std::string(200, 'a')).size() == 69);
	CHECK(T("Miss") == "Miss" && T("{} of {} Strikes Hit", 2, 3) == "2 of 3 Strikes Hit");
	std::string file{ "\xFF\xFE" };
	for (const char16_t c : std::u16string(u"$SkyVATS_Miss\tПромах\r\n$SkyVATS_NCrippled\t損傷：{}\r\nnothing\r\n$SkyVATS_NOfNStrikesHit\t{1}/{0}\n$SkyVATS_NHit\t{} {} {\r\n$SkyVATS_Head\t\U0001F600")) {
		file += { static_cast<char>(c & 0xFF), static_cast<char>(c >> 8) };
	}
	CHECK(ReadWords(file) == 5);
	CHECK(T("Miss") == "Промах" && T("{} Crippled", "X") == "損傷：X" && T("{} of {} Strikes Hit", 2, 3) == "3/2" && T("Head") == "\xF0\x9F\x98\x80");
	CHECK(T("{} Hit", "X") == "X Hit");  // a broken translation falls back to English
	CHECK(Letters("abc") == 3.0f && Letters("損傷") == 4.0f && Fit(10.0f, "abcd", 2.0f) == 5.0f && Fit(10.0f, "ab", 2.0f) == 10.0f);
	CHECK(ReadWords("") == 0 && T("Miss") == "Miss");
}

int main()
{
	Forecast();
	Limbs();
	Odds();
	QueueRules();
	Hits();
	Weaknesses();
	Choosing();
	Time();
	SettingsFile();
	Cuts();
	Languages();
	std::cout << (failures ? "FAILED: " + std::to_string(failures) : std::string("all core tests passed")) << "\n";
	return failures ? 1 : 0;
}
