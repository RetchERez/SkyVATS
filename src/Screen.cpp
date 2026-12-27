#include "Screen.h"

#include "Settings.h"

namespace VATS::Screen
{
	namespace
	{
		constexpr int kDepth = 7331;
		constexpr int kBlack = 0x000000;

		enum Field : std::size_t
		{
			kFirstLimb = 0,
			kTitle = Core::kLimbCount,
			kStatus,
			kHints,
			kQueue,
			kCritical,
			kArmor,
			kDamage,
			kFirstTag,  // CRIPPLED or SEVER, in place of the limb's bar
			kFirstArmor = kFirstTag + Core::kLimbCount,
			kFields = kFirstArmor + Core::kLimbCount
		};

		RE::GFxMovieView*                  owner = nullptr;
		// Never destroyed: they belong to the HUD, which may be gone before us.
		// Kept in plain storage: "new" would use the game's memory, which is not there yet when we load.
		template <class T>
		union Undying
		{
			Undying() :
				value() {}
			~Undying() {}
			T value;
		};
		Undying<RE::GFxValue>                      clipStorage;
		Undying<std::array<RE::GFxValue, kFields>> fieldStorage;
		auto&                                      clip = clipStorage.value;
		auto&                                      fields = fieldStorage.value;
		Core::Palette                      ink = Core::PaletteFor({});  // the player's colour
		std::array<std::string, kFields>   texts;
		std::string                        font;
		Core::PerLimb<Core::Point>         labels{};
		bool                               visible = false;
		bool                               ready = false;
		std::chrono::steady_clock::time_point opened;  // for the quick fade in
		std::set<std::string>              hiddenClips;  // parts of the HUD we switched off
		std::recursive_mutex               lock;  // drawing happens on the HUD's own thread

		std::string Escape(std::string_view a_text)
		{
			std::string out;
			for (const char c : a_text) {
				switch (c) {
				case '<': out += "&lt;"; break;
				case '>': out += "&gt;"; break;
				case '&': out += "&amp;"; break;
				default: out += c; break;
				}
			}
			return out;
		}

		std::string Styled(std::string_view a_text, int a_color, float a_size)
		{
			return std::format("<font face='{}' size='{}' color='#{:06X}'>{}</font>", font, static_cast<int>(std::lround(a_size * GetSettings().textSize)), a_color, a_text);
		}

		bool Create(RE::GFxMovieView* a_movie)
		{
			if (owner == a_movie) {
				return ready;
			}
			Forget();
			owner = a_movie;
			RE::GFxValue root;
			if (!a_movie->GetVariable(&root, "_root") || !root.IsDisplayObject() || !root.CreateEmptyMovieClip(&clip, "SkyVATS", kDepth) || !clip.IsDisplayObject()) {
				SKSE::log::error("could not add the targeting screen to the HUD");
				return false;
			}

			// Use the same font as the HUD's own "press E to..." line.
			font = "$EverywhereMediumFont";
			bool         embed = true;
			RE::GFxValue sample, format, value;
			if (a_movie->GetVariable(&sample, "_root.HUDMovieBaseInstance.RolloverText") && sample.IsDisplayObject()) {
				if (sample.Invoke("getTextFormat", &format) && format.IsObject() && format.GetMember("font", &value) && value.IsString() && *value.GetString()) {
					font = value.GetString();
				}
				if (sample.GetMember("embedFonts", &value) && value.IsBool()) {
					embed = value.GetBool();
				}
			}

			for (std::size_t i = 0; i < kFields; ++i) {
				const auto name = std::format("text{}", i);
				const std::array<RE::GFxValue, 6> args{ RE::GFxValue(name.c_str()), static_cast<double>(i + 10), 0.0, 0.0, 400.0, 60.0 };
				clip.Invoke("createTextField", nullptr, args);
				auto& field = fields[i];
				if (!clip.GetMember(name.c_str(), &field) || !field.IsDisplayObject()) {
					SKSE::log::error("could not make text field {}", i);
					return false;
				}
				field.SetMember("html", true);
				field.SetMember("multiline", true);
				field.SetMember("wordWrap", false);
				field.SetMember("selectable", false);
				field.SetMember("embedFonts", embed);
			}

			// The log then shows whether the font really has letters in it.
			fields[0].SetTextHTML(Styled("50% Head", ink.bright, 20.0f).c_str());
			RE::GFxValue width;
			fields[0].GetMember("textWidth", &width);
			fields[0].SetTextHTML("");
			SKSE::log::info("targeting screen ready: font \"{}\", embedded {}, sample text is {:.0f} wide", font, embed, width.IsNumber() ? width.GetNumber() : -1.0);
			ready = true;
			return true;
		}

		void SetText(std::size_t a_field, const std::string& a_html, float a_x, float a_y, float a_width, float a_height)
		{
			auto& field = fields[a_field];
			field.SetMember("_x", static_cast<double>(a_x));
			field.SetMember("_y", static_cast<double>(a_y));
			field.SetMember("_width", static_cast<double>(a_width));
			field.SetMember("_height", static_cast<double>(a_height));
			if (texts[a_field] != a_html) {
				texts[a_field] = a_html;
				field.SetTextHTML(a_html.c_str());
			}
		}

		void Box(float a_x, float a_y, float a_width, float a_height, int a_color, float a_alpha)
		{
			const auto line = [](const char* a_name, float a_px, float a_py) {
				clip.Invoke(a_name, nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_px), static_cast<double>(a_py) });
			};
			clip.Invoke("beginFill", nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_color), static_cast<double>(a_alpha) });
			line("moveTo", a_x, a_y);
			line("lineTo", a_x + a_width, a_y);
			line("lineTo", a_x + a_width, a_y + a_height);
			line("lineTo", a_x, a_y + a_height);
			line("lineTo", a_x, a_y);
			clip.Invoke("endFill");
		}

		void Line(Core::Point a_from, Core::Point a_to, float a_thick, int a_color, float a_alpha)
		{
			clip.Invoke("lineStyle", nullptr, std::array<RE::GFxValue, 3>{ static_cast<double>(a_thick), static_cast<double>(a_color), static_cast<double>(a_alpha) });
			clip.Invoke("moveTo", nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_from.x), static_cast<double>(a_from.y) });
			clip.Invoke("lineTo", nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_to.x), static_cast<double>(a_to.y) });
			clip.Invoke("lineStyle");
		}

		void Frame(float a_x, float a_y, float a_width, float a_height, float a_thick, int a_color, float a_alpha)
		{
			Box(a_x, a_y, a_width, a_thick, a_color, a_alpha);
			Box(a_x, a_y + a_height - a_thick, a_width, a_thick, a_color, a_alpha);
			Box(a_x, a_y + a_thick, a_thick, a_height - 2.0f * a_thick, a_color, a_alpha);
			Box(a_x + a_width - a_thick, a_y + a_thick, a_thick, a_height - 2.0f * a_thick, a_color, a_alpha);
		}

		// Marks what is chosen, like the brackets in Fallout 4.
		void Corners(float a_x, float a_y, float a_width, float a_height, float a_length)
		{
			constexpr float thick = 3.0f;
			for (const bool right : { false, true }) {
				for (const bool low : { false, true }) {
					Box(right ? a_x + a_width - a_length : a_x, low ? a_y + a_height - thick : a_y, a_length, thick, ink.bright, 100.0f);
					Box(right ? a_x + a_width - thick : a_x, low ? a_y + a_height - a_length : a_y + thick, thick, a_length - thick, ink.bright, 100.0f);
				}
			}
		}

		// ---- Limb symbols, drawn on a grid of 24 by 24 ----

		using Outline = std::vector<Core::Point>;

		struct Symbol
		{
			std::vector<Outline> solid;
			std::vector<Outline> gaps;  // cut out of the solid parts
			bool                 mirrored;  // the other half is the same
		};

		// The same four for every enemy, whatever it is.
		const Symbol& HeadSymbol()
		{
			static const Symbol out{ { { { 12, 1 }, { 8.6f, 2 }, { 6.4f, 5 }, { 6.2f, 9.5f }, { 7.4f, 13.5f }, { 9.4f, 16.4f }, { 9.4f, 18.4f }, { 4, 20.6f }, { 2.6f, 23.5f }, { 12, 23.5f } } }, {}, true };
			return out;
		}

		const Symbol& TorsoSymbol()
		{
			static const Symbol out{ { { { 12, 3.6f }, { 9.6f, 1.6f }, { 8.8f, 3.6f }, { 3.4f, 5.4f }, { 1.6f, 9 }, { 3, 13.4f }, { 5.6f, 11.4f }, { 6.6f, 16 }, { 5.8f, 23.5f }, { 12, 23.5f } } },
				{ { { 11.5f, 8 }, { 12, 8 }, { 12, 20.5f }, { 11.5f, 20.5f } }, { { 7.6f, 11.6f }, { 12, 12.6f }, { 12, 13.6f }, { 7.8f, 12.6f } } }, true };
			return out;
		}

		const Symbol& ArmSymbol()
		{
			static const Symbol out{ { { { 7.6f, 1.6f }, { 10, 0.4f }, { 13, 0.6f }, { 14.8f, 2.4f }, { 14, 10.6f }, { 8, 10.6f } }, { { 7.2f, 11.6f }, { 14.8f, 11.6f }, { 15.3f, 17 }, { 6.6f, 17 } },
				{ { 6.6f, 17.6f }, { 8.4f, 17.6f }, { 8.4f, 22.4f }, { 6.9f, 22 } }, { { 8.9f, 17.6f }, { 10.7f, 17.6f }, { 10.7f, 23.6f }, { 8.9f, 23.6f } },
				{ { 11.2f, 17.6f }, { 13, 17.6f }, { 13, 23.6f }, { 11.2f, 23.6f } }, { { 13.5f, 17.6f }, { 15.3f, 17.6f }, { 15, 22 }, { 13.5f, 22.4f } },
				{ { 15.8f, 12.4f }, { 19.6f, 17 }, { 18.4f, 18.8f }, { 15.9f, 16.4f } } }, {}, false };
			return out;
		}

		const Symbol& LegSymbol()
		{
			static const Symbol out{ { { { 6.2f, 0.8f }, { 15, 0.8f }, { 14.6f, 6 }, { 13, 10.6f }, { 8, 10.6f } }, { { 8, 11.8f }, { 13, 11.8f }, { 13.6f, 14.6f }, { 12.2f, 18.6f }, { 8.6f, 18.6f } },
				{ { 8.4f, 19.8f }, { 12.4f, 19.8f }, { 19.4f, 22 }, { 19.4f, 23.6f }, { 8, 23.6f } } }, {}, false };
			return out;
		}

		void DrawSymbol(const Symbol& symbol, bool flip, float a_x, float a_y, float a_size, int a_color)
		{
			const auto  fill = [&](const Outline& a_outline, bool a_flip, int a_ink) {
				const auto go = [&](const char* a_name, Core::Point a_at) {
					clip.Invoke(a_name, nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_x + (a_flip ? 24.0f - a_at.x : a_at.x) * a_size / 24.0f), static_cast<double>(a_y + a_at.y * a_size / 24.0f) });
				};
				clip.Invoke("beginFill", nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_ink), 100.0 });
				go("moveTo", a_outline.front());
				for (std::size_t i = 1; i <= a_outline.size(); ++i) {
					go("lineTo", a_outline[i % a_outline.size()]);
				}
				clip.Invoke("endFill");
			};
			for (const bool gaps : { false, true }) {
				for (const auto& outline : gaps ? symbol.gaps : symbol.solid) {
					fill(outline, flip, gaps ? kBlack : a_color);
					if (symbol.mirrored) {
						fill(outline, !flip, gaps ? kBlack : a_color);
					}
				}
			}
		}

		void DrawLimb(Core::Body a_body, Core::Limb a_limb, bool a_onLeft, float a_x, float a_y, float a_size, int a_color)
		{
			using Core::Limb;
			const bool arm = a_limb == Limb::kRightArm || a_limb == Limb::kLeftArm;
			// Always like a body that faces us, also when the enemy has turned away: thumbs point in, toes point out.
			if (a_limb == Limb::kHead || a_limb == Limb::kTorso) {
				DrawSymbol(a_limb == Limb::kHead ? HeadSymbol() : TorsoSymbol(), false, a_x, a_y, a_size, a_color);
			} else if (arm && a_body != Core::Body::kBeast && a_body != Core::Body::kSpider && a_body != Core::Body::kSeal) {
				DrawSymbol(ArmSymbol(), !a_onLeft, a_x, a_y, a_size, a_color);
			} else {
				DrawSymbol(LegSymbol(), a_onLeft, a_x, a_y, a_size, a_color);
			}
		}

		void DrawShield(float a_x, float a_y, float a_size, int a_color)
		{
			static const Symbol shield{
				{ { { 12, 1 }, { 3, 4 }, { 3, 12 }, { 5.5f, 17.5f }, { 12, 23 } } },
				{ { { 11.2f, 4.5f }, { 12, 4.5f }, { 12, 19 }, { 11.2f, 18.4f } }, { { 5.4f, 9.4f }, { 12, 9.4f }, { 12, 11 }, { 5.4f, 11 } } }, true
			};
			DrawSymbol(shield, false, a_x, a_y, a_size, a_color);
		}

		// The damage of a strike.
		void DrawSword(float a_x, float a_y, float a_size, int a_color)
		{
			static const Symbol sword{
				{ { { 23, 1 }, { 22, 6.5f }, { 10.5f, 18 }, { 6, 13.5f }, { 17.5f, 2 } }, { { 3.2f, 11.6f }, { 5.2f, 9.6f }, { 14.4f, 18.8f }, { 12.4f, 20.8f } }, { { 5.6f, 15.4f }, { 8.6f, 18.4f }, { 3.6f, 23.4f }, { 0.6f, 20.4f } } }, {}, false
			};
			DrawSymbol(sword, false, a_x, a_y, a_size, a_color);
		}

		// Darkens the edge of the screen softly, so text stays readable over snow and sky.
		void Shade(float a_x, float a_edge, float a_width, float a_depth)
		{
			// Each layer starts at the edge and lies over the last one, so there are no seams between them.
			constexpr int layers = 14;
			for (int i = 1; i <= layers; ++i) {
				const float depth = a_depth * static_cast<float>(i) / layers;
				Box(a_x, std::min(a_edge, a_edge + depth), a_width, std::fabs(depth), kBlack, 9.0f);
			}
		}

		void Bar(float a_x, float a_y, float a_width, float a_height, float a_share, int a_color, float a_after = 2.0f)
		{
			Box(a_x - 2.0f, a_y - 2.0f, a_width + 4.0f, a_height + 4.0f, kBlack, 75.0f);
			Frame(a_x - 2.0f, a_y - 2.0f, a_width + 4.0f, a_height + 4.0f, 1.0f, a_color, 70.0f);
			const float share = std::clamp(a_share, 0.0f, 1.0f);
			const float after = std::clamp(a_after, 0.0f, share);
			if (after > 0.0f) {
				Box(a_x, a_y, a_width * after, a_height, a_color, 100.0f);
			}
			if (share - after > 0.001f) {
				// Dark: what is about to be lost.
				Box(a_x + a_width * after, a_y, a_width * (share - after), a_height, a_color, 36.0f);
			}
		}

		// From the limb to the edge of its label, never across it.
		void Pointer(Core::Point a_limb, Core::Point a_label, float a_halfWidth, float a_halfHeight, bool a_selected, int a_color)
		{
			const float dx = a_limb.x - a_label.x, dy = a_limb.y - a_label.y;
			const float inside = std::max(std::fabs(dx) / a_halfWidth, std::fabs(dy) / a_halfHeight);
			if (inside > 1.0f) {
				const Core::Point edge{ a_label.x + dx / inside, a_label.y + dy / inside };
				Line(a_limb, edge, a_selected ? 4.0f : 3.0f, kBlack, 45.0f);
				Line(a_limb, edge, a_selected ? 2.0f : 1.0f, a_color, a_selected ? 100.0f : 60.0f);
			}
			const float dot = a_selected ? 4.0f : 2.5f;
			Box(a_limb.x - dot - 1.5f, a_limb.y - dot - 1.5f, 2.0f * dot + 3.0f, 2.0f * dot + 3.0f, kBlack, 60.0f);
			Box(a_limb.x - dot, a_limb.y - dot, 2.0f * dot, 2.0f * dot, a_color, 100.0f);
		}

		// "[E] Attack" with the button bright and its job in green.
		std::string Hints(const std::string& a_hints)
		{
			std::string out;
			for (std::size_t at = 0; at < a_hints.size();) {
				const auto open = a_hints.find('[', at);
				const auto close = open == std::string::npos ? open : a_hints.find("] ", open);
				if (close == std::string::npos) {
					return out + Styled(Escape(std::string_view(a_hints).substr(at)), ink.base, 13.0f);
				}
				if (open > at) {
					out += Styled(Escape(std::string_view(a_hints).substr(at, open - at)), ink.base, 13.0f);
				}
				out += Styled(Escape(std::string_view(a_hints).substr(open, close + 1 - open)), ink.bright, 13.0f);
				at = close + 1;
			}
			return out;
		}

		// The game's own health, magicka and stamina stay on; the rest of the HUD, and what other mods add
		// to it, would show through our screen. Some parts switch themselves back on, so this runs on
		// every frame we draw.
		void ShowGameHud(bool a_show)
		{
			constexpr std::string_view hud{ "HUDMovieBaseInstance" };
			RE::GFxValue               root, base;
			if (!owner || (a_show && hiddenClips.empty()) || !owner->GetVariable(&root, "_root") || !root.IsDisplayObject()) {
				return;
			}
			const bool hasBase = root.GetMember(hud.data(), &base) && base.IsDisplayObject();
			// Parts of the HUD itself are remembered with a slash in front.
			const auto find = [&](const std::string& a_name, RE::GFxValue& a_part) {
				const bool inside = a_name.starts_with('/');
				return (!inside || hasBase) && (inside ? base : root).GetMember(a_name.c_str() + (inside ? 1 : 0), &a_part) && a_part.IsDisplayObject();
			};
			if (a_show) {
				for (const auto& name : hiddenClips) {
					RE::GFxValue part;
					if (find(name, part)) {
						part.SetMember("_visible", true);
					}
				}
				hiddenClips.clear();
				return;
			}
			std::vector<std::string> found;
			root.VisitMembers([&](const char* a_name, const RE::GFxValue& a_part) {
				if (a_name && a_part.IsDisplayObject() && std::string_view(a_name) != "SkyVATS" && std::string_view(a_name) != hud) {
					found.emplace_back(a_name);
				}
			});
			if (hasBase) {
				base.VisitMembers([&](const char* a_name, const RE::GFxValue& a_part) {
					const std::string_view name{ a_name ? a_name : "" };
					if (name.empty() || !a_part.IsDisplayObject() || name == "Health" || name == "Magica" || name == "Stamina") {
						return;
					}
					// The HUD also keeps second names for pieces of those bars. Only a part's real name counts.
					RE::GFxValue real;
					if (a_part.GetMember("_name", &real) && real.IsString() && name == real.GetString()) {
						found.emplace_back("/" + std::string(name));
					}
				});
			}
			for (const auto& name : found) {
				RE::GFxValue part, on;
				if (find(name, part) && part.GetMember("_visible", &on) && on.IsBool() && on.GetBool()) {
					part.SetMember("_visible", false);
					if (hiddenClips.insert(name).second) {
						SKSE::log::info("hiding \"{}\" while VATS is open", name);
					}
				}
			}
		}

		void Show()
		{
			if (!std::exchange(visible, true)) {
				clip.SetMember("_visible", true);
				opened = std::chrono::steady_clock::now();
			}
			const std::chrono::duration<double> open = std::chrono::steady_clock::now() - opened;
			clip.SetMember("_alpha", std::clamp(open.count() / 0.15, 0.0, 1.0) * 100.0);
			clip.Invoke("clear");
			ink = Core::PaletteFor(GetSettings());
		}

		void Blank(std::size_t a_first)
		{
			for (std::size_t i = a_first; i < kFields; ++i) {
				SetText(i, "", 0.0f, 0.0f, 10.0f, 10.0f);
			}
		}
	}

	void Draw(RE::GFxMovieView* a_movie, const View& a_view)
	{
		std::scoped_lock guard(lock);
		if (!Create(a_movie)) {
			return;
		}
		Show();
		ShowGameHud(false);
		// The game's bars are at the bottom; our buttons and critical meter stand just above them.
		const auto  frame = a_movie->GetVisibleFrameRect();
		const float width = frame.right - frame.left;
		const float height = frame.bottom - frame.top;
		const float scale = GetSettings().textSize;

		const float middle = frame.left + width * 0.5f;

		Box(frame.left, frame.top, width, height, ink.base, a_view.playing ? ink.cast * 0.5f : ink.cast);  // a cast of colour over the world
		Shade(frame.left, frame.top, width, 130.0f * scale);
		const float hintsTop = frame.bottom - 72.0f - 24.0f * scale;
		const float footTop = hintsTop - 24.0f * scale;
		// A dark band behind them that fades out to the sides. Each layer lies over the last, so there are no seams.
		for (int i = 0; i < 12; ++i) {
			const float half = width * (0.5f - 0.018f * static_cast<float>(i));
			Box(middle - half, footTop - 4.0f, 2.0f * half, 50.0f * scale, kBlack, 8.0f);
		}

		// The enemy, at the top.
		const float barTop = frame.top + 26.0f + 30.0f * scale;
		const float statusTop = barTop + 14.0f;
		SetText(kTitle, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.title), ink.bright, 22.0f)), middle - 350.0f, frame.top + 20.0f, 700.0f, 34.0f * scale);
		if (a_view.health >= 0.0f) {
			Bar(middle - 150.0f, barTop, 300.0f, 7.0f, a_view.health, ink.base, a_view.healthAfter);
		}
		SetText(kStatus, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.status), ink.base, 14.0f)), middle - 350.0f, statusTop, 700.0f, 25.0f * scale);

		// On the other side of the bar: what the chosen strikes should do together.
		if (a_view.total > 0) {
			DrawSword(middle - 164.0f - 18.0f * scale, barTop + 3.5f - 9.0f * scale, 18.0f * scale, ink.base);
			SetText(kDamage, std::format("<p align='right'>{}</p>", Styled(a_view.kills ? std::string("Your Strikes: Kill") : std::format("Your Strikes: {} Damage", a_view.total), ink.bright, 14.0f) + Styled("  If All Hit", ink.base, 12.0f)),
				middle - 168.0f - 288.0f * scale, barTop + 1.5f - 8.0f * scale, 270.0f * scale, 26.0f * scale);
		} else {
			SetText(kDamage, "", 0.0f, 0.0f, 10.0f, 10.0f);
		}

		// Its armor, beside the bar.
		if (a_view.armor >= 0) {
			const float size = 18.0f * scale;
			const float center = barTop + 3.5f;
			DrawShield(middle + 164.0f, center - size * 0.5f, size, ink.base);
			SetText(kArmor, a_view.armor == 0 ? Styled(a_view.limbArmor ? std::format("{}: No Armor", Core::LimbName(a_view.body, a_view.selected)) : std::string("No Armor"), ink.base, 14.0f) : Styled(a_view.limbArmor ? std::format("{}: Armor {}", Core::LimbName(a_view.body, a_view.selected), a_view.armor) : std::format("Armor {}", a_view.armor), ink.bright, 14.0f) + Styled(std::format("   Blocks {}%", a_view.armorStops), ink.base, 12.0f), middle + 168.0f + size, center - 2.0f - 8.0f * scale, 270.0f * scale, 26.0f * scale);
		} else {
			SetText(kArmor, "", 0.0f, 0.0f, 10.0f, 10.0f);
		}

		// The limbs, below that and above the meters.
		Core::PerLimb<Core::Point> points;
		for (std::size_t i = 0; i < points.size(); ++i) {
			points[i] = { frame.left + a_view.limbs[i].point.x * width, frame.top + a_view.limbs[i].point.y * height };
		}
		const float labelWidth = 130.0f * scale;
		const bool  stats = a_view.showChances && a_view.limbArmor;  // a row for the armor
		const float labelHeight = (stats ? 71.0f : 54.0f) * scale;
		// Keep clear of the strike list, unless the text is so large that there is no room left.
		const float listEnd = a_view.showMeters && scale <= 1.7f ? 24.0f + 190.0f * scale : 0.0f;
		labels = Core::FitLabels(Core::LabelLayout(points, scale), { frame.left + listEnd + labelWidth * 0.5f + 12.0f, statusTop + 25.0f * scale + labelHeight * 0.5f + 6.0f },
			{ frame.right - labelWidth * 0.5f - 12.0f, footTop - labelHeight * 0.5f - 12.0f });
		const auto colorOf = [&](std::size_t a_limb) { return !a_view.limbs[a_limb].usable ? ink.dim : a_limb == Core::Index(a_view.selected) ? ink.bright : ink.base; };
		// Of each pair, the one whose label stands further left. When only one is in sight, the middle decides.
		const auto onLeft = [&](Core::Limb a_limb) {
			using Core::Limb;
			const auto  other = a_limb == Limb::kRightArm ? Limb::kLeftArm : a_limb == Limb::kLeftArm ? Limb::kRightArm : a_limb == Limb::kRightLeg ? Limb::kLeftLeg : Limb::kRightLeg;
			const float line = a_view.limbs[Core::Index(other)].shown ? labels[Core::Index(other)].x : labels[Core::Index(Limb::kTorso)].x;
			return labels[Core::Index(a_limb)].x < line;
		};
		// All the lines first, so that none runs over a label. The chosen limb comes last, on top.
		std::array<std::size_t, Core::kLimbCount> order{};
		for (std::size_t i = 0, next = 0; i < order.size(); ++i) {
			if (i != Core::Index(a_view.selected)) {
				order[next++] = i;
			}
		}
		order.back() = Core::Index(a_view.selected);
		for (const auto i : order) {
			if (a_view.limbs[i].shown) {
				Pointer({ points[i].x, std::min(points[i].y, footTop - 10.0f) }, labels[i], labelWidth * 0.5f, labelHeight * 0.5f, i == order.back(), colorOf(i));
			}
		}
		for (const auto i : order) {
			const auto& limb = a_view.limbs[i];
			if (!limb.shown) {
				SetText(kFirstLimb + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
				SetText(kFirstArmor + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
				SetText(kFirstTag + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
				continue;
			}
			const bool  selected = i == order.back();
			const float x = labels[i].x - labelWidth * 0.5f;
			const float y = labels[i].y - labelHeight * 0.5f;
			const int   color = colorOf(i);

			Box(x, y, labelWidth, labelHeight, kBlack, selected ? 88.0f : 68.0f);
			Frame(x, y, labelWidth, labelHeight, 1.0f, color, selected ? 80.0f : 40.0f);
			if (selected) {
				Corners(x - 3.0f, y - 3.0f, labelWidth + 6.0f, labelHeight + 6.0f, 13.0f * scale);
			}

			// How much the limb can still take; the torso shows the enemy's own health. Once it is crippled, say so there.
			const float lowTop = y + labelHeight - 15.0f * scale;
			// Above that: a shield with the armor on this limb, 0 when it is bare.
			if (stats) {
				const float statTop = lowTop - 17.5f * scale;
				DrawShield(x + 14.0f * scale, statTop, 14.0f * scale, color);
				SetText(kFirstArmor + i, Styled(std::format("Armor {}", limb.armor), color, 13.0f), x + 32.0f * scale, statTop - 3.0f * scale, 90.0f * scale, 24.0f * scale);
			} else {
				SetText(kFirstArmor + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
			}
			if (limb.severs || limb.crippled) {
				const float tagWidth = labelWidth - 16.0f * scale;
				Box(x + 8.0f * scale, lowTop, tagWidth, 12.0f * scale, color, limb.severs ? 100.0f : 80.0f);
				SetText(kFirstTag + i, std::format("<p align='center'>{}</p>", Styled(limb.severs ? "SEVER" : "CRIPPLED", kBlack, 10.0f)), x + 8.0f * scale, lowTop - 2.0f - 0.2f * scale, tagWidth, 18.0f * scale);
			} else {
				SetText(kFirstTag + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
				Bar(x + 10.0f * scale, lowTop + 4.0f * scale, labelWidth - 20.0f * scale, 4.0f * scale, static_cast<Core::Limb>(i) == Core::Limb::kTorso ? a_view.health : limb.left, color,
					static_cast<Core::Limb>(i) == Core::Limb::kTorso ? a_view.healthAfter : limb.after);
			}

			const float symbol = 27.0f * scale;
			DrawLimb(a_view.body, static_cast<Core::Limb>(i), onLeft(static_cast<Core::Limb>(i)), x + 8.0f * scale, y + 6.0f * scale, symbol, color);
			std::string head = a_view.showChances ? limb.usable ? std::format("{}%", limb.chance) : std::string("--") : std::string(Core::LimbName(a_view.body, static_cast<Core::Limb>(i)));
			// One square for each strike on this limb, like the squares in the list of strikes.
			for (std::size_t n = 0; n < std::min(limb.queued, Core::Queue::kMax); ++n) {
				const float size = 5.0f * scale;
				Box(x + labelWidth - 6.0f * scale - size, y + (6.0f + 7.8f * static_cast<float>(n)) * scale, size, size, ink.bright, 100.0f);
			}
			const std::string below = a_view.showChances ? std::string(Core::LimbName(a_view.body, static_cast<Core::Limb>(i))) : std::string{};
			SetText(kFirstLimb + i, std::format("<p align='center'>{}<br>{}</p>", Styled(head, color, 18.0f), Styled(below, color, 11.0f)),
				x + symbol + 8.0f * scale, y - 3.0f + 2.0f * scale, labelWidth - symbol - 10.0f * scale, 60.0f * scale);
		}

		SetText(kHints, std::format("<p align='center'>{}</p>", Hints(a_view.hints.substr(0, a_view.hints.find_last_not_of(' ') + 1))), frame.left + 20.0f, hintsTop, width - 40.0f, 24.0f * scale);

		// The strikes, on the left.
		if (a_view.showMeters || a_view.playing) {
			std::string queue = Styled("Strikes", ink.bright, 15.0f);
			for (std::size_t i = 0; i < a_view.queue.size(); ++i) {
				const auto& line = a_view.queue[i];
				const bool  now = line.starts_with("> ");
				const int   color = !a_view.playing || now ? ink.bright : line.ends_with(": Miss") ? ink.dim : line.find(": ") != std::string::npos ? ink.base : ink.mid;
				queue += "<br>" + Styled(Escape(std::format("{}  {}", i + 1, now ? line.substr(2) : line)), color, 13.0f);
			}
			const float left = frame.left + 24.0f;
			const float top = frame.top + height * 0.32f - 6.0f;
			const float queueWidth = (a_view.playing ? 300.0f : 190.0f) * scale;
			const float queueHeight = (30.0f + 18.0f * static_cast<float>(a_view.queue.size())) * scale;
			Box(left, top, queueWidth, queueHeight, kBlack, 72.0f);
			Frame(left, top, queueWidth, queueHeight, 1.0f, ink.base, 40.0f);
			Box(left, top, 4.0f, queueHeight, ink.base, 100.0f);
			SetText(kQueue, queue, left + 12.0f, top + 2.0f, queueWidth - 16.0f, queueHeight + 4.0f);
			if (!a_view.playing) {
				// One square for each strike: queued, still affordable, or out of reach.
				const float size = 8.0f * scale, gap = 4.0f * scale;
				for (std::size_t i = 0; i < Core::Queue::kMax; ++i) {
					const float x = left + queueWidth - 10.0f * scale - static_cast<float>(Core::Queue::kMax - i) * (size + gap) + gap;
					const float y = top + 4.0f + 4.4f * scale;
					if (i < a_view.queue.size()) {
						Box(x, y, size, size, ink.bright, 100.0f);
					} else {
						Frame(x, y, size, size, 1.0f, i < a_view.most ? ink.base : ink.dim, i < a_view.most ? 100.0f : 60.0f);
					}
				}
			}
		} else {
			SetText(kQueue, "", 0.0f, 0.0f, 10.0f, 10.0f);
		}

		// The critical meter, in the middle like the enemy's health, with its name on the left.
		if (!a_view.showMeters && !a_view.playing) {
			SetText(kCritical, "", 0.0f, 0.0f, 10.0f, 10.0f);
			return;
		}
		const auto  critical = a_view.criticalArmed ? std::string("Critical: Next Strike") : a_view.criticals > 1 ? std::format("Critical: {} Ready", a_view.criticals) : std::string(a_view.criticals == 1 ? "Critical: Ready" : "Critical");
		const int   criticalInk = a_view.criticalArmed || a_view.criticals > 0 ? ink.bright : ink.base;
		const float nameWidth = 150.0f * scale;
		const float barWidth = 200.0f;
		const float left = middle - barWidth * 0.5f - 12.0f - nameWidth;
		SetText(kCritical, std::format("<p align='right'>{}</p>", Styled(critical, criticalInk, 13.0f)), left, footTop, nameWidth, 24.0f * scale);
		Bar(left + nameWidth + 12.0f, footTop + 2.0f + 7.3f * scale - 3.5f, barWidth, 7.0f, a_view.critical, criticalInk);
	}

	void DrawMessage(RE::GFxMovieView* a_movie, const std::string& a_text)
	{
		std::scoped_lock guard(lock);
		if (!Create(a_movie)) {
			return;
		}
		Show();
		ShowGameHud(true);
		ink = Core::PaletteFor(GetSettings());
		Blank(0);
		clip.SetMember("_alpha", 100.0);
		const auto  frame = a_movie->GetVisibleFrameRect();
		const float middle = (frame.left + frame.right) * 0.5f;
		SetText(kTitle, std::format("<p align='center'>{}</p>", Styled(Escape(a_text), ink.bright, 20.0f)), middle - 400.0f, frame.top + 112.0f, 800.0f, 36.0f * GetSettings().textSize);
	}

	void Hide()
	{
		std::scoped_lock guard(lock);
		if (std::exchange(visible, false) && ready) {
			clip.SetMember("_visible", false);
			ShowGameHud(true);
		}
	}

	void Forget()
	{
		std::scoped_lock guard(lock);
		owner = nullptr;
		hiddenClips.clear();
		visible = false;
		ready = false;
		// Start fresh without touching the old values, which point into a HUD that may be freed.
		std::construct_at(std::addressof(clip));
		std::construct_at(std::addressof(fields));
		texts = {};
	}

	Core::PerLimb<Core::Point> Labels()
	{
		std::scoped_lock guard(lock);
		return labels;
	}
}
