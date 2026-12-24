#pragma once

#include "RE/B/BSInputEventUser.hpp"

namespace RE
{
	class ButtonEvent;
	class InputEvent;
}

namespace IMC
{
	class InputHandler
		: public RE::BSInputEventUser
	{
	public:
		[[nodiscard]] static InputHandler& Get();
		bool Register();
		[[nodiscard]] bool Registered() const noexcept { return _registered; }

		bool ShouldHandleEvent(const RE::InputEvent* a_event) override;
		void OnButtonEvent(const RE::ButtonEvent* a_event) override;

	private:
		InputHandler() = default;

		bool _registered{ false };
	};
}
