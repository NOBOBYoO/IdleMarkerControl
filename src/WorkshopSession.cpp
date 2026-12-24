#include "WorkshopSession.hpp"

#include "Config.hpp"
#include "IdleScanner.hpp"
#include "InputHandler.hpp"
#include "Interface.hpp"
#include "KeyCodes.hpp"
#include "LabelHud.hpp"
#include "MenuGuard.hpp"
#include "OverlayManager.hpp"
#include "SettingsPanel.hpp"
#include "StatusHud.hpp"

#include "RE/B/BGSLocation.hpp"
#include "RE/H/HUDMenuUtils.hpp"
#include "RE/P/PlayerCharacter.hpp"
#include "RE/T/TESFullName.hpp"
#include "RE/T/TESObjectREFR.hpp"
#include "RE/W/Workshop.hpp"

#include <chrono>
#include <cmath>
#include <optional>

namespace IMC
{
	namespace
	{
		[[nodiscard]] std::optional<float> OffCentre(const RE::NiPoint3& a_marker)
		{
			constexpr float kAspect{ 16.0F / 9.0F };
			std::optional<float> best;
			for (const float height : { 10.0F, 40.0F, 70.0F, 100.0F }) {
				const auto at = RE::HUDMenuUtils::WorldPtToScreenPt3({ a_marker.x, a_marker.y, a_marker.z + height });
				if (at.z < 0.0F || at.x < 0.0F || at.x > 1.0F || at.y < 0.0F || at.y > 1.0F) {
					continue;
				}
				const auto off = std::hypot((at.x - 0.5F) * kAspect, at.y - 0.5F);
				best = std::min(best.value_or(off), off);
			}
			return best;
		}

		[[nodiscard]] std::string SettlementName(const RE::TESObjectREFR& a_workshop)
		{
			const auto* location = a_workshop.GetCurrentLocation();
			const auto* named = location ? RE::DynamicCast<const RE::TESFullName*>(location) : nullptr;
			const auto* name = named ? named->GetFullName() : nullptr;
			return name ? name : "";
		}
	}

	WorkshopSession::WorkshopSession() :
		_hologramsVisible(Config::Get().InitialHologramsVisible())
	{
		Publish();
		REX::LogInformation(
			"IMC: holograms start {} ({}).",
			_hologramsVisible ? "shown" : "hidden",
			Config::Get().rememberHologramState && Config::Get().savedHologramsVisible ? "remembered state" : "bShowOnStart");
	}

	WorkshopSession& WorkshopSession::Get()
	{
		static WorkshopSession instance;
		return instance;
	}

	const TrackedIdle* WorkshopSession::Focused() const noexcept
	{
		if (_focusedIndex < 0 || static_cast<std::size_t>(_focusedIndex) >= _idles.size()) {
			return nullptr;
		}
		return &_idles[static_cast<std::size_t>(_focusedIndex)];
	}

	void WorkshopSession::Publish() noexcept
	{
		std::size_t enabled{ 0 };
		for (const auto& idle : _idles) {
			if (idle.enabled) {
				++enabled;
			}
		}
		_pubMarkers.store(_inWorkshop ? _idles.size() : 0, std::memory_order_release);
		_pubEnabled.store(_inWorkshop ? enabled : 0, std::memory_order_release);
		_pubVisible.store(_hologramsVisible, std::memory_order_release);
		_pubHasFocus.store(_inWorkshop && Focused() != nullptr, std::memory_order_release);
		_pubInWorkshop.store(_inWorkshop, std::memory_order_release);
	}

	void WorkshopSession::ClearOverlays()
	{
		for (auto& idle : _idles) {
			OverlayManager::Get().DestroyOverlay(idle);
		}
		_idles.clear();
		_focusedIndex = -1;
	}

	void WorkshopSession::Refresh(RE::TESObjectREFR& a_workshop)
	{
		auto& overlays = OverlayManager::Get();
		overlays.SetHidden(_idles, false);
		auto found = ScanWorkshopIdles(a_workshop);
		for (auto& idle : found) {
			const auto old = std::ranges::find(_idles, idle.idleFormId, &TrackedIdle::idleFormId);
			if (old == _idles.end() || !old->overlay.get()) {
				continue;
			}
			idle.overlay = old->overlay;
			old->overlay.reset();
			if (idle.enabled != old->enabled) {
				overlays.RefreshVisual(idle);
			}
		}
		ClearOverlays();
		_idles = std::move(found);
		overlays.Sync(_idles);
		REX::LogInformation("IMC: found {} idle markers in workshop {:08X}.", _idles.size(), a_workshop.GetFormID());
	}

	void WorkshopSession::Enter(RE::TESObjectREFR& a_workshop)
	{
		ClearOverlays();
		_workshop = a_workshop.GetHandle();
		_settlement = SettlementName(a_workshop);
		_inWorkshop = true;
		if (_hologramsVisible) {
			Refresh(a_workshop);
		} else {
			REX::LogInformation("IMC: workshop {:08X} entered with holograms hidden.", a_workshop.GetFormID());
		}

		_labelCleared = false;
		LabelHud::Get().SetVisible(true);
		Publish();
	}

	void WorkshopSession::Exit()
	{
		_inWorkshop = false;
		_settlement.clear();
		LabelHud::Get().SetVisible(false);
		ClearOverlays();
		_workshop.reset();
		Publish();
	}

	void WorkshopSession::OnWorkshopMode(RE::TESObjectREFR* a_workshop, const bool a_start)
	{
		if (!a_start) {
			if (_inWorkshop) {
				Exit();
			}
			return;
		}
		if (a_workshop) {
			if (_inWorkshop && _workshop.get().get() == a_workshop) {
				return;
			}
			Enter(*a_workshop);
			return;
		}
		TryEnterCurrentWorkshop();
	}

	void WorkshopSession::TryEnterCurrentWorkshop()
	{
		if (_inWorkshop) {
			return;
		}

		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			REX::LogWarning("IMC: cannot enter workshop session; player missing.");
			return;
		}

		if (auto* workshop = RE::Workshop::FindNearestValidWorkshop(*player)) {
			Enter(*workshop);
			return;
		}

		REX::LogWarning("IMC: workshop menu is open but no nearby workshop was found.");
	}

	void WorkshopSession::Rescan()
	{
		if (!_inWorkshop || !_hologramsVisible) {
			return;
		}
		if (auto* workshop = _workshop.get().get()) {
			Refresh(*workshop);
		}
		RefreshFocus();
	}

	bool WorkshopSession::PollHotkey()
	{
		auto& panel = SettingsPanel::Get();
		const auto& config = Config::Get();
		const auto now = std::chrono::steady_clock::now();
		const bool focused = KeyCodes::GameWindowFocused();

		const auto dik = config.toggleKey;
		const auto vk = KeyCodes::DikToVirtualKey(dik);
		const bool down = vk != 0 && focused && KeyCodes::IsKeyDown(vk);

		const bool pressed = down && !_hotkeyWasDown;
		const bool released = !down && _hotkeyWasDown;
		_hotkeyWasDown = down;

		if (!_hotkeyArmed) {
			_hotkeyArmed = true;
			_pressValid = false;
			return false;
		}

		const bool panelOpen = panel.IsOpen();
		if (pressed) {
			_pressStart = now;
			_holdFired = false;
			_pressValid = true;
			_pressWhileOpen = panelOpen;
			if (!panelOpen && MenuGuard::Blocked()) {
				_pressValid = false;
			}
		}

		if (panelOpen) {
			if (panel.Capturing()) {
				_pressValid = false;
				return false;
			}
			if (released && _pressValid && _pressWhileOpen) {
				_pressValid = false;
				panel.RequestClose();
			}
			return false;
		}

		if (!_pressValid) {
			return false;
		}

		if (down && !_holdFired && !_pressWhileOpen) {
			const auto held = std::chrono::duration<float>(now - _pressStart).count();
			if (held >= std::clamp(config.settingsHoldSeconds, 0.3F, 5.0F)) {
				_holdFired = true;
				if (std::string reason; !MenuGuard::OnlyAllowedMenusOpen(&reason)) {
					REX::LogDebug("IMC: hotkey hold ignored ({} opened).", reason);
					return false;
				}
				if (_inWorkshop || config.settingsAnywhere) {
					REX::LogDebug("IMC: hotkey {} held {:.1f}s; opening settings.", KeyCodes::DikName(dik), held);
					panel.RequestToggle();
				}
			}
			return false;
		}

		if (!released) {
			return false;
		}
		_pressValid = false;
		if (_holdFired || _pressWhileOpen || !_inWorkshop) {
			return false;
		}
		if (std::string reason; !MenuGuard::WorkshopInputAllowed(&reason)) {
			REX::LogDebug("IMC: hotkey {} tap ignored ({}).", KeyCodes::DikName(dik), reason);
			return false;
		}

		REX::LogDebug("IMC: hotkey {} tapped in workshop mode.", KeyCodes::DikName(dik));
		ToggleHolograms();
		return true;
	}

	void WorkshopSession::ClearFocus()
	{
		_focusedIndex = -1;
		if (!_labelCleared) {
			LabelHud::Get().Update(nullptr);
			_labelCleared = true;
		}
	}

	void WorkshopSession::UpdateFocus()
	{
		if (auto& input = InputHandler::Get(); !input.Registered()) {
			const auto now = std::chrono::steady_clock::now();
			if (now - _lastRegisterTry > std::chrono::seconds(1)) {
				_lastRegisterTry = now;
				(void)input.Register();
			}
		}

		MenuGuard::Tick();
		Interface::Tick();

		if (!_inWorkshop && MenuGuard::WorkshopMenuOpen()) {
			TryEnterCurrentWorkshop();
		}

		if (_inWorkshop) {
			OverlayManager::Get().ProcessPendingTints(_idles);
		}

		const bool toggled = PollHotkey();
		SettingsPanel::Get().Tick();
		if (toggled) {
			return;
		}

		StatusHud::Get().Update(_inWorkshop, _hologramsVisible);
		RefreshFocus();
	}

	void WorkshopSession::RefreshFocus()
	{
		if (!_inWorkshop || !_hologramsVisible || !MenuGuard::OnlyAllowedMenusOpen()) {
			ClearFocus();
			Publish();
			return;
		}

		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			ClearFocus();
			Publish();
			return;
		}

		const auto& config = Config::Get();
		const auto playerPos = player->GetPosition();
		const auto focusRadius = config.focusRadius > 0.0F ? config.focusRadius : 150.0F;
		const auto focusRadiusSq = focusRadius * focusRadius;

		std::int32_t bestIndex{ -1 };
		float bestScore{ 1.0e12F };

		for (std::int32_t i = 0; i < static_cast<std::int32_t>(_idles.size()); ++i) {
			auto* idle = _idles[static_cast<std::size_t>(i)].idle.get().get();
			if (!idle) {
				continue;
			}

			const auto pos = idle->GetPosition();
			const RE::NiPoint3 world{ pos.x, pos.y, pos.z };
			const auto distSq = world.DistanceSquared({ playerPos.x, playerPos.y, playerPos.z });
			if (distSq > focusRadiusSq) {
				continue;
			}

			auto score = OffCentre(world);
			if (!score) {
				continue;
			}
			*score += 0.1F * std::sqrt(distSq) / focusRadius;
			if (i == _focusedIndex) {
				*score -= 0.03F;
			}
			if (*score < bestScore) {
				bestScore = *score;
				bestIndex = i;
			}
		}

		_focusedIndex = bestIndex;
		const auto* focused = Focused();
		LabelHud::Get().Update(focused);
		_labelCleared = focused == nullptr;
		Publish();
	}

	void WorkshopSession::ToggleHolograms()
	{
		_hologramsVisible = !_hologramsVisible;
		REX::LogDebug("IMC: holograms {}.", _hologramsVisible ? "shown" : "hidden");
		if (!Config::Get().SaveHologramState(_hologramsVisible)) {
			REX::LogWarning("IMC: could not save the hologram state to {}.", Config::Get().Path().string());
		}

		if (_inWorkshop) {
			if (!_hologramsVisible) {
				OverlayManager::Get().SetHidden(_idles, true);
			} else if (auto* workshop = _workshop.get().get()) {
				Refresh(*workshop);
			}
		}
		StatusHud::Get().Update(_inWorkshop, _hologramsVisible);
		RefreshFocus();
	}

	void WorkshopSession::ToggleFocused()
	{
		if (!_inWorkshop || !_hologramsVisible) {
			return;
		}
		if (std::string reason; !MenuGuard::WorkshopInputAllowed(&reason)) {
			REX::LogDebug("IMC: Activate toggle dropped ({}).", reason);
			return;
		}

		RefreshFocus();
		auto* focused = const_cast<TrackedIdle*>(Focused());
		if (!focused) {
			return;
		}

		auto* idle = focused->idle.get().get();
		if (!idle) {
			return;
		}

		const bool enable = !IsIdleEnabled(*idle);
		SetIdleEnabled(*idle, enable);
		focused->enabled = IsIdleEnabled(*idle);
		OverlayManager::Get().RefreshVisual(*focused);

		REX::LogDebug("IMC: {} {:08X} turned {}.", focused->displayName, focused->idleFormId, focused->enabled ? "on" : "off");

		LabelHud::Get().Update(focused);
		Publish();
	}
}
