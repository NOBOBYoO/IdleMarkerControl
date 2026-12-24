#include "SettingsPanel.hpp"

#include "Config.hpp"
#include "IdleCatalog.hpp"
#include "Interface.hpp"
#include "KeyCodes.hpp"
#include "MainThread.hpp"
#include "StatusHud.hpp"
#include "WorkshopSession.hpp"

#include <format>

#ifndef IMC_VERSION
#	define IMC_VERSION "0.0.0"
#endif

namespace IMC
{
	namespace
	{
		using namespace std::chrono_literals;
		using imc_ui::Health;
	}

	SettingsPanel& SettingsPanel::Get()
	{
		static SettingsPanel instance;
		return instance;
	}

	bool SettingsPanel::Capturing() const noexcept
	{
		return _capturing || std::chrono::steady_clock::now() - _captureEndedAt < 400ms;
	}

	void SettingsPanel::RequestToggle()
	{
		if (IsOpen()) {
			Close();
		} else {
			Open();
		}
	}

	void SettingsPanel::RequestClose()
	{
		Close();
	}

	void SettingsPanel::OnSaveUnloading()
	{
		MainThread::Post([]() { Get().Close(); });
	}

	void SettingsPanel::Open()
	{
		_pendingOpen = false;
		switch (Interface::State()) {
		case Health::kReady:
			break;
		case Health::kFailed:
			if (!_loggedUnavailable) {
				_loggedUnavailable = true;
				REX::LogInformation("IMC: the settings panel is not available; edit IdleMarkerControl.ini instead.");
			}
			return;
		default:
			_pendingOpen = true;
			return;
		}
		if (Interface::DashboardOpen()) {
			REX::LogInformation("IMC: the NODE dashboard is open; not opening the settings panel over it.");
			return;
		}

		_capturing = false;
		_lastState = BuildState();
		_lastPush = std::chrono::steady_clock::now();
		Interface::OpenPanel(_lastState);
		_open.store(true, std::memory_order_release);
		REX::LogDebug("IMC: settings panel opened.");
	}

	void SettingsPanel::Close()
	{
		_pendingOpen = false;
		if (!_open.exchange(false, std::memory_order_acq_rel)) {
			return;
		}
		_capturing = false;
		Interface::ClosePanel();
		REX::LogDebug("IMC: settings panel closed.");
	}

	void SettingsPanel::Tick()
	{
		if (_pendingOpen && Interface::State() != Health::kStarting) {
			Open();
		}
		if (!IsOpen()) {
			return;
		}
		if (Interface::State() != Health::kReady) {
			Close();
			return;
		}
		if (std::chrono::steady_clock::now() - _lastPush > 250ms) {
			PushState(false);
		}
	}

	void SettingsPanel::OnEvent(const imc_ui::Event a_event, const std::string_view a_argument)
	{
		switch (a_event) {
		case imc_ui::Event::kClose:
			Close();
			break;
		case imc_ui::Event::kSet:
			HandleSet(a_argument);
			break;
		case imc_ui::Event::kKey:
			HandleKey(a_argument);
			break;
		case imc_ui::Event::kAction:
			HandleAction(a_argument);
			break;
		case imc_ui::Event::kCapture:
			HandleCapture(a_argument);
			break;
		}
	}

	imc_ui::Settings SettingsPanel::BuildState()
	{
		const auto& config = Config::Get();
		const auto& session = WorkshopSession::Get();
		imc_ui::Settings state;
		state.version = IMC_VERSION;
		state.toggleKey = config.toggleKey ? KeyCodes::DikName(config.toggleKey) : std::string{ "None" };
		state.interactKey = ToggleKeyLabel();
		state.inWorkshop = session.InWorkshop();
		state.settlement = session.Settlement();
		state.holograms = session.HologramsVisible();
		state.markers = state.inWorkshop ? session.MarkerCount() : 0;
		state.markersEnabled = state.inWorkshop ? session.EnabledMarkerCount() : 0;
		state.holdSeconds = config.settingsHoldSeconds;
		state.settingsAnywhere = config.settingsAnywhere;
		state.showOnStart = config.showOnStart;
		state.rememberState = config.rememberHologramState;
		state.showStatusHud = config.showStatusHud;
		state.x = config.statusHudX;
		state.y = config.statusHudY;
		state.right = config.statusHudRightAlign;
		state.showDisabled = config.showDisabled;
		state.focusRadius = config.focusRadius;
		state.uiScalePercent = config.uiScalePercent;
		state.labelScalePercent = config.statusHudScalePercent;
		return state;
	}

	void SettingsPanel::PushState(const bool a_force)
	{
		auto* host = Interface::Get();
		if (!host || !IsOpen()) {
			return;
		}
		_lastPush = std::chrono::steady_clock::now();
		auto state = BuildState();
		if (!a_force && state == _lastState) {
			return;
		}
		_lastState = std::move(state);
		host->Set(_lastState);
	}

	void SettingsPanel::PushNotice(const std::string_view a_target, const std::string_view a_level, const std::string_view a_message)
	{
		if (auto* host = Interface::Get()) {
			host->Show({ std::string{ a_target }, std::string{ a_level }, std::string{ a_message } });
		}
	}

	void SettingsPanel::SaveConfig()
	{
		if (!Config::Get().Save()) {
			REX::LogWarning("IMC: could not write {}.", Config::Get().Path().string());
			PushNotice("save", "error", "Could not write IdleMarkerControl.ini (read-only?). Changes apply until you quit.");
		}
	}

	void SettingsPanel::HandleSet(const std::string_view a_arg)
	{
		const auto eq = a_arg.find('=');
		if (eq == std::string_view::npos) {
			return;
		}
		const auto key = a_arg.substr(0, eq);
		const auto value = a_arg.substr(eq + 1);

		if (key == "iToggleKey") {
			return;
		}

		auto& config = Config::Get();
		const bool wasShowDisabled = config.showDisabled;
		if (!config.Set(key, value)) {
			REX::LogWarning("IMC: settings panel sent unknown/invalid setting '{}'.", a_arg);
			return;
		}

		if (key == "bRememberHologramState" && config.rememberHologramState) {
			(void)config.SaveHologramState(WorkshopSession::Get().HologramsVisible());
		}
		if (key == "ShowDisabled" && wasShowDisabled != config.showDisabled) {
			WorkshopSession::Get().Rescan();
		}
		StatusHud::Get().Invalidate();

		REX::LogDebug("IMC: setting {} changed from the settings panel.", a_arg);
		SaveConfig();
		PushState(true);
	}

	void SettingsPanel::HandleKey(const std::string_view a_arg)
	{
		const auto c1 = a_arg.find(':');
		if (c1 == std::string_view::npos) {
			return;
		}
		const std::string target{ a_arg.substr(0, c1) };
		auto rest = a_arg.substr(c1 + 1);
		bool numpad{ false };
		if (const auto c2 = rest.find(':'); c2 != std::string_view::npos) {
			numpad = rest.substr(c2 + 1) == "1";
			rest = rest.substr(0, c2);
		}

		std::uint32_t vk{ 0 };
		try {
			vk = static_cast<std::uint32_t>(std::stoul(std::string{ rest }, nullptr, 0));
		} catch (...) {
			return;
		}

		auto& config = Config::Get();
		if (target != "toggle") {
			return;
		}

		const auto dik = KeyCodes::VirtualKeyToDik(vk, numpad);
		if (dik == 0) {
			PushNotice(target, "error", std::format("That key (code {}) can't be bound. Try a letter or F-key.", vk));
			return;
		}

		const auto name = KeyCodes::DikName(dik);

		std::string level{ "ok" };
		std::string message;
		switch (KeyCodes::CheckConflict(dik)) {
		case KeyCodes::Conflict::kVanilla:
			PushNotice(target, "error", std::format("{} is a vanilla workshop / reserved key. Pick another.", name));
			return;
		case KeyCodes::Conflict::kPlaceEverywhere:
			if (KeyCodes::PlaceEverywhereLoaded()) {
				PushNotice(target, "error", std::format("{} is a Place Everywhere default and PE is loaded. Pick another.", name));
				return;
			}
			level = "warn";
			message = std::format("Bound to {}. Note: {} is a Place Everywhere default (PE is not loaded right now).", name, name);
			break;
		default:
			message = std::format("Bound to {}.", name);
			break;
		}

		config.toggleKey = dik;
		REX::LogDebug("IMC: hotkey set to {} (0x{:02X}) from the settings panel.", name, dik);
		StatusHud::Get().Invalidate();
		SaveConfig();
		PushState(true);
		PushNotice(target, level, message);
	}

	void SettingsPanel::HandleAction(const std::string_view a_arg)
	{
		if (a_arg == "holograms") {
			WorkshopSession::Get().ToggleHolograms();
			PushState(true);
		} else if (a_arg == "labelspot") {
			Config::Get().ResetStatusPosition();
			StatusHud::Get().Invalidate();
			SaveConfig();
			PushState(true);
		} else if (a_arg == "reset") {
			auto& config = Config::Get();
			const bool wasShowDisabled = config.showDisabled;
			config.ResetUiDefaults();
			if (wasShowDisabled != config.showDisabled) {
				WorkshopSession::Get().Rescan();
			}
			StatusHud::Get().Invalidate();
			REX::LogDebug("IMC: settings reset to defaults from the settings panel.");
			SaveConfig();
			PushState(true);
			PushNotice("reset", "ok", "Settings reset to defaults and saved.");
		}
	}

	void SettingsPanel::HandleCapture(const std::string_view a_arg)
	{
		const bool capturing = a_arg == "1";
		if (_capturing && !capturing) {
			_captureEndedAt = std::chrono::steady_clock::now();
		}
		_capturing = capturing;
	}
}
