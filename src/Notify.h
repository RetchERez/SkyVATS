#pragma once

namespace VATS
{
	// Shows a message in the corner of the screen and writes it to the log.
	inline void Notify(const std::string& a_text)
	{
		SKSE::log::info("{}", a_text);
		RE::SendHUDMessage::ShowHUDMessage(a_text.c_str(), nullptr, false);
	}
}
