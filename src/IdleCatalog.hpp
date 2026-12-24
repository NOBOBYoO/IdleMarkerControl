#pragma once

#include <string>
#include <string_view>

namespace RE
{
	class TESForm;
	class TESObjectREFR;
}

namespace IMC
{
	void BuildCatalog();
	[[nodiscard]] std::string_view SkipReason(const RE::TESObjectREFR& a_ref);
	[[nodiscard]] const char* MarkerName(const RE::TESForm& a_base);
	[[nodiscard]] std::string OverlayMeshPath(const RE::TESForm& a_base);

	[[nodiscard]] std::string ToggleKeyLabel();
	[[nodiscard]] std::string HologramKeyLabel();
}
