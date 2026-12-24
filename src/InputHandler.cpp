#include "InputHandler.hpp"

#include "Config.hpp"
#include "KeyCodes.hpp"
#include "MainThread.hpp"
#include "MenuGuard.hpp"
#include "SettingsPanel.hpp"
#include "WorkshopSession.hpp"

#include "RE/B/BSFixedString.hpp"
#include "RE/B/BS_BUTTON_CODE.hpp"
#include "RE/B/ButtonEvent.hpp"
#include "RE/C/ControlMap.hpp"
#include "RE/I/IDEvent.hpp"
#include "RE/I/INPUT_DEVICE.hpp"
#include "RE/I/INPUT_EVENT_TYPE.hpp"
#include "RE/I/InputEvent.hpp"
#include "RE/M/MenuControls.hpp"
#include "RE/U/UserEvents.hpp"

#include <array>
#include <ranges>
#include <string_view>

namespace IMC
{
	namespace
	{
		constexpr std::string_view kActivate{ "Activate" };

		void StopEvent(const RE::InputEvent* a_event)
		{
			if (!a_event) {
				return;
			}
			auto* event = const_cast<RE::InputEvent*>(a_event);
			event->handled = RE::InputEvent::HANDLED_RESULT::kStop;
			if (event->HasIDCode()) {
				static_cast<RE::IDEvent*>(event)->disabled = true;
			}
		}

		[[nodiscard]] bool EventNamedActivate(const RE::BSFixedString& a_name)
		{
			return a_name == kActivate.data();
		}

		[[nodiscard]] bool IsActivateEvent(const RE::ButtonEvent& a_event)
		{
			if (EventNamedActivate(a_event.QUserEvent()) || EventNamedActivate(a_event.QRawUserEvent())) {
				return true;
			}

			auto* map = RE::ControlMap::GetSingleton();
			if (!map) {
				return a_event.QIDCode() == static_cast<std::uint32_t>(RE::BS_BUTTON_CODE::kE);
			}

			const auto device = a_event.device.get();
			const auto id = a_event.QIDCode();
			static constexpr std::array kContexts{
				RE::UserEvents::INPUT_CONTEXT_ID::kMainGameplay,
				RE::UserEvents::INPUT_CONTEXT_ID::kWorkshop,
				RE::UserEvents::INPUT_CONTEXT_ID::kWorkshopAddendum,
			};
			for (const auto context : kContexts) {
				if (const auto name = map->GetControlNameByKeyCode(id, device, context)) {
					if (EventNamedActivate(*name)) {
						return true;
					}
				}
			}
			return false;
		}
	}

	InputHandler& InputHandler::Get()
	{
		static InputHandler instance;
		return instance;
	}

	bool InputHandler::Register()
	{
		auto& self = Get();
		auto* menuControls = RE::MenuControls::GetSingleton();
		if (!menuControls) {
			REX::LogWarning("IMC: could not register interact toggle.");
			return false;
		}

		auto& handlers = menuControls->handlers;
		if (std::ranges::contains(handlers, static_cast<RE::BSInputEventUser*>(&self))) {
			self._registered = true;
			return true;
		}

		handlers.insert(handlers.begin(), &self);
		self._registered = true;
		REX::LogDebug("IMC: interact handler registered ({} input handlers).", handlers.size());

		const auto dik = Config::Get().toggleKey;
		const auto vk = KeyCodes::DikToVirtualKey(dik);
		if (dik != 0 && vk == 0) {
			REX::LogWarning("IMC: iToggleKey=0x{:02X} is not a known DirectInput scan code; hologram hotkey disabled.", dik);
		} else if (dik != 0) {
			REX::LogDebug("IMC: hologram hotkey {} (scan 0x{:02X} -> key code 0x{:02X}, polled in workshop mode).", KeyCodes::DikName(dik), dik, vk);
		}
		return true;
	}

	bool InputHandler::ShouldHandleEvent(const RE::InputEvent* a_event)
	{
		return a_event && a_event->Is(RE::INPUT_EVENT_TYPE::kButton);
	}

	void InputHandler::OnButtonEvent(const RE::ButtonEvent* a_event)
	{
		if (!a_event) {
			return;
		}
		if (SettingsPanel::Get().IsOpen()) {
			if (a_event->QAnalogValue() != 0.0F) {
				StopEvent(a_event);
			}
			return;
		}
		auto& session = WorkshopSession::Get();
		if (!session.InWorkshop()) {
			return;
		}

		if (!session.HologramsVisible()) {
			return;
		}
		if (!IsActivateEvent(*a_event)) {
			return;
		}
		{
			std::string reason;
			const bool blocked = !MenuGuard::WorkshopInputAllowed(&reason);
			if (a_event->QJustPressed() && Config::Get().verboseLogging) {
				REX::LogDebug("IMC: Activate pressed in workshop; {}; open menus: {}.",
					blocked ? "ignored (" + reason + ")" : std::string{ "accepted" }, MenuGuard::DescribeOpen());
			}
			if (blocked) {
				return;
			}
		}

		if (!session.HasFocus()) {
			return;
		}

		StopEvent(a_event);
		if (!a_event->QJustPressed()) {
			return;
		}

		MainThread::Post([]() { WorkshopSession::Get().ToggleFocused(); });
	}
}
