#include "Core.h"
#include "CutTest.h"
#include "DismemberingAPI.h"
#include "TimeControl.h"

namespace
{
	VATS::Core::Settings settings;

	void LoadSettings()
	{
		constexpr auto path = "Data/SKSE/Plugins/SkyrimVATS.ini";
		std::ifstream  file(path);
		if (!file) {
			SKSE::log::warn("{} not found, using defaults", path);
			return;
		}
		std::vector<std::string> problems;
		settings = VATS::Core::ReadSettings(file, problems);
		for (const auto& line : problems) {
			SKSE::log::warn("ignored setting: {}", line);
		}
	}

	// Runs once a frame on the game's main thread.
	struct PlayerUpdateHook
	{
		static void thunk(RE::PlayerCharacter* a_player, float a_delta)
		{
			func(a_player, a_delta);
			VATS::TimeControl::Update();
			VATS::CutTest::Update();
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_PlayerCharacter[0] };
			func = vtable.write_vfunc(0xAD, thunk);
		}
	};

	class InputSink : public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		static InputSink* GetSingleton()
		{
			static InputSink singleton;
			return std::addressof(singleton);
		}

		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>*) override
		{
			for (auto* event = a_event ? *a_event : nullptr; event; event = event->next) {
				const auto* button = event->AsButtonEvent();
				if (button && button->IsDown() && button->GetDevice() == RE::INPUT_DEVICE::kKeyboard) {
					OnKey(button->GetIDCode());
				}
			}
			return RE::BSEventNotifyControl::kContinue;
		}

	private:
		static void OnKey(std::uint32_t a_key)
		{
			const bool time = a_key == settings.keyTime;
			const bool limb = a_key == settings.keyLimb;
			const bool cut = a_key == settings.keyCut;
			if (!time && !limb && !cut) {
				return;
			}
			auto* ui = RE::UI::GetSingleton();
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::Console::MENU_NAME) || !player || !player->Is3DLoaded()) {
				return;
			}
			SKSE::GetTaskInterface()->AddTask([time, limb]() {
				if (time) {
					VATS::TimeControl::Cycle(settings.slowSpeed);
				} else if (limb) {
					VATS::CutTest::NextLimb();
				} else {
					VATS::CutTest::Start();
				}
			});
		}
	};

	void OnMessage(SKSE::MessagingInterface::Message* a_message)
	{
		switch (a_message->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			LoadSettings();
			PlayerUpdateHook::Install();
			if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
				input->AddEventSink(InputSink::GetSingleton());
			}
			SKSE::log::info("ready: time key {}, limb key {}, cut key {}, slow speed {:.2f}",
				settings.keyTime, settings.keyLimb, settings.keyCut, settings.slowSpeed);
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			VATS::CutTest::Cancel();
			VATS::TimeControl::Release("loading a game");
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			SKSE::log::info("Dismembering Framework: {}", DismemberingFramework::Get() ? "connected" : "NOT FOUND");
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SKSE::log::info("SkyrimVATS {} on game {}", SKSE::GetPluginVersion().string("."), REL::Module::get().version().string("."));

	if (REL::Module::IsVR()) {
		SKSE::log::error("Skyrim VR is not supported");
		return false;
	}
	return SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
}
