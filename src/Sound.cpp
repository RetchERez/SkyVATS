// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#include "Sound.h"

#include "Settings.h"

#include <Windows.h>
#include <mmsystem.h>
#undef PlaySound

#pragma comment(lib, "winmm.lib")

namespace VATS::Sound
{
	namespace
	{
		constexpr int kRate = 44100;

		struct Tone
		{
			float start;   // seconds
			float length;  // seconds
			float from;    // Hz at the start
			float to;      // Hz at the end
			float level;
		};

		std::array<std::vector<std::uint8_t>, static_cast<std::size_t>(Cue::kTotal)> sounds;

		std::vector<std::uint8_t> Make(std::initializer_list<Tone> a_tones)
		{
			float end = 0.0f;
			for (const auto& tone : a_tones) {
				end = std::max(end, tone.start + tone.length);
			}
			std::vector<float> wave(static_cast<std::size_t>(end * kRate));
			for (const auto& tone : a_tones) {
				const auto first = static_cast<std::size_t>(tone.start * kRate);
				const auto count = static_cast<std::size_t>(tone.length * kRate);
				float      phase = 0.0f;
				for (std::size_t i = 0; i < count && first + i < wave.size(); ++i) {
					const float t = static_cast<float>(i) / static_cast<float>(count);
					phase += 6.2831853f * (tone.from + (tone.to - tone.from) * t) / kRate;
					// Quick attack and a smooth tail, so nothing clicks.
					const float shape = std::min(1.0f, static_cast<float>(i) / 90.0f) * (1.0f - t) * (1.0f - t);
					wave[first + i] += (std::sin(phase) + 0.3f * std::sin(3.0f * phase)) * shape * tone.level;
				}
			}

			const auto                bytes = static_cast<std::uint32_t>(wave.size() * 2);
			std::vector<std::uint8_t> out;
			const auto                put = [&](std::uint32_t a_value, int a_size) {
				for (int i = 0; i < a_size; ++i) {
					out.push_back(static_cast<std::uint8_t>(a_value >> (8 * i)));
				}
			};
			const auto text = [&](std::string_view a_text) { out.insert(out.end(), a_text.begin(), a_text.end()); };
			text("RIFF");
			put(36 + bytes, 4);
			text("WAVEfmt ");
			put(16, 4);
			put(1, 2);
			put(1, 2);
			put(kRate, 4);
			put(kRate * 2, 4);
			put(2, 2);
			put(16, 2);
			text("data");
			put(bytes, 4);
			const float volume = GetSettings().soundVolume;
			for (const float sample : wave) {
				put(static_cast<std::uint16_t>(static_cast<std::int16_t>(std::clamp(sample * volume, -1.0f, 1.0f) * 32000.0f)), 2);
			}
			return out;
		}
	}

	void Prepare()
	{
		::PlaySoundW(nullptr, nullptr, 0);  // nothing may still be reading the old ones
		const auto set = [](Cue a_cue, std::initializer_list<Tone> a_tones) { sounds[static_cast<std::size_t>(a_cue)] = Make(a_tones); };
		set(Cue::kClose, { { 0.0f, 0.35f, 620.0f, 160.0f, 0.35f } });
		set(Cue::kMove, { { 0.0f, 0.05f, 1250.0f, 1250.0f, 0.25f } });
		set(Cue::kAdd, { { 0.0f, 0.07f, 880.0f, 880.0f, 0.35f }, { 0.07f, 0.12f, 1320.0f, 1320.0f, 0.35f } });
		set(Cue::kUndo, { { 0.0f, 0.07f, 1320.0f, 1320.0f, 0.3f }, { 0.07f, 0.12f, 770.0f, 770.0f, 0.3f } });
		set(Cue::kRefuse, { { 0.0f, 0.18f, 170.0f, 150.0f, 0.45f } });
		set(Cue::kStrike, { { 0.0f, 0.08f, 990.0f, 990.0f, 0.35f }, { 0.08f, 0.3f, 1480.0f, 1480.0f, 0.35f } });
		set(Cue::kCritical, { { 0.0f, 0.1f, 740.0f, 740.0f, 0.3f }, { 0.08f, 0.1f, 990.0f, 990.0f, 0.3f }, { 0.16f, 0.4f, 1480.0f, 1490.0f, 0.35f } });
	}

	void Play(Cue a_cue)
	{
		const auto& sound = sounds[static_cast<std::size_t>(a_cue)];
		if (!sound.empty() && GetSettings().soundVolume > 0.0f) {
			::PlaySoundW(reinterpret_cast<LPCWSTR>(sound.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
		}
	}
}
