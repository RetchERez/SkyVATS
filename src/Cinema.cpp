// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Cinema.h"

#include "Game.h"

namespace VATS::Cinema
{
	namespace
	{
		constexpr float kLookAgain = 0.2f;  // seconds between checks that nothing blocks the view

		enum class Angle
		{
			kShoulder,  // behind the player
			kSide,      // both fighters from the side
			kHero,      // low, looking back at the player
			kVictim,    // past the enemy, towards the player
			kArrow,     // behind the arrow
			kImpact     // close on the limb that was hit
		};

		struct View
		{
			RE::NiPoint3 from;
			RE::NiPoint3 at;
		};

		bool                active = false;
		bool                blocked = false;
		int                 strike = 0;
		bool                wasArrow = false;
		Angle               angle = Angle::kShoulder;
		float               side = 1.0f;
		float               time = 0.0f;
		float               sinceCheck = 0.0f;
		bool                wasHit = false;
		RE::NiPoint3        arrowAt;
		std::optional<Pose> pose;
		bool                checked = false;

		// How far a big body reaches beyond that of a person, so the camera is not put inside it.
		float Bulk(RE::Actor* a_target)
		{
			const auto anatomy = Game::AnatomyOf(a_target);
			float      most = 0.0f;
			for (std::size_t i = 0; i < Core::kLimbCount; ++i) {
				if (anatomy.Has(static_cast<Core::Limb>(i))) {
					const auto out = Game::LimbPosition(a_target, static_cast<Core::Limb>(i)) - a_target->GetPosition();
					most = std::max(most, std::hypot(out.x, out.y));
				}
			}
			return std::clamp(most - 45.0f, 0.0f, 400.0f);
		}

		std::optional<View> Place(const Scene& a_scene, Angle a_angle, float a_side)
		{
			const auto   player = a_scene.player->GetPosition();
			const auto   target = a_scene.target->GetPosition();
			const auto   limb = Game::LimbPosition(a_scene.target.get(), a_scene.limb);
			RE::NiPoint3 way = target - player;
			way.z = 0.0f;
			const float distance = way.Length();
			if (distance < 20.0f) {
				return std::nullopt;
			}
			way /= distance;
			const RE::NiPoint3 right{ way.y * a_side, -way.x * a_side, 0.0f };
			const RE::NiPoint3 up{ 0.0f, 0.0f, 1.0f };
			const float        drift = std::min(time, 6.0f) * 6.0f;  // never quite still
			const float        bulk = Bulk(a_scene.target.get());

			switch (a_angle) {
			case Angle::kShoulder:
				return View{ player - way * (95.0f - drift) + right * 48.0f + up * 125.0f, limb };
			case Angle::kSide:
				if (distance > 700.0f) {
					return std::nullopt;  // both would be tiny
				}
				return View{ (player + target) * 0.5f + right * (std::max(185.0f + bulk, distance * 0.75f) - drift) - way * 40.0f + up * 60.0f, (player + target) * 0.5f + up * 90.0f };
			case Angle::kHero:
				if (distance < 260.0f) {
					return std::nullopt;  // the enemy stands there
				}
				return View{ player + way * (170.0f - drift) + right * 70.0f + up * 60.0f, player + up * 100.0f };
			case Angle::kVictim:
				return View{ target + way * (95.0f + bulk - drift) + right * (60.0f + bulk * 0.8f) + up * (80.0f + bulk * 0.3f), player + up * 100.0f };
			case Angle::kImpact:
				return View{ limb - way * 45.0f + right * (105.0f + bulk * 0.6f - drift) + up * 25.0f, limb };
			case Angle::kArrow:
				{
					auto        line = limb - arrowAt;
					const float left = line.Length();
					if (left > 1.0f) {
						line /= left;
					} else {
						line = way;
					}
					// Stay a few steps short of the enemy, so the hit can be seen.
					const auto from = left > 100.0f ? arrowAt - line * 75.0f : limb - way * 175.0f;
					return View{ from + right * 14.0f + up * 14.0f, limb };
				}
			}
			return std::nullopt;
		}

		bool IsFree(const Scene& a_scene, const View& a_view)
		{
			auto        back = a_view.from - a_view.at;
			const float length = back.Length();
			if (length < 40.0f) {
				return false;
			}
			// A little further back too, so the view does not poke into a wall.
			return Game::ClearLine(a_view.at, a_view.from + back * (15.0f / length), a_scene.player.get(), a_scene.target.get());
		}

		// Finds an angle for this strike, starting with a different one each time.
		void Choose(const Scene& a_scene)
		{
			constexpr std::array ranged{ Angle::kHero, Angle::kShoulder, Angle::kSide, Angle::kVictim };
			constexpr std::array melee{ Angle::kSide, Angle::kVictim, Angle::kShoulder };
			const auto           pick = [&](const auto& a_angles) {
				for (std::size_t i = 0; i < a_angles.size() * 2; ++i) {
					const auto  next = a_angles[(static_cast<std::size_t>(a_scene.strike) + i / 2) % a_angles.size()];
					const float which = (a_scene.strike + static_cast<int>(i)) % 2 == 0 ? 1.0f : -1.0f;
					const auto  view = Place(a_scene, next, which);
					if (view && IsFree(a_scene, *view)) {
						angle = next;
						side = which;
						return true;
					}
				}
				return false;
			};
			time = 0.0f;
			blocked = !(a_scene.ranged ? pick(ranged) : pick(melee));
			checked = false;
			SKSE::log::info("camera for strike {}: {}", a_scene.strike, blocked ? "no free angle, normal view" : std::format("angle {}", static_cast<int>(angle)));
		}

		std::optional<Pose> MakePose(const View& a_view)
		{
			const auto line = a_view.at - a_view.from;
			const auto axes = Core::LookAxes({ line.x, line.y, line.z });
			if (!axes) {
				return std::nullopt;
			}
			const auto q = Core::ToQuaternion(*axes);
			return Pose{ a_view.from, { q[0], q[1], q[2], q[3] } };
		}
	}

	const std::optional<Pose>& Current() { return pose; }

	void Settle(RE::NiNode* a_root)
	{
		const auto* eye = RE::Main::WorldRootCamera();
		if (!pose || !a_root || !eye) {
			return;
		}
		// The game has set the new place but not yet worked out where that puts the eye.
		RE::NiUpdateData data{ .time = 0.0f, .flags = RE::NiUpdateData::Flag::kDirty };
		a_root->Update(data);
		const auto off = pose->from - eye->world.translate;
		if (off.Length() > 0.5f) {
			a_root->local.translate += off;
			a_root->Update(data);
		}
		// Once for each strike, a moment after the cut to a new angle.
		if (!checked && time >= 0.3f) {
			checked = true;
			RE::NiMatrix3 wanted;
			pose->turn.ToRotation(wanted);
			const auto& is = eye->world.rotate.entry;
			SKSE::log::info("camera check: moved by ({:.0f}, {:.0f}, {:.0f}), now {:.1f} units from its place, looking {:.2f} the right way (1.00 is exact)", off.x, off.y, off.z,
				eye->world.translate.GetDistance(pose->from), wanted.entry[0][1] * is[0][0] + wanted.entry[1][1] * is[1][0] + wanted.entry[2][1] * is[2][0]);
		}
	}

	void Update(const std::optional<Scene>& a_scene)
	{
		if (pose && !checked && time > 1.0f) {
			checked = true;
			SKSE::log::warn("camera check: the correction did not run");
		}
		pose.reset();
		using Clock = std::chrono::steady_clock;
		static auto before = Clock::now();
		const auto  now = Clock::now();
		const float delta = std::clamp(std::chrono::duration<float>(now - std::exchange(before, now)).count(), 0.0f, 0.1f);

		if (!a_scene || !a_scene->player || !a_scene->target || !a_scene->player->Is3DLoaded() || !a_scene->target->Is3DLoaded()) {
			active = false;
			return;
		}
		const auto& scene = *a_scene;
		if (!std::exchange(active, true) || strike != scene.strike) {
			strike = scene.strike;
			wasArrow = false;
			wasHit = false;
			sinceCheck = 0.0f;
			Choose(scene);
		}
		time += delta;
		sinceCheck += delta;

		if (scene.flying && scene.arrow != 0) {
			if (const auto* arrow = RE::TESForm::LookupByID<RE::TESObjectREFR>(scene.arrow)) {
				arrowAt = arrow->GetPosition();
				if (!std::exchange(wasArrow, true)) {
					angle = Angle::kArrow;
					blocked = false;
					sinceCheck = kLookAgain;
				}
			}
		}

		// Arrows are already followed to the limb; a blade gets a cut to a close-up.
		if (scene.hit && !std::exchange(wasHit, true) && angle != Angle::kArrow) {
			for (const float which : { side, -side }) {
				time = 0.0f;
				const auto close = Place(scene, Angle::kImpact, which);
				if (close && IsFree(scene, *close)) {
					angle = Angle::kImpact;
					side = which;
					blocked = false;
					break;
				}
			}
		}

		auto view = Place(scene, angle, side);
		if (view && sinceCheck >= kLookAgain) {
			sinceCheck = 0.0f;
			if (!blocked && !IsFree(scene, *view)) {
				if (angle == Angle::kArrow || angle == Angle::kImpact) {
					blocked = true;
				} else {
					Choose(scene);
					view = Place(scene, angle, side);
				}
			}
		}
		if (view && !blocked) {
			pose = MakePose(*view);
		}
	}
}
