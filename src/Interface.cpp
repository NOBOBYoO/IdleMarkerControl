#include "Interface.hpp"

#include "MainThread.hpp"
#include "MenuGuard.hpp"
#include "SettingsPanel.hpp"

#include "RE/B/BSGraphics_RendererData.hpp"
#include "RE/B/BSInputEnableLayer.hpp"
#include "RE/B/BSInputEnableManager.hpp"
#include "RE/M/MenuCursor.hpp"
#include "RE/O/OtherInputEvents.hpp"
#include "RE/U/UserEvents.hpp"
#include "REL/Memory.hpp"
#include "REX/W32/KERNEL32.hpp"

#include <mutex>

namespace IMC::Interface
{
	namespace
	{
		std::atomic<imc_ui::Host*> g_host{ nullptr };
		bool g_cursorRegistered{ false };

		void CaptureControls(const bool a_capture)
		{
			static RE::BSTSmartPointer<RE::BSInputEnableLayer> layer;
			auto* manager = RE::BSInputEnableManager::GetSingleton();
			if (!manager || (!a_capture && !layer)) {
				return;
			}
			if (!layer && !manager->AllocateNewLayer(layer, "IdleMarkerControl")) {
				REX::LogWarning("IMC: could not turn the game's controls off for the settings panel.");
				return;
			}
			if (!layer) {
				return;
			}
			using Other = RE::OtherInputEvents::OTHER_EVENT_FLAG;
			constexpr auto kOther = static_cast<Other>(
				std::to_underlying(Other::kFavorites) | std::to_underlying(Other::kActivation) |
				std::to_underlying(Other::kPipboyLight) | std::to_underlying(Other::kZKey) | std::to_underlying(Other::kVATS));
			const auto id = layer->GetLayerID();
			const auto sender = RE::UserEvents::SENDER_ID::kMenu;
			manager->EnableUserEvent(id, RE::UserEvents::USER_EVENT_FLAG::kAll, !a_capture, sender);
			manager->EnableOtherEvent(id, kOther, !a_capture, sender);
			if (!a_capture) {
				layer.reset();
			}
		}

		void RegisterCursor(const bool a_register)
		{
			auto* cursor = RE::MenuCursor::GetSingleton();
			if (!cursor || a_register == g_cursorRegistered) {
				return;
			}
			g_cursorRegistered = a_register;
			if (a_register) {
				++cursor->registeredCursors;
			} else if (cursor->registeredCursors > 0) {
				--cursor->registeredCursors;
			}
		}

		void FreePointer(imc_ui::Host& a_host)
		{
			if (auto* cursor = RE::MenuCursor::GetSingleton()) {
				if (cursor->leftConstraintPct != 0.0F || cursor->rightConstraintPct != 0.0F ||
					cursor->topConstraintPct != 0.0F || cursor->bottomConstraintPct != 0.0F) {
					cursor->leftConstraintPct = 0.0F;
					cursor->rightConstraintPct = 0.0F;
					cursor->topConstraintPct = 0.0F;
					cursor->bottomConstraintPct = 0.0F;
				}
			}
			a_host.HoldPointer();
		}
	}

	void Start()
	{
		if (g_host) {
			return;
		}
		auto* data = RE::BSGraphics::RendererData::GetSingleton();
		auto* chain = data ? data->renderWindow[0].swapChain : nullptr;
		if (chain) {
			g_host = imc_ui::Host::Install(
				chain,
				[](const std::uintptr_t a_slot, const std::uintptr_t a_replacement) { return !REL::WriteSafeData(a_slot, a_replacement); },
				[](const imc_ui::Event a_event, const std::string& a_argument) {
					MainThread::Post([a_event, a_argument]() { SettingsPanel::Get().OnEvent(a_event, a_argument); });
				},
				[](const char* a_message) { REX::LogInformation("IMC: {}", a_message); });
		}
		if (auto* host = g_host.load()) {
			host->Prepare();
		} else {
			REX::LogWarning(
				"IMC: the interface could not attach to the game's renderer. No labels and no settings panel; edit IdleMarkerControl.ini for settings.");
		}
	}

	imc_ui::Host* Get() noexcept
	{
		return g_host.load(std::memory_order_acquire);
	}

	imc_ui::Health State() noexcept
	{
		const auto* host = Get();
		return host ? host->State() : imc_ui::Health::kFailed;
	}

	void OpenPanel(const imc_ui::Settings& a_settings)
	{
		auto* host = Get();
		if (!host) {
			return;
		}
		CaptureControls(true);
		RegisterCursor(true);
		host->OpenPanel(a_settings);
		Tick();
	}

	void ClosePanel()
	{
		if (auto* host = Get()) {
			host->ClosePanel();
		}
		RegisterCursor(false);
		CaptureControls(false);
		Tick();
	}

	bool DashboardOpen()
	{
		if (!REX::W32::GetModuleHandleW(L"NODE.dll") && !REX::W32::GetModuleHandleW(L"NODE.LITE.dll")) {
			return false;
		}
		auto* manager = RE::BSInputEnableManager::GetSingleton();
		if (!manager || static_cast<std::uint32_t>(manager->cachedInputUserEventsFlags) != 0) {
			return false;
		}
		std::scoped_lock lock{ manager->layerLock };
		const auto count = std::min(manager->layers.size(), manager->debugNames.size());
		for (std::uint32_t i = 0; i < count; ++i) {
			const auto& name = manager->debugNames[i];
			if (static_cast<std::uint32_t>(manager->layers[i].inputUserEvents) == 0 && (name == "NODE" || name == "NODE.LITE")) {
				return true;
			}
		}
		return false;
	}

	void Tick()
	{
		auto* host = Get();
		const bool own = host && host->PanelOpen();
		if (own) {
			FreePointer(*host);
		}
		MenuGuard::SetPanel(own ? "IMC settings panel" : DashboardOpen() ? "NODE dashboard" : nullptr);
	}
}
