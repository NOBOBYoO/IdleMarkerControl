#include "KeyCodes.hpp"

#include <array>
#include <format>

#ifndef WIN32_LEAN_AND_MEAN
#	define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#	define NOMINMAX
#endif
#include <Windows.h>

namespace IMC::KeyCodes
{
	namespace
	{
		struct Entry
		{
			std::uint32_t dik;
			std::uint32_t vk;
			const char* name;
		};

		constexpr std::array kTable{
			Entry{ 0x01, 0x1B, "Esc" },
			Entry{ 0x02, 0x31, "1" },
			Entry{ 0x03, 0x32, "2" },
			Entry{ 0x04, 0x33, "3" },
			Entry{ 0x05, 0x34, "4" },
			Entry{ 0x06, 0x35, "5" },
			Entry{ 0x07, 0x36, "6" },
			Entry{ 0x08, 0x37, "7" },
			Entry{ 0x09, 0x38, "8" },
			Entry{ 0x0A, 0x39, "9" },
			Entry{ 0x0B, 0x30, "0" },
			Entry{ 0x0C, 0xBD, "-" },
			Entry{ 0x0D, 0xBB, "=" },
			Entry{ 0x0E, 0x08, "Backspace" },
			Entry{ 0x0F, 0x09, "Tab" },
			Entry{ 0x10, 0x51, "Q" },
			Entry{ 0x11, 0x57, "W" },
			Entry{ 0x12, 0x45, "E" },
			Entry{ 0x13, 0x52, "R" },
			Entry{ 0x14, 0x54, "T" },
			Entry{ 0x15, 0x59, "Y" },
			Entry{ 0x16, 0x55, "U" },
			Entry{ 0x17, 0x49, "I" },
			Entry{ 0x18, 0x4F, "O" },
			Entry{ 0x19, 0x50, "P" },
			Entry{ 0x1A, 0xDB, "[" },
			Entry{ 0x1B, 0xDD, "]" },
			Entry{ 0x1C, 0x0D, "Enter" },
			Entry{ 0x1D, 0xA2, "LCtrl" },
			Entry{ 0x1E, 0x41, "A" },
			Entry{ 0x1F, 0x53, "S" },
			Entry{ 0x20, 0x44, "D" },
			Entry{ 0x21, 0x46, "F" },
			Entry{ 0x22, 0x47, "G" },
			Entry{ 0x23, 0x48, "H" },
			Entry{ 0x24, 0x4A, "J" },
			Entry{ 0x25, 0x4B, "K" },
			Entry{ 0x26, 0x4C, "L" },
			Entry{ 0x27, 0xBA, ";" },
			Entry{ 0x28, 0xDE, "'" },
			Entry{ 0x29, 0xC0, "`" },
			Entry{ 0x2A, 0xA0, "LShift" },
			Entry{ 0x2B, 0xDC, "\\" },
			Entry{ 0x2C, 0x5A, "Z" },
			Entry{ 0x2D, 0x58, "X" },
			Entry{ 0x2E, 0x43, "C" },
			Entry{ 0x2F, 0x56, "V" },
			Entry{ 0x30, 0x42, "B" },
			Entry{ 0x31, 0x4E, "N" },
			Entry{ 0x32, 0x4D, "M" },
			Entry{ 0x33, 0xBC, "," },
			Entry{ 0x34, 0xBE, "." },
			Entry{ 0x35, 0xBF, "/" },
			Entry{ 0x36, 0xA1, "RShift" },
			Entry{ 0x37, 0x6A, "Num*" },
			Entry{ 0x38, 0xA4, "LAlt" },
			Entry{ 0x39, 0x20, "Space" },
			Entry{ 0x3A, 0x14, "Caps" },
			Entry{ 0x3B, 0x70, "F1" },
			Entry{ 0x3C, 0x71, "F2" },
			Entry{ 0x3D, 0x72, "F3" },
			Entry{ 0x3E, 0x73, "F4" },
			Entry{ 0x3F, 0x74, "F5" },
			Entry{ 0x40, 0x75, "F6" },
			Entry{ 0x41, 0x76, "F7" },
			Entry{ 0x42, 0x77, "F8" },
			Entry{ 0x43, 0x78, "F9" },
			Entry{ 0x44, 0x79, "F10" },
			Entry{ 0x45, 0x90, "NumLock" },
			Entry{ 0x46, 0x91, "ScrLk" },
			Entry{ 0x47, 0x67, "Num7" },
			Entry{ 0x48, 0x68, "Num8" },
			Entry{ 0x49, 0x69, "Num9" },
			Entry{ 0x4A, 0x6D, "Num-" },
			Entry{ 0x4B, 0x64, "Num4" },
			Entry{ 0x4C, 0x65, "Num5" },
			Entry{ 0x4D, 0x66, "Num6" },
			Entry{ 0x4E, 0x6B, "Num+" },
			Entry{ 0x4F, 0x61, "Num1" },
			Entry{ 0x50, 0x62, "Num2" },
			Entry{ 0x51, 0x63, "Num3" },
			Entry{ 0x52, 0x60, "Num0" },
			Entry{ 0x53, 0x6E, "Num." },
			Entry{ 0x57, 0x7A, "F11" },
			Entry{ 0x58, 0x7B, "F12" },
			Entry{ 0x9C, 0x0D, "NumEnter" },
			Entry{ 0x9D, 0xA3, "RCtrl" },
			Entry{ 0xB5, 0x6F, "Num/" },
			Entry{ 0xB7, 0x2C, "PrtSc" },
			Entry{ 0xB8, 0xA5, "RAlt" },
			Entry{ 0xC5, 0x13, "Pause" },
			Entry{ 0xC7, 0x24, "Home" },
			Entry{ 0xC8, 0x26, "Up" },
			Entry{ 0xC9, 0x21, "PgUp" },
			Entry{ 0xCB, 0x25, "Left" },
			Entry{ 0xCD, 0x27, "Right" },
			Entry{ 0xCF, 0x23, "End" },
			Entry{ 0xD0, 0x28, "Down" },
			Entry{ 0xD1, 0x22, "PgDn" },
			Entry{ 0xD2, 0x2D, "Ins" },
			Entry{ 0xD3, 0x2E, "Del" },
			Entry{ 0xDD, 0x5D, "Apps" },
		};

		[[nodiscard]] const Entry* Find(const std::uint32_t a_dik) noexcept
		{
			for (const auto& entry : kTable) {
				if (entry.dik == a_dik) {
					return &entry;
				}
			}
			return nullptr;
		}
	}

	std::uint32_t DikToVirtualKey(const std::uint32_t a_dik) noexcept
	{
		const auto* entry = Find(a_dik);
		return entry ? entry->vk : 0;
	}

	bool IsKeyDown(const std::uint32_t a_vk) noexcept
	{
		return a_vk != 0 && (::GetAsyncKeyState(static_cast<int>(a_vk)) & 0x8000) != 0;
	}

	bool GameWindowFocused() noexcept
	{
		const auto window = ::GetForegroundWindow();
		if (!window) {
			return false;
		}
		DWORD pid{ 0 };
		::GetWindowThreadProcessId(window, &pid);
		return pid == ::GetCurrentProcessId();
	}

	std::string DikName(const std::uint32_t a_dik)
	{
		if (a_dik == 0) {
			return {};
		}
		if (const auto* entry = Find(a_dik)) {
			return entry->name;
		}
		return std::format("0x{:02X}", a_dik);
	}

	std::uint32_t VirtualKeyToDik(const std::uint32_t a_vk, const bool a_numpadEnter) noexcept
	{
		if (a_vk == 0x0D) {
			return a_numpadEnter ? 0x9C : 0x1C;
		}
		for (const auto& entry : kTable) {
			if (entry.vk == a_vk) {
				return entry.dik;
			}
		}
		return 0;
	}

	Conflict CheckConflict(const std::uint32_t a_dik) noexcept
	{
		constexpr std::uint32_t kVanilla[]{
			0x01, 0x29, 0x0F, 0x12, 0x13, 0x10, 0x39, 0x11, 0x1E, 0x1F, 0x20, 0x2F,
			0xC8, 0xCB, 0xCD, 0xD0, 0x1C, 0x3A, 0x43, 0x2A, 0x36, 0x1D, 0x9D, 0x38, 0xB8,
			0xB7, 0x58,
		};
		constexpr std::uint32_t kPlaceEverywhere[]{
			0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x57,
			0xD2, 0xD3, 0xC7, 0xCF, 0xC9, 0xD1, 0x0E,
			0x37, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x9C, 0xB5,
			0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x0B, 0x0D, 0x35, 0x33, 0x34,
		};
		for (const auto dik : kVanilla) {
			if (dik == a_dik) {
				return Conflict::kVanilla;
			}
		}
		for (const auto dik : kPlaceEverywhere) {
			if (dik == a_dik) {
				return Conflict::kPlaceEverywhere;
			}
		}
		return Conflict::kNone;
	}

	bool PlaceEverywhereLoaded() noexcept
	{
		return ::GetModuleHandleW(L"place.dll") != nullptr;
	}
}
