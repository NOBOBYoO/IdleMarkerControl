#include "Config.hpp"

#include <fstream>
#include <format>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace IMC
{
	namespace
	{
		[[nodiscard]] bool ParseBool(const std::string& a_value)
		{
			return a_value == "1" || a_value == "true" || a_value == "True" || a_value == "yes";
		}

		void Trim(std::string& a_text)
		{
			const auto start = a_text.find_first_not_of(" \t\r\n");
			if (start == std::string::npos) {
				a_text.clear();
				return;
			}
			const auto end = a_text.find_last_not_of(" \t\r\n");
			a_text = a_text.substr(start, end - start + 1);
		}
	}

	Config& Config::Get() noexcept
	{
		static Config config;
		return config;
	}

	void Config::LoadFromFile(const std::filesystem::path& a_path)
	{
		_configPath = a_path;

		std::ifstream file{ a_path };
		if (!file.is_open()) {
			return;
		}

		bool ownLabelScale{ false };
		std::string line;
		while (std::getline(file, line)) {
			const auto comment = line.find_first_of("#;");
			if (comment != std::string::npos) {
				line.erase(comment);
			}

			const auto eq = line.find('=');
			if (eq == std::string::npos) {
				continue;
			}

			auto key = line.substr(0, eq);
			auto value = line.substr(eq + 1);
			Trim(key);
			Trim(value);
			if (key.empty() || value.empty()) {
				continue;
			}

			try {
				if (key == "FocusRadius") {
					focusRadius = std::stof(value);
				} else if (key == "ShowDisabled") {
					showDisabled = ParseBool(value);
				} else if (key == "OverlayPoseScale") {
					overlayPoseScale = std::stof(value);
				} else if (key == "OverlayPoseHeight") {
					overlayPoseHeight = std::stof(value);
				} else if (key == "iToggleKey") {
					toggleKey = static_cast<std::uint32_t>(std::stoul(value, nullptr, 0));
				} else if (key == "fSettingsHoldSeconds") {
					settingsHoldSeconds = std::clamp(std::stof(value), 0.3F, 5.0F);
				} else if (key == "UiScalePercent") {
					uiScalePercent = NormalizeScalePercent(static_cast<std::uint32_t>(std::stoul(value)));
				} else if (key == "StatusHudScalePercent") {
					statusHudScalePercent = NormalizeScalePercent(static_cast<std::uint32_t>(std::stoul(value)));
					ownLabelScale = true;
				} else if (key == "bSettingsAnywhere") {
					settingsAnywhere = ParseBool(value);
				} else if (key == "bShowOnStart") {
					showOnStart = ParseBool(value);
				} else if (key == "bRememberHologramState") {
					rememberHologramState = ParseBool(value);
				} else if (key == "bHologramsVisible") {
					savedHologramsVisible = ParseBool(value);
				} else if (key == "sExtraAllowedMenus") {
					extraAllowedMenus.clear();
					std::stringstream list{ value };
					for (std::string name; std::getline(list, name, ',');) {
						Trim(name);
						if (!name.empty()) {
							extraAllowedMenus.push_back(std::move(name));
						}
					}
				} else if (key == "bShowStatusHud") {
					showStatusHud = ParseBool(value);
				} else if (key == "fStatusHudX") {
					statusHudX = std::stof(value);
				} else if (key == "fStatusHudY") {
					statusHudY = std::stof(value);
				} else if (key == "bStatusHudRightAlign") {
					statusHudRightAlign = ParseBool(value);
				} else if (key == "VerboseLogging") {
					verboseLogging = ParseBool(value);
				}
			} catch (...) {
			}
		}
		if (!ownLabelScale) {
			statusHudScalePercent = uiScalePercent;
		}
	}

	bool Config::Set(const std::string_view a_key, const std::string_view a_value)
	{
		std::string value{ a_value };
		Trim(value);
		if (value.empty()) {
			return false;
		}
		try {
			if (a_key == "bShowOnStart") {
				showOnStart = ParseBool(value);
			} else if (a_key == "bRememberHologramState") {
				rememberHologramState = ParseBool(value);
			} else if (a_key == "bShowStatusHud") {
				showStatusHud = ParseBool(value);
			} else if (a_key == "fStatusHudX") {
				statusHudX = std::clamp(std::stof(value), 0.0F, 1.0F);
			} else if (a_key == "fStatusHudY") {
				statusHudY = std::clamp(std::stof(value), 0.0F, 0.95F);
			} else if (a_key == "bStatusHudRightAlign") {
				statusHudRightAlign = ParseBool(value);
			} else if (a_key == "ShowDisabled") {
				showDisabled = ParseBool(value);
			} else if (a_key == "FocusRadius") {
				focusRadius = std::clamp(std::stof(value), 32.0F, 2048.0F);
			} else if (a_key == "bSettingsAnywhere") {
				settingsAnywhere = ParseBool(value);
			} else if (a_key == "iToggleKey") {
				toggleKey = static_cast<std::uint32_t>(std::stoul(value, nullptr, 0));
			} else if (a_key == "fSettingsHoldSeconds") {
				settingsHoldSeconds = std::clamp(std::stof(value), 0.3F, 5.0F);
			} else if (a_key == "UiScalePercent") {
				uiScalePercent = NormalizeScalePercent(static_cast<std::uint32_t>(std::stoul(value)));
			} else if (a_key == "StatusHudScalePercent") {
				statusHudScalePercent = NormalizeScalePercent(static_cast<std::uint32_t>(std::stoul(value)));
			} else {
				return false;
			}
		} catch (...) {
			return false;
		}
		return true;
	}

	void Config::ResetStatusPosition()
	{
		const Config defaults{};
		statusHudX = defaults.statusHudX;
		statusHudY = defaults.statusHudY;
		statusHudRightAlign = defaults.statusHudRightAlign;
	}

	void Config::ResetUiDefaults()
	{
		const Config defaults{};
		toggleKey = defaults.toggleKey;
		settingsHoldSeconds = defaults.settingsHoldSeconds;
		uiScalePercent = defaults.uiScalePercent;
		statusHudScalePercent = defaults.statusHudScalePercent;
		settingsAnywhere = defaults.settingsAnywhere;
		showOnStart = defaults.showOnStart;
		rememberHologramState = defaults.rememberHologramState;
		showStatusHud = defaults.showStatusHud;
		ResetStatusPosition();
		showDisabled = defaults.showDisabled;
		focusRadius = defaults.focusRadius;
	}

	std::uint32_t Config::NormalizeScalePercent(const std::uint32_t a_value) noexcept
	{
		constexpr std::uint32_t kMin = 75;
		constexpr std::uint32_t kMax = 200;
		constexpr std::uint32_t kStep = 5;
		const auto snapped = ((a_value + (kStep / 2)) / kStep) * kStep;
		return std::clamp(snapped, kMin, kMax);
	}

	bool Config::Save() const
	{
		if (_configPath.empty()) {
			return false;
		}

		const auto b = [](const bool a_v) { return std::string{ a_v ? "1" : "0" }; };
		const auto tf = [](const bool a_v) { return std::string{ a_v ? "true" : "false" }; };
		const auto f3 = [](const float a_v) { return std::format("{:.3f}", a_v); };
		const auto hex = [](const std::uint32_t a_v) { return std::format("0x{:02X}", a_v); };

		std::vector<Entry> entries{
			{ "iToggleKey", hex(toggleKey) },
			{ "fSettingsHoldSeconds", std::format("{:.1f}", settingsHoldSeconds) },
			{ "bSettingsAnywhere", b(settingsAnywhere) },
			{ "bShowOnStart", b(showOnStart) },
			{ "bRememberHologramState", b(rememberHologramState) },
			{ "bShowStatusHud", b(showStatusHud) },
			{ "fStatusHudX", f3(statusHudX) },
			{ "fStatusHudY", f3(statusHudY) },
			{ "bStatusHudRightAlign", b(statusHudRightAlign) },
			{ "UiScalePercent", std::format("{}", uiScalePercent) },
			{ "StatusHudScalePercent", std::format("{}", statusHudScalePercent) },
			{ "ShowDisabled", tf(showDisabled) },
			{ "FocusRadius", std::format("{:g}", focusRadius) },
		};
		if (savedHologramsVisible) {
			entries.push_back({ "bHologramsVisible", b(*savedHologramsVisible) });
		}
		return WriteEntries(std::move(entries));
	}

	bool Config::InitialHologramsVisible() const noexcept
	{
		if (rememberHologramState && savedHologramsVisible) {
			return *savedHologramsVisible;
		}
		return showOnStart;
	}

	bool Config::SaveHologramState(const bool a_visible)
	{
		if (!rememberHologramState) {
			return true;
		}
		if (savedHologramsVisible == a_visible) {
			return true;
		}
		savedHologramsVisible = a_visible;
		std::vector<Entry> entries{ { "bHologramsVisible", std::string{ a_visible ? "1" : "0" } } };
		return WriteEntries(std::move(entries));
	}

	bool Config::WriteEntries(std::vector<Entry> entries) const
	{
		if (_configPath.empty()) {
			return false;
		}
		static std::mutex writeLock;
		std::scoped_lock lock{ writeLock };

		std::string content;
		{
			std::ifstream in{ _configPath, std::ios::binary };
			if (in.is_open()) {
				std::ostringstream ss;
				ss << in.rdbuf();
				content = ss.str();
			}
		}
		const bool crlf = content.empty() || content.find("\r\n") != std::string::npos;
		const std::string eol = crlf ? "\r\n" : "\n";

		std::string out;
		out.reserve(content.size() + 256);
		std::size_t pos{ 0 };
		while (pos < content.size()) {
			auto end = content.find('\n', pos);
			const bool hasNl = end != std::string::npos;
			if (!hasNl) {
				end = content.size();
			}
			std::string line = content.substr(pos, end - pos);
			pos = hasNl ? end + 1 : end;

			const bool cr = !line.empty() && line.back() == '\r';
			if (cr) {
				line.pop_back();
			}

			const auto first = line.find_first_not_of(" \t");
			const auto eq = line.find('=');
			if (first != std::string::npos && line[first] != ';' && line[first] != '#' && line[first] != '[' &&
				eq != std::string::npos) {
				std::string key = line.substr(0, eq);
				Trim(key);
				for (auto& entry : entries) {
					if (!entry.written && key == entry.key) {
						line = line.substr(0, eq + 1) + entry.value;
						entry.written = true;
						break;
					}
				}
			}

			out += line;
			if (cr) {
				out += '\r';
			}
			if (hasNl) {
				out += '\n';
			}
		}

		bool header{ false };
		for (const auto& entry : entries) {
			if (entry.written) {
				continue;
			}
			if (!header) {
				if (!out.empty() && out.back() != '\n') {
					out += eol;
				}
				if (content.empty()) {
					out += "[IdleMarkerControl]" + eol;
				}
				out += eol + "; Added by Idle Marker Control (settings panel / remembered hologram state)." + eol;
				header = true;
			}
			out += std::string{ entry.key } + "=" + entry.value + eol;
		}

		auto tmp = _configPath;
		tmp += ".tmp";
		{
			std::ofstream file{ tmp, std::ios::binary | std::ios::trunc };
			if (!file.is_open()) {
				return false;
			}
			file.write(out.data(), static_cast<std::streamsize>(out.size()));
			if (!file.good()) {
				return false;
			}
		}
		std::error_code ec;
		std::filesystem::rename(tmp, _configPath, ec);
		if (ec) {
			std::filesystem::remove(tmp, ec);
			return false;
		}
		return true;
	}
}
