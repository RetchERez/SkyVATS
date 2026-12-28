// SkyVATS: aim at limbs in slow motion in Skyrim
// Copyright (C) 2026 RetchERezzed
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License, version 3, as published by the Free Software Foundation, with the
// additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
// is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// The words on the screen in the language of the game. The code holds the English text; the translations are in
// Interface/Translations/SkyVATS_<LANGUAGE>.txt, the same files the settings menu uses. Nothing here touches Skyrim.

#include <algorithm>
#include <cctype>
#include <format>
#include <string>
#include <string_view>
#include <unordered_map>

namespace VATS
{
	inline std::unordered_map<std::string, std::string> translations;  // filled once, before anything is drawn

	// "Too Far Away" is $SkyVATS_TooFarAway in the files: only letters and digits, each word with a capital, a value
	// is N, and long texts are cut. tools/words.py makes the same keys.
	inline std::string WordKey(std::string_view a_english)
	{
		std::string out;
		bool        capital = true;
		bool        value = false;
		for (const char c : a_english) {
			const auto letter = static_cast<unsigned char>(c);
			if (c == '{') {
				value = true;
				out += 'N';
			} else if (c == '}') {
				value = false;
				capital = true;
			} else if (!value && letter < 0x80 && std::isalnum(letter)) {
				out += capital ? static_cast<char>(std::toupper(letter)) : c;
				capital = false;
			} else if (!value && c != '\'') {
				capital = true;
			}
		}
		return "$SkyVATS_" + out.substr(0, 60);
	}

	inline std::string T(std::string_view a_english)
	{
		const auto found = translations.find(WordKey(a_english));
		return found == translations.end() ? std::string(a_english) : found->second;
	}

	// With values in it. A translation with a mistake in its brackets must not end the game.
	template <class First, class... Rest>
	std::string T(std::string_view a_english, const First& a_first, const Rest&... a_rest)
	{
		try {
			return std::vformat(T(a_english), std::make_format_args(a_first, a_rest...));
		} catch (const std::format_error&) {
			return std::vformat(a_english, std::make_format_args(a_first, a_rest...));
		}
	}

	// Reads a translation file: UTF-16 with a mark at the start, "$Key<tab>text" on each line. Returns how many it has.
	inline std::size_t ReadWords(std::string_view a_bytes)
	{
		translations.clear();
		if (!a_bytes.starts_with("\xFF\xFE")) {
			return 0;
		}
		std::string text;
		char32_t    high = 0;
		for (std::size_t i = 2; i + 1 < a_bytes.size(); i += 2) {
			char32_t c = static_cast<unsigned char>(a_bytes[i]) | static_cast<unsigned char>(a_bytes[i + 1]) << 8;
			if (c >= 0xD800 && c < 0xDC00) {
				high = c;
				continue;
			}
			if (c >= 0xDC00 && c < 0xE000) {
				c = 0x10000 + ((high - 0xD800) << 10) + (c - 0xDC00);
			}
			if (c < 0x80) {
				text += static_cast<char>(c);
			} else if (c < 0x800) {
				text += { static_cast<char>(0xC0 | c >> 6), static_cast<char>(0x80 | (c & 0x3F)) };
			} else if (c < 0x10000) {
				text += { static_cast<char>(0xE0 | c >> 12), static_cast<char>(0x80 | (c >> 6 & 0x3F)), static_cast<char>(0x80 | (c & 0x3F)) };
			} else {
				text += { static_cast<char>(0xF0 | c >> 18), static_cast<char>(0x80 | (c >> 12 & 0x3F)), static_cast<char>(0x80 | (c >> 6 & 0x3F)), static_cast<char>(0x80 | (c & 0x3F)) };
			}
		}
		for (std::size_t at = 0; at < text.size();) {
			const auto end = std::min(text.find('\n', at), text.size());
			auto       line = std::string_view(text).substr(at, end - at);
			at = end + 1;
			if (line.ends_with('\r')) {
				line.remove_suffix(1);
			}
			if (const auto tab = line.find('\t'); line.starts_with('$') && tab != std::string_view::npos && tab + 1 < line.size()) {
				translations.emplace(line.substr(0, tab), line.substr(tab + 1));
			}
		}
		return translations.size();
	}

	// About how wide a text is, in letters. Chinese and Japanese signs are twice as wide.
	inline float Letters(std::string_view a_text)
	{
		float out = 0.0f;
		for (const char c : a_text) {
			const auto byte = static_cast<unsigned char>(c);
			out += (byte & 0xC0) == 0x80 ? 0.0f : byte >= 0xE0 ? 2.0f : byte >= 0xD0 ? 1.15f : 1.0f;
		}
		return out;
	}

	// A smaller size for a text that would not fit, for longer words in other languages.
	inline float Fit(float a_size, std::string_view a_text, float a_letters)
	{
		const float letters = Letters(a_text);
		return letters > a_letters ? a_size * a_letters / letters : a_size;
	}
}
