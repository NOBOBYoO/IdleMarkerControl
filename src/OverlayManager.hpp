#pragma once

#include "RE/B/BSPointerHandle.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace RE
{
	class TESObjectREFR;
}

namespace IMC
{
	struct TrackedIdle
	{
		RE::ObjectRefHandle idle;
		RE::ObjectRefHandle overlay;
		std::uint32_t idleFormId{ 0 };
		std::string displayName;
		bool enabled{ true };
	};

	class OverlayManager
	{
	public:
		[[nodiscard]] static OverlayManager& Get();

		void Sync(std::vector<TrackedIdle>& a_idles);
		void SetHidden(std::vector<TrackedIdle>& a_idles, bool a_hidden);
		void RefreshVisual(TrackedIdle& a_idle);
		void DestroyOverlay(TrackedIdle& a_idle);
		void ProcessPendingTints(std::vector<TrackedIdle>& a_idles);

	private:
		OverlayManager() = default;

		[[nodiscard]] RE::TESObjectREFR* PlaceOverlay(RE::TESObjectREFR& a_idle);
		void Replace(TrackedIdle& a_idle);
	};
}
