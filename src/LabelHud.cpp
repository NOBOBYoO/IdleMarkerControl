#include "LabelHud.hpp"

#include "Config.hpp"
#include "IdleCatalog.hpp"
#include "Interface.hpp"

#include "RE/H/HUDMenuUtils.hpp"
#include "RE/T/TESObjectREFR.hpp"

namespace IMC
{
	LabelHud& LabelHud::Get()
	{
		static LabelHud instance;
		return instance;
	}

	void LabelHud::SetVisible(const bool a_visible)
	{
		_visible = a_visible;
		if (!a_visible) {
			Update(nullptr);
		}
	}

	void LabelHud::Update(const TrackedIdle* a_focused)
	{
		auto* host = Interface::Get();
		if (!host) {
			return;
		}
		imc_ui::Tag tag;
		if (_visible && a_focused) {
			if (auto* idle = a_focused->idle.get().get()) {
				const auto pos = idle->GetPosition();
				const auto screen = RE::HUDMenuUtils::WorldPtToScreenPt3({ pos.x, pos.y, pos.z + 90.0F });
				tag.x = screen.x;
				tag.y = screen.y;
				tag.visible = screen.z >= 0.0F;
				tag.title = a_focused->displayName.empty() ? std::string{ "Idle" } : a_focused->displayName;
				tag.enabled = a_focused->enabled;
				tag.key = ToggleKeyLabel();
			}
		}
		host->Set(tag);
	}

	void LabelHud::SetStatus(const bool a_show, const bool a_enabled, const std::string& a_keyLabel)
	{
		auto* host = Interface::Get();
		if (!host) {
			return;
		}
		const auto& config = Config::Get();
		imc_ui::Status status;
		status.visible = a_show;
		status.enabled = a_enabled;
		status.right = config.statusHudRightAlign;
		status.hold = !a_keyLabel.empty();
		status.x = std::clamp(config.statusHudX, 0.0F, 1.0F);
		status.y = std::clamp(config.statusHudY, 0.0F, 0.95F);
		status.scale = static_cast<float>(config.statusHudScalePercent) / 100.0F;
		status.key = a_keyLabel;
		host->Set(status);
	}
}
