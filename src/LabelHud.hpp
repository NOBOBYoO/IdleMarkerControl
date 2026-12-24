#pragma once

#include "OverlayManager.hpp"

#include <string>

namespace IMC
{
	class LabelHud
	{
	public:
		[[nodiscard]] static LabelHud& Get();

		void SetVisible(bool a_visible);
		void Update(const TrackedIdle* a_focused);

		void SetStatus(bool a_show, bool a_enabled, const std::string& a_keyLabel);

	private:
		LabelHud() = default;

		bool _visible{ false };
	};
}
