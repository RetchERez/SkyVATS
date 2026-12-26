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
		constexpr int kMid = 0x10B813;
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
			kFirstTag,  // CRIPPLED or SEVER, in place of the limb's bar
			kFields = kFirstTag + Core::kLimbCount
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
					Box(right ? a_x + a_width - a_length : a_x, low ? a_y + a_height - thick : a_y, a_length, thick, kBright, 100.0f);
					Box(right ? a_x + a_width - thick : a_x, low ? a_y + a_height - a_length : a_y + thick, thick, a_length - thick, kBright, 100.0f);
				}
			}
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

		void Bar(float a_x, float a_y, float a_width, float a_height, float a_share, int a_color)
		{
			Box(a_x - 2.0f, a_y - 2.0f, a_width + 4.0f, a_height + 4.0f, kBlack, 75.0f);
			Frame(a_x - 2.0f, a_y - 2.0f, a_width + 4.0f, a_height + 4.0f, 1.0f, a_color, 70.0f);
			if (a_share > 0.0f) {
				Box(a_x, a_y, a_width * std::min(a_share, 1.0f), a_height, a_color, 100.0f);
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

		// "[E] Strike" with the button bright and its job in green.
		std::string Hints(const std::string& a_hints)
		{
			std::string out;
			for (std::size_t at = 0; at < a_hints.size();) {
				const auto open = a_hints.find('[', at);
				const auto close = open == std::string::npos ? open : a_hints.find("] ", open);
				if (close == std::string::npos) {
					return out + Styled(Escape(std::string_view(a_hints).substr(at)), kGreen, 13.0f);
				}
				if (open > at) {
					out += Styled(Escape(std::string_view(a_hints).substr(at, open - at)), kGreen, 13.0f);
				}
				out += Styled(Escape(std::string_view(a_hints).substr(open, close + 1 - open)), kBright, 13.0f);
				at = close + 1;
			}
			return out;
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
				opened = std::chrono::steady_clock::now();
			}
			const std::chrono::duration<double> open = std::chrono::steady_clock::now() - opened;
			clip.SetMember("_alpha", std::clamp(open.count() / 0.15, 0.0, 1.0) * 100.0);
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

		const float middle = frame.left + width * 0.5f;

		Box(frame.left, frame.top, width, height, kGreen, a_view.playing ? 4.0f : 7.0f);  // the green cast over the world
		Shade(frame.left, frame.top, width, 130.0f * scale);
		Shade(frame.left, frame.bottom, width, -130.0f * scale);

		// The enemy, at the top.
		const float barTop = frame.top + 26.0f + 30.0f * scale;
		const float statusTop = barTop + 14.0f;
		SetText(kTitle, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.title), kBright, 22.0f)), middle - 350.0f, frame.top + 20.0f, 700.0f, 34.0f * scale);
		if (a_view.health >= 0.0f) {
			Bar(middle - 150.0f, barTop, 300.0f, 7.0f, a_view.health, kGreen);
		}
		SetText(kStatus, std::format("<p align='center'>{}</p>", Styled(Escape(a_view.status), kGreen, 14.0f)), middle - 350.0f, statusTop, 700.0f, 25.0f * scale);

		// The limbs, below that and above the meters.
		Core::PerLimb<Core::Point> points;
		for (std::size_t i = 0; i < points.size(); ++i) {
			points[i] = { frame.left + a_view.limbs[i].point.x * width, frame.top + a_view.limbs[i].point.y * height };
		}
		const float labelWidth = 130.0f * scale;
		const float labelHeight = 54.0f * scale;
		// Keep clear of the strike list, unless the text is so large that there is no room left.
		const float listEnd = a_view.showMeters && scale <= 1.7f ? 24.0f + 190.0f * scale : 0.0f;
		labels = Core::FitLabels(Core::LabelLayout(points, scale), { frame.left + listEnd + labelWidth * 0.5f + 12.0f, statusTop + 25.0f * scale + labelHeight * 0.5f + 6.0f },
			{ frame.right - labelWidth * 0.5f - 12.0f, frame.bottom - 84.0f * scale - labelHeight * 0.5f - 6.0f });
		const auto colorOf = [&](std::size_t a_limb) { return !a_view.limbs[a_limb].usable ? kDim : a_limb == Core::Index(a_view.selected) ? kBright : kGreen; };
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
				Pointer(points[i], labels[i], labelWidth * 0.5f, labelHeight * 0.5f, i == order.back(), colorOf(i));
			}
		}
		for (const auto i : order) {
			const auto& limb = a_view.limbs[i];
			if (!limb.shown) {
				SetText(kFirstLimb + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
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
			if (limb.severs || limb.crippled) {
				const float tagWidth = labelWidth - 16.0f * scale;
				Box(x + 8.0f * scale, lowTop, tagWidth, 12.0f * scale, color, limb.severs ? 100.0f : 80.0f);
				SetText(kFirstTag + i, std::format("<p align='center'>{}</p>", Styled(limb.severs ? "SEVER" : "CRIPPLED", kBlack, 10.0f)), x + 8.0f * scale, lowTop - 2.0f - 0.2f * scale, tagWidth, 18.0f * scale);
			} else {
				SetText(kFirstTag + i, "", 0.0f, 0.0f, 10.0f, 10.0f);
				Bar(x + 10.0f * scale, lowTop + 4.0f * scale, labelWidth - 20.0f * scale, 4.0f * scale, static_cast<Core::Limb>(i) == Core::Limb::kTorso ? a_view.health : limb.left, color);
			}

			std::string head = a_view.showChances ? limb.usable ? std::format("{}%", limb.chance) : std::string("--") : std::string(Core::kLimbs[i].name);
			if (limb.queued > 0) {
				head += std::format("  x{}", limb.queued);
			}
			const std::string below = a_view.showChances ? std::string(Core::kLimbs[i].name) : std::string{};
			SetText(kFirstLimb + i, std::format("<p align='center'>{}<br>{}</p>", Styled(head, color, 18.0f), Styled(below, color, 11.0f)),
				x, y - 3.0f, labelWidth, labelHeight + 6.0f);
		}

		SetText(kHints, std::format("<p align='center'>{}</p>", Hints(a_view.hints)), frame.left + 20.0f, frame.bottom - 32.0f * scale, width - 40.0f, 24.0f * scale);

		// The strikes, on the left.
		if (a_view.showMeters || a_view.playing) {
			std::string queue = Styled(a_view.playing ? std::string("Strikes") : std::format("Strikes  {} / {}", a_view.queue.size(), a_view.most), kBright, 15.0f);
			for (std::size_t i = 0; i < a_view.queue.size(); ++i) {
				const auto& line = a_view.queue[i];
				const bool  now = line.starts_with("> ");
				const int   color = !a_view.playing || now ? kBright : line.ends_with(": Miss") ? kDim : line.find(": ") != std::string::npos ? kGreen : kMid;
				queue += "<br>" + Styled(Escape(std::format("{}  {}", i + 1, now ? line.substr(2) : line)), color, 13.0f);
			}
			const float left = frame.left + 24.0f;
			const float top = frame.top + height * 0.32f - 6.0f;
			const float queueWidth = (a_view.playing ? 300.0f : 190.0f) * scale;
			const float queueHeight = (30.0f + 18.0f * static_cast<float>(a_view.queue.size())) * scale;
			Box(left, top, queueWidth, queueHeight, kBlack, 72.0f);
			Frame(left, top, queueWidth, queueHeight, 1.0f, kGreen, 40.0f);
			Box(left, top, 4.0f, queueHeight, kGreen, 100.0f);
			SetText(kQueue, queue, left + 12.0f, top + 2.0f, queueWidth - 16.0f, queueHeight + 4.0f);
			if (!a_view.playing) {
				// One square for each strike: queued, still affordable, or out of reach.
				const float size = 8.0f * scale, gap = 4.0f * scale;
				for (std::size_t i = 0; i < Core::Queue::kMax; ++i) {
					const float x = left + queueWidth - 10.0f * scale - static_cast<float>(Core::Queue::kMax - i) * (size + gap) + gap;
					const float y = top + 4.0f + 4.4f * scale;
					if (i < a_view.queue.size()) {
						Box(x, y, size, size, kBright, 100.0f);
					} else {
						Frame(x, y, size, size, 1.0f, i < a_view.most ? kGreen : kDim, i < a_view.most ? 100.0f : 60.0f);
					}
				}
			}
		} else {
			SetText(kQueue, "", 0.0f, 0.0f, 10.0f, 10.0f);
		}

		// Your own health, stamina and critical meter. The game's bars are hidden behind this screen.
		const float barWidth = 200.0f;
		const float meterTop = frame.bottom - 50.0f * scale;
		const auto  meter = [&](std::size_t a_field, float a_column, const char* a_name, float a_share, bool a_bright) {
			const float x = middle + a_column * (barWidth + 34.0f) - barWidth * 0.5f;
			Bar(x, meterTop, barWidth, 9.0f, a_share, a_bright ? kBright : kGreen);
			SetText(a_field, Styled(a_name, a_bright ? kBright : kGreen, 13.0f), x - 4.0f, meterTop - 25.0f * scale, barWidth + 8.0f, 24.0f * scale);
			return x;
		};
		const auto critical = a_view.criticalArmed ? std::string("Critical: next strike") : a_view.criticals > 1 ? std::format("Critical: {} ready", a_view.criticals) : std::string(a_view.criticals == 1 ? "Critical: ready" : "Critical");
		const bool criticalNow = a_view.criticalArmed || a_view.criticals > 0;
		if (!a_view.showMeters) {
			SetText(kStamina, "", 0.0f, 0.0f, 10.0f, 10.0f);
			if (a_view.playing) {
				meter(kHealth, -0.5f, "Your health", a_view.own, false);
				meter(kCritical, 0.5f, critical.c_str(), a_view.critical, criticalNow);
			} else {
				SetText(kCritical, "", 0.0f, 0.0f, 10.0f, 10.0f);
				SetText(kHealth, "", 0.0f, 0.0f, 10.0f, 10.0f);
			}
			return;
		}
		meter(kHealth, -1.0f, "Your health", a_view.own, false);
		const float stamina = meter(kStamina, 0.0f, "Stamina", a_view.stamina, false);
		if (a_view.reserved > 0.0f) {
			const float used = std::min(a_view.reserved, a_view.stamina);
			Box(stamina + barWidth * (a_view.stamina - used), meterTop, barWidth * used, 9.0f, kBright, 100.0f);
		}
		meter(kCritical, 1.0f, critical.c_str(), a_view.critical, criticalNow);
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
		clip.SetMember("_alpha", 100.0);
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
