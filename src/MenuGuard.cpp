#include "MenuGuard.hpp"

#include "Config.hpp"

#include "RE/B/BSFixedString.hpp"
#include "RE/I/IMenu.hpp"
#include "RE/U/UI.hpp"
#include "RE/U/UI_MENU_FLAGS.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <format>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace IMC::MenuGuard
{
	namespace
	{
		enum class Kind : std::uint8_t
		{
			kUnknown,
			kAllowed,
			kPassive,
			kBlocking,
		};

		constexpr auto kAllowedMenus = std::to_array<std::string_view>({
			"WorkshopMenu",
			"HUDMenu",
			"ButtonBarMenu",
			"CursorMenu",
			"DialogueMenu",
			"ActorWidgetsMenu",
		});

		constexpr auto kBlockingMenus = std::to_array<std::string_view>({
			"MessageBoxMenu",
			"ExamineConfirmMenu",
			"PauseMenu",
			"Console",
			"PipboyMenu",
			"ContainerMenu",
			"FavoritesMenu",
			"TerminalMenu",
			"BarterMenu",
			"LooksMenu",
			"ExamineMenu",
			"CookingMenu",
			"BookMenu",
			"SleepWaitMenu",
			"LevelUpMenu",
			"LockpickingMenu",
			"VATSMenu",
			"PowerArmorModMenu",
			"Workshop_CaravanMenu",
			"LoadingMenu",
		});

		struct OpenMenu
		{
			std::string name;
			int count{ 0 };
			Kind kind{ Kind::kUnknown };
		};

		std::mutex g_lock;
		std::vector<OpenMenu> g_open;
		std::unordered_map<std::string, Kind> g_kindCache;
		std::atomic_bool g_workshopMenuUi{ false };
		std::atomic<long long> g_lastBlockingCloseMs{ -1'000'000 };
		std::atomic<const char*> g_panel{ nullptr };
		std::atomic<int> g_logBudget{ 60 };
		std::chrono::steady_clock::time_point g_lastReconcile{};

		[[nodiscard]] long long NowMs() noexcept
		{
			return std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now().time_since_epoch())
			    .count();
		}

		[[nodiscard]] bool InList(const auto& a_list, const std::string_view a_name)
		{
			for (const auto name : a_list) {
				if (name == a_name) {
					return true;
				}
			}
			return false;
		}

		[[nodiscard]] Kind StaticKind(const std::string_view a_name)
		{
			if (InList(kAllowedMenus, a_name)) {
				return Kind::kAllowed;
			}
			for (const auto& extra : Config::Get().extraAllowedMenus) {
				if (extra == a_name) {
					return Kind::kAllowed;
				}
			}
			if (InList(kBlockingMenus, a_name)) {
				return Kind::kBlocking;
			}
			return Kind::kUnknown;
		}

		[[nodiscard]] Kind KindOf(const std::string& a_name)
		{
			if (const auto kind = StaticKind(a_name); kind != Kind::kUnknown) {
				return kind;
			}
			const auto it = g_kindCache.find(a_name);
			return it != g_kindCache.end() ? it->second : Kind::kUnknown;
		}

		[[nodiscard]] const char* KindName(const Kind a_kind) noexcept
		{
			switch (a_kind) {
			case Kind::kAllowed:
				return "workshop";
			case Kind::kPassive:
				return "overlay";
			case Kind::kBlocking:
				return "input";
			default:
				return "unclassified";
			}
		}

		void TrackOpen(const std::string_view a_name, const bool a_opening)
		{
			std::scoped_lock lock{ g_lock };
			auto it = std::ranges::find(g_open, a_name, &OpenMenu::name);
			if (a_opening) {
				if (it == g_open.end()) {
					std::string name{ a_name };
					const auto kind = KindOf(name);
					g_open.push_back({ std::move(name), 1, kind });
				} else {
					++it->count;
				}
			} else if (it != g_open.end() && --it->count <= 0) {
				g_open.erase(it);
			}
		}

		[[nodiscard]] Kind ClassifyFromFlags(RE::UI& a_ui, const std::string& a_name, std::uint32_t& a_flags)
		{
			a_flags = 0;
			const auto menu = a_ui.GetMenu(RE::BSFixedString(a_name.c_str()));
			if (!menu) {
				return Kind::kPassive;
			}
			a_flags = menu->menuFlags.underlying_atomic();
			constexpr std::uint32_t kInputFlags =
				static_cast<std::uint32_t>(RE::UI_MENU_FLAGS::kPausesGame) |
				static_cast<std::uint32_t>(RE::UI_MENU_FLAGS::kUsesCursor) |
				static_cast<std::uint32_t>(RE::UI_MENU_FLAGS::kUsesMenuContext) |
				static_cast<std::uint32_t>(RE::UI_MENU_FLAGS::kModal);
			return (a_flags & kInputFlags) != 0 ? Kind::kBlocking : Kind::kPassive;
		}
	}

	void OnMenuOpenClose(const std::string_view a_menuName, const bool a_opening)
	{
		if (a_menuName.empty()) {
			return;
		}
		TrackOpen(a_menuName, a_opening);

		Kind kind;
		{
			std::scoped_lock lock{ g_lock };
			kind = KindOf(std::string{ a_menuName });
		}
		if (a_menuName == "WorkshopMenu") {
			g_workshopMenuUi = a_opening;
		}
		if (!a_opening && kind == Kind::kBlocking) {
			g_lastBlockingCloseMs.store(NowMs(), std::memory_order_relaxed);
		}
		if (kind != Kind::kAllowed && Config::Get().verboseLogging &&
			g_logBudget.fetch_sub(1, std::memory_order_relaxed) > 0) {
			REX::LogDebug("IMC: menu {} {} ({}).", a_menuName, a_opening ? "opened" : "closed", KindName(kind));
		}
	}

	void SetPanel(const char* a_name)
	{
		const char* last = g_panel.exchange(a_name, std::memory_order_acq_rel);
		if (last && !a_name) {
			g_lastBlockingCloseMs.store(NowMs(), std::memory_order_relaxed);
		}
	}

	bool OnlyAllowedMenusOpen(std::string* a_blocking)
	{
		if (const char* panel = g_panel.load(std::memory_order_acquire)) {
			if (a_blocking) {
				*a_blocking = panel;
			}
			return false;
		}
		std::scoped_lock lock{ g_lock };
		for (const auto& menu : g_open) {
			if (menu.kind == Kind::kBlocking) {
				if (a_blocking) {
					*a_blocking = menu.name;
				}
				return false;
			}
		}
		return true;
	}

	bool Blocked(std::string* a_reason)
	{
		std::string which;
		if (!OnlyAllowedMenusOpen(&which)) {
			if (a_reason) {
				*a_reason = which + " open";
			}
			return true;
		}
		const auto since = NowMs() - g_lastBlockingCloseMs.load(std::memory_order_relaxed);
		if (since < 250) {
			if (a_reason) {
				*a_reason = std::format("a menu closed {} ms ago", since);
			}
			return true;
		}
		return false;
	}

	namespace
	{
		bool IsOpen(const std::string_view a_menuName)
		{
			std::scoped_lock lock{ g_lock };
			return std::ranges::find(g_open, a_menuName, &OpenMenu::name) != g_open.end();
		}
	}

	bool WorkshopMenuOpen()
	{
		return g_workshopMenuUi.load(std::memory_order_relaxed) || IsOpen("WorkshopMenu");
	}

	bool WorkshopInputAllowed(std::string* a_reason)
	{
		if (!WorkshopMenuOpen()) {
			if (a_reason) {
				*a_reason = "WorkshopMenu not open";
			}
			return false;
		}
		return !Blocked(a_reason);
	}

	std::string DescribeOpen()
	{
		std::scoped_lock lock{ g_lock };
		std::string out;
		for (const auto& menu : g_open) {
			if (!out.empty()) {
				out += ", ";
			}
			out += std::format("{} ({})", menu.name, KindName(menu.kind));
		}
		if (const char* panel = g_panel.load(std::memory_order_acquire)) {
			out += std::format("{}{} (input)", out.empty() ? "" : ", ", panel);
		}
		return out.empty() ? std::string{ "(none)" } : out;
	}

	void Tick()
	{
		auto* ui = RE::UI::GetSingleton();
		if (!ui) {
			return;
		}

		const bool workshopOpen = ui->IsMenuOpen(RE::BSFixedString("WorkshopMenu")).value_or(false);
		g_workshopMenuUi = workshopOpen;
		{
			std::scoped_lock lock{ g_lock };
			auto it = std::ranges::find(g_open, std::string_view{ "WorkshopMenu" }, &OpenMenu::name);
			if (workshopOpen && it == g_open.end()) {
				g_open.push_back({ "WorkshopMenu", 1, Kind::kAllowed });
			} else if (!workshopOpen && it != g_open.end()) {
				g_open.erase(it);
			}
		}

		std::vector<std::string> unknown;
		{
			std::scoped_lock lock{ g_lock };
			for (const auto& menu : g_open) {
				if (menu.kind == Kind::kUnknown) {
					unknown.push_back(menu.name);
				}
			}
		}
		for (const auto& name : unknown) {
			std::uint32_t flags{ 0 };
			const auto kind = ClassifyFromFlags(*ui, name, flags);
			{
				std::scoped_lock lock{ g_lock };
				g_kindCache[name] = kind;
				for (auto& menu : g_open) {
					if (menu.name == name) {
						menu.kind = kind;
					}
				}
			}
			REX::LogDebug(
				"IMC: menu {} (flags 0x{:08X}) {}.",
				name,
				flags,
				kind == Kind::kBlocking ? "takes input: blocks E / hotkey while open" : "is an overlay: ignored");
		}

		const auto now = std::chrono::steady_clock::now();
		if (now - g_lastReconcile < std::chrono::seconds(1)) {
			return;
		}
		g_lastReconcile = now;
		std::vector<std::string> blocking;
		{
			std::scoped_lock lock{ g_lock };
			for (const auto& menu : g_open) {
				if (menu.kind == Kind::kBlocking) {
					blocking.push_back(menu.name);
				}
			}
		}
		for (const auto& name : blocking) {
			if (ui->IsMenuOpen(RE::BSFixedString(name.c_str())).value_or(false)) {
				continue;
			}
			{
				std::scoped_lock lock{ g_lock };
				std::erase_if(g_open, [&](const OpenMenu& a_menu) { return a_menu.name == name; });
			}
			REX::LogDebug("IMC: {} no longer open (missed close event); unblocking input.", name);
		}
	}
}
