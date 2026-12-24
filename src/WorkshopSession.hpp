#pragma once

#include "OverlayManager.hpp"

#include "RE/B/BSPointerHandle.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace RE
{
	class TESObjectREFR;
}

namespace IMC
{
	class WorkshopSession
	{
	public:
		[[nodiscard]] static WorkshopSession& Get();

		void OnWorkshopMode(RE::TESObjectREFR* a_workshop, bool a_start);
		void TryEnterCurrentWorkshop();
		void UpdateFocus();
		void ToggleFocused();
		void ToggleHolograms();
		void Rescan();

		[[nodiscard]] bool InWorkshop() const noexcept { return _pubInWorkshop.load(std::memory_order_acquire); }
		[[nodiscard]] bool HologramsVisible() const noexcept { return _pubVisible.load(std::memory_order_acquire); }
		[[nodiscard]] bool HasFocus() const noexcept { return _pubHasFocus.load(std::memory_order_acquire); }
		[[nodiscard]] std::size_t MarkerCount() const noexcept { return _pubMarkers.load(std::memory_order_acquire); }
		[[nodiscard]] std::size_t EnabledMarkerCount() const noexcept { return _pubEnabled.load(std::memory_order_acquire); }

		[[nodiscard]] const TrackedIdle* Focused() const noexcept;
		[[nodiscard]] const std::string& Settlement() const noexcept { return _settlement; }

	private:
		WorkshopSession();

		void Enter(RE::TESObjectREFR& a_workshop);
		void Exit();
		void Refresh(RE::TESObjectREFR& a_workshop);
		void ClearOverlays();
		void RefreshFocus();
		void ClearFocus();
		void Publish() noexcept;
		[[nodiscard]] bool PollHotkey();

		bool _inWorkshop{ false };
		bool _hologramsVisible{ true };
		RE::ObjectRefHandle _workshop;
		std::string _settlement;
		std::vector<TrackedIdle> _idles;
		std::int32_t _focusedIndex{ -1 };
		bool _labelCleared{ false };
		bool _hotkeyArmed{ false };
		bool _hotkeyWasDown{ false };
		bool _pressValid{ false };
		bool _holdFired{ false };
		bool _pressWhileOpen{ false };
		std::chrono::steady_clock::time_point _pressStart{};
		std::chrono::steady_clock::time_point _lastRegisterTry{};

		std::atomic_bool _pubInWorkshop{ false };
		std::atomic_bool _pubVisible{ true };
		std::atomic_bool _pubHasFocus{ false };
		std::atomic<std::size_t> _pubMarkers{ 0 };
		std::atomic<std::size_t> _pubEnabled{ 0 };
	};
}
