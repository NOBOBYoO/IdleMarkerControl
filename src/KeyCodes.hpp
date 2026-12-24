#pragma once

#include <cstdint>
#include <string>

namespace IMC::KeyCodes
{
	[[nodiscard]] std::uint32_t DikToVirtualKey(std::uint32_t a_dik) noexcept;

	[[nodiscard]] std::string DikName(std::uint32_t a_dik);

	[[nodiscard]] bool IsKeyDown(std::uint32_t a_vk) noexcept;

	[[nodiscard]] bool GameWindowFocused() noexcept;

	[[nodiscard]] std::uint32_t VirtualKeyToDik(std::uint32_t a_vk, bool a_numpadEnter = false) noexcept;

	enum class Conflict : std::uint8_t
	{
		kNone,
		kVanilla,
		kPlaceEverywhere,
	};

	[[nodiscard]] Conflict CheckConflict(std::uint32_t a_dik) noexcept;

	[[nodiscard]] bool PlaceEverywhereLoaded() noexcept;
}
