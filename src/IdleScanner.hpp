#pragma once

#include "OverlayManager.hpp"

#include <vector>

namespace RE
{
	class TESObjectREFR;
}

namespace IMC
{
	[[nodiscard]] std::vector<TrackedIdle> ScanWorkshopIdles(RE::TESObjectREFR& a_workshop);
	[[nodiscard]] bool IsIdleEnabled(const RE::TESObjectREFR& a_ref);
	void SetIdleEnabled(RE::TESObjectREFR& a_ref, bool a_enabled);
}
