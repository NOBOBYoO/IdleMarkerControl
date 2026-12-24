#pragma once

#include <string>
#include <string_view>

namespace IMC::MenuGuard
{
	[[nodiscard]] bool OnlyAllowedMenusOpen(std::string* a_blocking = nullptr);

	[[nodiscard]] bool Blocked(std::string* a_reason = nullptr);

	[[nodiscard]] bool WorkshopMenuOpen();

	[[nodiscard]] bool WorkshopInputAllowed(std::string* a_reason = nullptr);

	void SetPanel(const char* a_name);

	[[nodiscard]] std::string DescribeOpen();

	void OnMenuOpenClose(std::string_view a_menuName, bool a_opening);

	void Tick();
}
