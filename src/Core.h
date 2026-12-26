#pragma once

// Game-independent logic. Nothing in here touches Skyrim, so tests/ can run it anywhere.

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <istream>
#include <string>
#include <string_view>
#include <vector>

namespace VATS::Core
{
	enum class Limb : std::uint8_t
	{
		kHead,
		kRightArm,
		kLeftArm,
		kRightLeg,
		kLeftLeg,
		kTotal
	};

	inline constexpr std::size_t kLimbCount = static_cast<std::size_t>(Limb::kTotal);

	struct LimbInfo
	{
		std::string_view name;
		// First entry is the root of the limb. The rest are tried, in order, when the
		// installed Dismembering Framework pack has no cut defined at the root.
		std::array<const char*, 3> nodes;
	};

	inline constexpr std::array<LimbInfo, kLimbCount> kLimbs{ {
		{ "Head", { "NPC Head [Head]", "NPC Neck [Neck]", nullptr } },
		{ "Right arm", { "NPC R UpperArm [RUar]", "NPC R Forearm [RLar]", "NPC R Hand [RHnd]" } },
		{ "Left arm", { "NPC L UpperArm [LUar]", "NPC L Forearm [LLar]", "NPC L Hand [LHnd]" } },
		{ "Right leg", { "NPC R Thigh [RThg]", "NPC R Calf [RClf]", "NPC R Foot [Rft ]" } },
		{ "Left leg", { "NPC L Thigh [LThg]", "NPC L Calf [LClf]", "NPC L Foot [Lft ]" } },
	} };

	constexpr const LimbInfo& Info(Limb a_limb) { return kLimbs[static_cast<std::size_t>(a_limb)]; }

	constexpr Limb Next(Limb a_limb)
	{
		return static_cast<Limb>((static_cast<std::size_t>(a_limb) + 1) % kLimbCount);
	}

	// ---- Cut result ----

	enum class Result
	{
		kRight,    // the chosen limb came off and nothing else did
		kWrong,    // some other limb came off
		kNothing,  // the enemy died but no limb came off
	};

	// a_cut[i] is true when limb i is missing. The head can be removed without its bone being
	// hidden, so for the head the framework's own "something was cut" flag also counts.
	constexpr Result Classify(Limb a_chosen, const std::array<bool, kLimbCount>& a_cut, bool a_anythingCut)
	{
		const auto chosen = static_cast<std::size_t>(a_chosen);
		for (std::size_t i = 0; i < kLimbCount; ++i) {
			if (i != chosen && a_cut[i]) {
				return Result::kWrong;
			}
		}
		if (a_cut[chosen]) {
			return Result::kRight;
		}
		if (!a_anythingCut) {
			return Result::kNothing;
		}
		// Something came off and it was none of the four limbs: that is the head.
		return a_chosen == Limb::kHead ? Result::kRight : Result::kWrong;
	}

	struct Tally
	{
		std::uint32_t right{ 0 };
		std::uint32_t total{ 0 };

		void Add(bool a_right)
		{
			++total;
			right += a_right ? 1 : 0;
		}
	};

	// ---- Time ownership ----

	enum class TimeMode : std::uint8_t
	{
		kNormal,
		kSlow,
		kStop
	};

	constexpr bool Near(float a, float b) { return (a > b ? a - b : b - a) < 0.005f; }

	// Decides when we may change the game speed. We only take over from normal speed, and only
	// give back a speed that is still ours, so other slow motion mods are never overwritten.
	class TimeOwner
	{
	public:
		struct Change
		{
			bool  apply{ false };
			float speed{ 1.0f };
			bool  blocked{ false };  // another mod is controlling time
		};

		// Normal -> Slow -> Stop -> Normal
		Change Cycle(float a_current, float a_slowSpeed)
		{
			Refresh(a_current);
			switch (mode_) {
			case TimeMode::kNormal:
				if (!Near(a_current, 1.0f)) {
					return { false, a_current, true };
				}
				return Take(TimeMode::kSlow, a_slowSpeed);
			case TimeMode::kSlow:
				return Take(TimeMode::kStop, 0.0f);
			default:
				return Release(a_current);
			}
		}

		Change Release(float a_current)
		{
			Refresh(a_current);
			if (mode_ == TimeMode::kNormal) {
				return { false, a_current, false };
			}
			mode_ = TimeMode::kNormal;
			return { true, 1.0f, false };
		}

		// Returns true when something else changed the speed and we just lost control of it.
		bool Refresh(float a_current)
		{
			if (mode_ != TimeMode::kNormal && !Near(a_current, applied_)) {
				mode_ = TimeMode::kNormal;
				return true;
			}
			return false;
		}

		TimeMode Mode() const { return mode_; }

	private:
		Change Take(TimeMode a_mode, float a_speed)
		{
			mode_ = a_mode;
			applied_ = a_speed;
			return { true, a_speed, false };
		}

		TimeMode mode_{ TimeMode::kNormal };
		float    applied_{ 1.0f };
	};

	// ---- Settings ----

	struct Settings
	{
		float         slowSpeed{ 0.10f };
		std::uint32_t keyTime{ 47 };  // V
		std::uint32_t keyLimb{ 48 };  // B
		std::uint32_t keyCut{ 37 };   // K
	};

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

	// Bad lines keep the default value and are reported in a_problems.
	inline Settings ReadSettings(std::istream& a_in, std::vector<std::string>& a_problems)
	{
		Settings    settings;
		std::string raw;
		while (std::getline(a_in, raw)) {
			std::string_view line{ raw };
			line = Trim(line.substr(0, line.find(';')));
			if (line.empty() || line.front() == '[') {
				continue;
			}
			const auto equals = line.find('=');
			if (equals == std::string_view::npos) {
				a_problems.emplace_back(line);
				continue;
			}
			const auto key = Trim(line.substr(0, equals));
			const auto value = Trim(line.substr(equals + 1));

			const auto readKey = [&](std::uint32_t& a_out) {
				std::uint32_t code{};
				if (!ParseNumber(value, code) || code == 0 || code > 255) {
					return false;
				}
				a_out = code;
				return true;
			};

			bool ok = false;
			if (key == "fSlowSpeed") {
				float speed{};
				ok = ParseNumber(value, speed) && std::isfinite(speed);
				if (ok) {
					settings.slowSpeed = std::clamp(speed, 0.10f, 0.50f);
				}
			} else if (key == "iKeyTime") {
				ok = readKey(settings.keyTime);
			} else if (key == "iKeyLimb") {
				ok = readKey(settings.keyLimb);
			} else if (key == "iKeyCut") {
				ok = readKey(settings.keyCut);
			}
			if (!ok) {
				a_problems.emplace_back(line);
			}
		}
		return settings;
	}
}
