#pragma once

#include "../rml/Host.h"

namespace IMC::Interface
{
	void Start();

	[[nodiscard]] imc_ui::Health State() noexcept;
	[[nodiscard]] imc_ui::Host* Get() noexcept;

	void OpenPanel(const imc_ui::Settings& a_settings);
	void ClosePanel();

	[[nodiscard]] bool DashboardOpen();

	void Tick();
}
