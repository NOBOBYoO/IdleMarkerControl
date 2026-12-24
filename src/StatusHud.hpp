#pragma once

#include <optional>

namespace IMC
{
	class StatusHud
	{
	public:
		[[nodiscard]] static StatusHud& Get();

		void Update(bool a_inWorkshop, bool a_enabled);

		void Invalidate() noexcept { _force = true; }

	private:
		struct State
		{
			bool show{ false };
			bool enabled{ false };

			bool operator==(const State&) const = default;
		};

		StatusHud() = default;

		std::optional<State> _last;
		bool _force{ false };
	};
}
