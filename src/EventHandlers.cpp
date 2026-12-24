#include "EventHandlers.hpp"

#include "Config.hpp"
#include "IdleCatalog.hpp"
#include "InputHandler.hpp"
#include "Interface.hpp"
#include "MainThread.hpp"
#include "MenuGuard.hpp"
#include "SettingsPanel.hpp"
#include "WorkshopSession.hpp"

#include "F4SE/Events.hpp"
#include "F4SE/MessagingInterface.hpp"

#include "RE/B/BSContainer_ForEachResult.hpp"
#include "RE/M/MenuOpenCloseEvent.hpp"
#include "RE/T/TESDataHandler.hpp"
#include "RE/U/UI.hpp"
#include "RE/W/Workshop_WorkshopModeEvent.hpp"

namespace IMC
{
	namespace
	{
		bool g_registered{ false };
		bool g_catalogBuilt{ false };

		void StartFocusTicker()
		{
			MainThread::StartTicker([]() { WorkshopSession::Get().UpdateFocus(); });
		}

		void RegisterGameEvents()
		{
			if (!g_catalogBuilt && RE::TESDataHandler::GetSingleton()) {
				BuildCatalog();
				g_catalogBuilt = true;
			}

			if (g_registered) {
				return;
			}

			const auto workshopOk = F4SE::Events::RegisterForInlineEvent<RE::Workshop::WorkshopModeEvent>(
				[](const RE::Workshop::WorkshopModeEvent& a_event) {
					const auto start = a_event.start;
					const auto handle = a_event.workshopRef ? a_event.workshopRef->GetHandle() : RE::ObjectRefHandle{};
					MainThread::Post([start, handle]() {
						WorkshopSession::Get().OnWorkshopMode(handle.get().get(), start);
					});
					return RE::BSContainer::ForEachResult::kContinue;
				});
			if (!workshopOk) {
				REX::LogWarning("IMC: WorkshopModeEvent was not registered; using WorkshopMenu fallback.");
			}

			if (auto* ui = RE::UI::GetSingleton()) {
				auto* menuEvents = static_cast<RE::BSTEventSource<RE::MenuOpenCloseEvent>*>(ui);
				F4SE::Events::RegisterForInlineEvent<RE::MenuOpenCloseEvent>(
					menuEvents,
					[](const RE::MenuOpenCloseEvent& a_event) {
						if (const char* name = a_event.menuName.c_str()) {
							MenuGuard::OnMenuOpenClose(name, a_event.opening);
						}
						if (a_event.menuName != "WorkshopMenu") {
							return RE::BSContainer::ForEachResult::kContinue;
						}

						const auto opening = a_event.opening;
						MainThread::Post([opening]() {
							if (opening) {
								WorkshopSession::Get().TryEnterCurrentWorkshop();
							} else {
								WorkshopSession::Get().OnWorkshopMode(nullptr, false);
							}
						});
						return RE::BSContainer::ForEachResult::kContinue;
					});
			} else {
				REX::LogWarning("IMC: UI singleton missing; workshop menu fallback delayed.");
			}

			MainThread::Post([]() {
				if (!InputHandler::Get().Register()) {
					REX::LogWarning("IMC: interact handler not registered yet; the focus tick retries.");
				}
			});
			MainThread::Post([]() { Interface::Start(); });
			StartFocusTicker();

			g_registered = true;
			REX::LogDebug("IMC: event handlers registered.");
		}

		void F4SE_API MessageHandler(F4SE::MessagingInterface::Message* a_message)
		{
			if (!a_message) {
				return;
			}

			const auto type = a_message->GetType();
			switch (type) {
			case F4SE::MessagingInterface::MessageType::kGameLoaded:
			case F4SE::MessagingInterface::MessageType::kGameDataReady:
			case F4SE::MessagingInterface::MessageType::kPostLoadGame:
			case F4SE::MessagingInterface::MessageType::kNewGame:
				RegisterGameEvents();
				break;
			case F4SE::MessagingInterface::MessageType::kPreLoadGame:
				SettingsPanel::Get().OnSaveUnloading();
				break;
			default:
				break;
			}
		}
	}

	void RegisterEventHandlers()
	{
		const auto messaging = F4SE::GetMessagingInterface();
		messaging->RegisterListener(REX::NotNull<F4SE::MessagingInterface::EventCallback*>{ MessageHandler });
	}
}
