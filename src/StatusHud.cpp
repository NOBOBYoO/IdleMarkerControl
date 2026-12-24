#include "StatusHud.hpp"

#include "Config.hpp"
#include "IdleCatalog.hpp"
#include "LabelHud.hpp"

#include <utility>

namespace IMC
{
	StatusHud& StatusHud::Get()
	{
		static StatusHud instance;
		return instance;
	}

	void StatusHud::Update(const bool a_inWorkshop, const bool a_enabled)
	{
		const State state{
			.show = a_inWorkshop && Config::Get().showStatusHud,
			.enabled = a_enabled,
		};
		const bool force = std::exchange(_force, false);
		if (!force && _last && *_last == state) {
			return;
		}
		if (!_last && !state.show) {
			_last = state;
			return;
		}

		LabelHud::Get().SetStatus(state.show, state.enabled, HologramKeyLabel());
		_last = state;
	}
}
