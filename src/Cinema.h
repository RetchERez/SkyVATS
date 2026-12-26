#pragma once

#include "Core.h"

// The camera while strikes play. It only moves the view; aiming never depends on it.
namespace VATS::Cinema
{
	struct Scene
	{
		RE::NiPointer<RE::Actor> player;
		RE::NiPointer<RE::Actor> target;
		Core::Limb               limb{};
		RE::FormID               arrow{ 0 };
		int                      strike{ 0 };  // counts up, so each strike gets its own angle
		bool                     flying{ false };
		bool                     hit{ false };  // it just landed
		bool                     ranged{ false };
	};

	struct Pose
	{
		RE::NiPoint3     from;
		RE::NiQuaternion turn;
	};

	// Called once a frame. Without a scene, or with no free angle, there is no pose and the game's own view stays.
	void                       Update(const std::optional<Scene>& a_scene);
	const std::optional<Pose>& Current();
	// Called after the game has placed its camera: it ends up some way off, so this puts it exactly on the pose.
	void                       Settle(RE::NiNode* a_root);
}
