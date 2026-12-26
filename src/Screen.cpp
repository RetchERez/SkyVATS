#include "Screen.h"

#include "Settings.h"

namespace VATS::Screen
{
	namespace
	{
		constexpr int kDepth = 7331;
		// One colour, like the Fallout 4 HUD: bright for what is chosen, dim for what is out of reach.
		constexpr int kGreen = 0x14FF17;
		constexpr int kBright = 0xC4FFC5;
		constexpr int kDim = 0x0B7A0D;
		constexpr int kBlack = 0x000000;

		enum Field : std::size_t
		{
			kFirstLimb = 0,
			kTitle = Core::kLimbCount,
			kStatus,
			kHints,
			kQueue,
			kHealth,
			kStamina,
			kCritical,
			kFields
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
		std::array<std::string, kFields>   texts;
		std::string                        font;
		Core::PerLimb<Core::Point>         labels{};
		bool                               visible = false;
		bool                               ready = false;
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
			fields[0].SetTextHTML(Styled("50% Head", kBright, 20.0f).c_str());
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

		void Line(Core::Point a_from, Core::Point a_to, int a_color, float a_alpha)
		{
			clip.Invoke("lineStyle", nullptr, std::array<RE::GFxValue, 3>{ 1.5, static_cast<double>(a_color), static_cast<double>(a_alpha) });
			clip.Invoke("moveTo", nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_from.x), static_cast<double>(a_from.y) });
			clip.Invoke("lineTo", nullptr, std::array<RE::GFxValue, 2>{ static_cast<double>(a_to.x), static_cast<double>(a_to.y) });
			clip.Invoke("lineStyle");
		}

		void Bar(float a_x, float a_y, float a_width, float a_height, float a_share, int a_color)
		{
			Box(a_x - 1.0f, a_y - 1.0f, a_width + 2.0f, a_height + 2.0f, kBlack, 60.0f);
			if (a_share > 0.0f) {
				Box(a_x, a_y, a_width * std::min(a_share, 1.0f), a_height, a_color, 90.0f);
			}
		}

		// The normal HUD, and what other mods add to it, would show through ours. Some parts switch
		// themselves back on, so this runs on every frame we draw.
		void ShowGameHud(bool a_show)
		{
			RE::GFxValue root;
			if (!owner || (a_show && hiddenClips.empty()) || !owner->GetVariable(&root, "_root") || !root.IsDisplayObject()) {
				return;
			}
			if (a_show) {
				for (const auto& name : hiddenClips) {
					RE::GFxValue part;
					if (root.GetMember(name.c_str(), &part) && part.IsDisplayObject()) {
						part.SetMember("_visible", true);
					}
				}
				hiddenClips.clear();
				return;
			}
			std::vector<std::string> found;
			root.VisitMembers([&](const char* a_name, const RE::GFxValue& a_part) {
				if (a_name && a_part.IsDisplayObject() && std::string_view(a_name) != "SkyVATS") {
					found.emplace_back(a_name);
				}
			});
			for (const auto& name : found) {
				RE::GFxValue part, on;
				if (root.GetMember(name.c_str(), &part) && part.IsDisplayObject() && part.GetMember("_visible", &on) && on.IsBool() && on.GetBool()) {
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
			}
			clip.Invoke("clear");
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
		const auto  frame = a_movie->GetVisibleFrameRect();
		const float width = frame.right - frame.left;
		const float height = frame.bottom - frame.top;
		const float scale = GetSettings().textSize;

		Core::PerLimb<Core::Point> points;
		for (std::size_t i = 0; i < points.size(); ++i) {
			points[i] = { frame.left + a_view.limbs[i].point.x * width, frame.top + a_view.limbs[i].point.y * height };
		}
		labels = Core::LabelLayout(points, scale);

		Box(frame.left, frame.top, width, height, kGreen, a_view.playing ? 4.0f : 7.0f);  // the green cast over the world

		const float labelWidth = 130.0f * scale;
		const float labelHeight = 54.0f * scale;
		// Keep clear of the strike list, unless the text is so large that there is no room left.
		const float listEnd = a_view.showMeters && scale <= 1.7f ? 24.0f + 190.0f * scale : 0.0f;
		labels = Core::FitLabels(labels, { frame.left + listEnd + labelWidth * 0.5f + 8.0f, frame.top + 100.0f * scale },
			{ frame.right - labelWidth * 0.5f - 8.0f, frame.bottom - 130.0f * scale });
		for (std::size_t i = 0; i < points.size(); ++i) {
			const auto& limb = a_view.limbs[i];
			if (!limb.shown) {
				SetText(kFirstLimb + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
				continue;
			}
			const bool selected = i == Core::Index(a_view.selected);
			const Core::Point at = labels[i];
			const float x = at.x - labelWidth * 0.5f;
			const float y = at.y - labelHeight * 0.5f;
			const int   color = !limb.usable ? kDim : selected ? kBright : kGreen;

			Line(points[i], at, color, selected ? 80.0f : 35.0f);
			const float dot = selected ? 4.0f : 2.5f;  // marks the limb itself
			Box(points[i].x - dot, points[i].y - dot, 2.0f * dot, 2.0f * dot, color, 95.0f);
			if (selected) {
				Box(x - 2.0f, y - 2.0f, labelWidth + 4.0f, labelHeight + 4.0f, kGreen, 85.0f);
			}
			Box(x, y, labelWidth, labelHeight, kBlack, selected ? 90.0f : 60.0f);
			// How much each limb can still take. The torso shows the enemy's own health.
			const float left = static_cast<Core::Limb>(i) == Core::Limb::kTorso ? a_view.health : limb.left;
			Box(x + 7.0f, y + labelHeight - 11.0f * scale, labelWidth - 14.0f, 8.0f * scale, color, 90.0f);
			Box(x + 8.0f, y + labelHeight - 11.0f * scale + 1.0f, labelWidth - 16.0f, 8.0f * scale - 2.0f, kBlack, 100.0f);
			if (left > 0.0f) {
				Box(x + 9.0f, y + labelHeight - 11.0f * scale + 2.0f, (labelWidth - 18.0f) * std::min(left, 1.0f), 8.0f * scale - 4.0f, color, 100.0f);
			}

			std::string head = a_view.showChances ? std::format("{}%", limb.chance) : std::string(Core::kLimbs[i].name);
			if (limb.queued > 0) {
				head += std::format("  x{}", limb.queued);
			}
			std::string below = a_view.showChances ? std::string(Core::kLimbs[i].name) : std::string{};
			if (limb.severs) {
				below = "SEVER " + below;
			} else if (limb.crippled) {
				below += below.empty() ? "CRIPPLED" : " CRIPPLED";
			}
			SetText(kFirstLimb + i,
				std::format("<p align='center'>{}<br>{}</p>", Styled(head, color, 18.0f), Styled(below, color, 11.0f)),
				x, y - 1.0f, labelWidth, labelHeight + 4.0f);
		}

		const float middle = frame.left + width * 0.5f;
		SetText(kTitle, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.title), kBright, 22.0f)), middle - 350.0f, frame.top + 24.0f, 700.0f, 34.0f * scale);
		if (a_view.health >= 0.0f) {
			Bar(middle - 130.0f, frame.top + 28.0f + 30.0f * scale, 260.0f, 6.0f, a_view.health, kGreen);
		}
		SetText(kStatus, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.status), kGreen, 15.0f)), middle - 350.0f, frame.top + 38.0f + 30.0f * scale, 700.0f, 26.0f * scale);
		SetText(kHints, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.hints), kBright, 13.0f)), frame.left + 20.0f, frame.bottom - 34.0f * scale, width - 40.0f, 24.0f * scale);

		if (a_view.showMeters || a_view.playing) {
			std::string queue = Styled(a_view.playing ? std::string("Strikes") : std::format("Strikes {} of {}", a_view.queue.size(), a_view.most), kGreen, 15.0f);
			for (std::size_t i = 0; i < a_view.queue.size(); ++i) {
				queue += "<br>" + Styled(Escape(std::format("{}. {}", i + 1, a_view.queue[i])), kBright, 13.0f);
			}
			const float queueTop = frame.top + height * 0.32f;
			const float queueWidth = (a_view.playing ? 300.0f : 190.0f) * scale;
			const float queueHeight = (28.0f + 18.0f * static_cast<float>(a_view.queue.size())) * scale;
			Box(frame.left + 24.0f, queueTop - 6.0f, queueWidth, queueHeight, kBlack, 60.0f);
			Box(frame.left + 24.0f, queueTop - 6.0f, 3.0f, queueHeight, kGreen, 90.0f);
			SetText(kQueue, queue, frame.left + 34.0f, queueTop - 2.0f, queueWidth - 14.0f, queueHeight + 4.0f);
		} else {
			SetText(kQueue, "", 0.0f, 0.0f, 10.0f, 10.0f);
		}

		// Your own health, stamina and critical meter. The game's bars are hidden behind this screen.
		const float barWidth = 200.0f;
		const float barTop = frame.bottom - 50.0f * scale;
		const auto  meter = [&](std::size_t a_field, float a_column, const char* a_name, float a_share) {
			const float x = middle + a_column * (barWidth + 30.0f) - barWidth * 0.5f;
			Bar(x, barTop, barWidth, 9.0f, a_share, kGreen);
			SetText(a_field, Styled(a_name, kGreen, 13.0f), x - 2.0f, barTop - 24.0f * scale, barWidth, 24.0f * scale);
			return x;
		};
		const auto critical = a_view.criticalArmed ? std::string("Critical: next strike") : a_view.criticals > 1 ? std::format("Critical: {} ready", a_view.criticals) : std::string(a_view.criticals == 1 ? "Critical: ready" : "Critical");
		if (!a_view.showMeters) {
			SetText(kStamina, "", 0.0f, 0.0f, 10.0f, 10.0f);
			if (a_view.playing) {
				meter(kHealth, -0.5f, "Your health", a_view.own);
				meter(kCritical, 0.5f, critical.c_str(), a_view.critical);
			} else {
				SetText(kCritical, "", 0.0f, 0.0f, 10.0f, 10.0f);
				SetText(kHealth, "", 0.0f, 0.0f, 10.0f, 10.0f);
			}
			return;
		}
		meter(kHealth, -1.0f, "Your health", a_view.own);
		const float stamina = meter(kStamina, 0.0f, "Stamina", a_view.stamina);
		if (a_view.reserved > 0.0f) {
			const float used = std::min(a_view.reserved, a_view.stamina);
			Box(stamina + barWidth * (a_view.stamina - used), barTop, barWidth * used, 9.0f, kBright, 90.0f);
		}
		meter(kCritical, 1.0f, critical.c_str(), a_view.critical);
	}

	void DrawMessage(RE::GFxMovieView* a_movie, const std::string& a_text)
	{
		std::scoped_lock guard(lock);
		if (!Create(a_movie)) {
			return;
		}
		Show();
		ShowGameHud(true);
		Blank(0);
		const auto  frame = a_movie->GetVisibleFrameRect();
		const float middle = (frame.left + frame.right) * 0.5f;
		SetText(kTitle, std::format("<p align='center'>{}</p>", Styled(Escape(a_text), kBright, 20.0f)), middle - 400.0f, frame.top + 40.0f, 800.0f, 36.0f * GetSettings().textSize);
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
