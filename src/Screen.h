#pragma once

#include "Bodies.h"
#include "Core.h"

// Draws the targeting screen inside the game's own HUD.
namespace VATS::Screen
{
	struct LimbView
	{
		bool        shown{ false };
		bool        usable{ false };
		bool        crippled{ false };
		bool        severs{ false };
		int         chance{ 0 };
		int         armor{ 0 };
		float       left{ 1.0f };
		float       after{ 1.0f };  // what the chosen strikes should leave of it
		int         damage{ 0 };    // one strike here should take this much health; 0 is not shown
		std::size_t queued{ 0 };
		Core::Point point;  // on the body, 0 to 1
	};

	struct View
	{
		std::string              title;
		std::string              status;  // one line under the title
		std::string              hints;
		std::vector<std::string> queue;
		Core::PerLimb<LimbView>  limbs;
		Core::Body               body{ Core::Body::kPerson };  // decides what the limbs are called
		Core::Limb               selected{ Core::Limb::kTorso };
		bool                     showChances{ true };
		bool                     showMeters{ true };
		bool                     playing{ false };  // the strikes are running; only the list of them is shown
		float                    health{ 0.0f };    // shares, 0 to 1
		float                    healthAfter{ 2.0f };  // if every chosen strike hits, and one more at the selected limb
		int                      total{ 0 };           // and the damage they do
		bool                     kills{ false };
		float                    critical{ 0.0f };
		int                      armor{ -1 };       // the enemy's rating; below 0 is not shown
		std::string              resists;           // to the spell in hand
		int                      armorStops{ 0 };   // percent of your damage it takes away
		bool                     limbArmor{ false };  // the limbs differ, so each shows its own
		bool                     criticalArmed{ false };
		int                      criticals{ 0 };  // ready to use
		std::size_t              most{ 0 };       // strikes the player's stamina allows
	};

	void Draw(RE::GFxMovieView* a_movie, const View& a_view);
	void DrawMessage(RE::GFxMovieView* a_movie, const std::string& a_text);
	void Hide();
	void Forget();  // the HUD was rebuilt

	// Where the labels stand, in screen units. Used to pick a limb by direction.
	Core::PerLimb<Core::Point> Labels();
}
