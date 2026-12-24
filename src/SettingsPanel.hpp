#pragma once

#include "../rml/Host.h"

#include <atomic>
#include <chrono>
#include <string>
#include <string_view>

namespace IMC
{
	class SettingsPanel
	{
	public:
		[[nodiscard]] static SettingsPanel& Get();

		void RequestToggle();
		void RequestClose();
		void Tick();
		void OnSaveUnloading();
		void OnEvent(imc_ui::Event a_event, std::string_view a_argument);

		[[nodiscard]] bool IsOpen() const noexcept { return _open.load(std::memory_order_acquire); }
		[[nodiscard]] bool Capturing() const noexcept;

	private:
		SettingsPanel() = default;

		void Open();
		void Close();

		void PushState(bool a_force);
		[[nodiscard]] static imc_ui::Settings BuildState();
		void PushNotice(std::string_view a_target, std::string_view a_level, std::string_view a_message);
		void SaveConfig();

		void HandleSet(std::string_view a_arg);
		void HandleKey(std::string_view a_arg);
		void HandleAction(std::string_view a_arg);
		void HandleCapture(std::string_view a_arg);

		std::atomic_bool _open{ false };
		bool _pendingOpen{ false };
		bool _capturing{ false };
		bool _loggedUnavailable{ false };
		imc_ui::Settings _lastState;
		std::chrono::steady_clock::time_point _lastPush{};
		std::chrono::steady_clock::time_point _captureEndedAt{};
	};
}
