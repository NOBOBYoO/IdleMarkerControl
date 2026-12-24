#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace IMC
{
	struct Config
	{
		float focusRadius{ 150.0F };
		bool showDisabled{ true };
		float overlayPoseScale{ 1.0F };
		float overlayPoseHeight{ 0.0F };
		std::uint32_t toggleKey{ 0x23 };
		float settingsHoldSeconds{ 1.0F };
		bool settingsAnywhere{ true };
		bool showOnStart{ true };
		bool rememberHologramState{ true };
		std::optional<bool> savedHologramsVisible;
		std::vector<std::string> extraAllowedMenus;
		bool showStatusHud{ true };
		float statusHudX{ 0.842F };
		float statusHudY{ 0.080F };
		bool statusHudRightAlign{ true };
		std::uint32_t uiScalePercent{ 100 };
		std::uint32_t statusHudScalePercent{ 100 };
		bool verboseLogging{ false };

		[[nodiscard]] static Config& Get() noexcept;
		void LoadFromFile(const std::filesystem::path& a_path);

		bool Set(std::string_view a_key, std::string_view a_value);
		void ResetStatusPosition();
		void ResetUiDefaults();
		[[nodiscard]] static std::uint32_t NormalizeScalePercent(std::uint32_t a_value) noexcept;
		bool Save() const;
		[[nodiscard]] bool InitialHologramsVisible() const noexcept;
		bool SaveHologramState(bool a_visible);
		[[nodiscard]] const std::filesystem::path& Path() const noexcept { return _configPath; }

	private:
		struct Entry
		{
			const char* key;
			std::string value;
			bool written{ false };
		};
		bool WriteEntries(std::vector<Entry> a_entries) const;

		std::filesystem::path _configPath;
	};
}
