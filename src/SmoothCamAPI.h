#pragma once

// The part of SmoothCam's public interface that SkyVATS uses, after SmoothCamAPI.h by mwilsnd,
// which its author offers to other mods for copying. The order of the functions must not change.
namespace SmoothCamAPI
{
	inline constexpr auto kPluginName = "SmoothCam";

	enum class APIResult : std::uint8_t
	{
		OK,
		NotOwner,
		MustKeep,
		AlreadyGiven,
		AlreadyTaken,
		BadThread,
	};

	class IVSmoothCam1
	{
	public:
		virtual unsigned long      GetSmoothCamThreadId() const noexcept = 0;
		virtual APIResult          RequestCameraControl(SKSE::PluginHandle a_me) noexcept = 0;
		virtual APIResult          RequestCrosshairControl(SKSE::PluginHandle a_me, bool a_restore = true) noexcept = 0;
		virtual APIResult          RequestStealthMeterControl(SKSE::PluginHandle a_me, bool a_restore = true) noexcept = 0;
		virtual SKSE::PluginHandle GetCameraOwner() const noexcept = 0;
		virtual SKSE::PluginHandle GetCrosshairOwner() const noexcept = 0;
		virtual SKSE::PluginHandle GetStealthMeterOwner() const noexcept = 0;
		virtual APIResult          ReleaseCameraControl(SKSE::PluginHandle a_me) noexcept = 0;
	};

	struct InterfaceRequest
	{
		std::uint8_t version{ 0 };  // V1
	};

	struct PluginCommand
	{
		std::uint32_t header{ 0x9007CA50 };
		std::uint8_t  type{ 0 };  // ask for the interface
		void*         request{ nullptr };
	};
	static_assert(sizeof(PluginCommand) == 0x10);

	struct InterfaceContainer
	{
		void*        instance{ nullptr };
		std::uint8_t version{ 0 };
	};

	struct PluginResponse
	{
		std::uint8_t type{ 0 };  // 0 error, 1 here it is
		void*        data{ nullptr };
	};
	static_assert(sizeof(PluginResponse) == 0x10);
}
