#include "IdleScanner.hpp"

#include "Config.hpp"
#include "IdleCatalog.hpp"

#include "RE/B/BSContainer_ForEachResult.hpp"
#include "RE/F/FormType.hpp"
#include "RE/P/PlayerCharacter.hpp"
#include "RE/T/TES.hpp"
#include "RE/T/TESObjectCELL.hpp"
#include "RE/T/TESObjectREFR.hpp"
#include "RE/T/TESWorldSpace.hpp"
#include "RE/W/Workshop.hpp"

#include <unordered_set>

namespace IMC
{
	namespace
	{
		[[nodiscard]] RE::NiPoint3 AsPoint(const RE::NiPoint3A& a_pos)
		{
			return { a_pos.x, a_pos.y, a_pos.z };
		}

		class Area
		{
		public:
			explicit Area(RE::TESObjectREFR& a_workshop) :
				_workshop(a_workshop),
				_bench(AsPoint(a_workshop.GetPosition())),
				_known(RE::Workshop::IsLocationWithinBuildableArea(a_workshop, _bench))
			{}

			[[nodiscard]] bool Has(const RE::NiPoint3& a_pos) const
			{
				const auto distance = a_pos.Distance(_bench);
				if (!_known) {
					return distance <= kWithoutArea;
				}
				for (float step = 0.0F; step <= kMargin; step += kStep) {
					const auto part = distance > 0.0F ? std::min(step / distance, 1.0F) : 0.0F;
					const RE::NiPoint3 moved{
						a_pos.x + (_bench.x - a_pos.x) * part,
						a_pos.y + (_bench.y - a_pos.y) * part,
						a_pos.z + (_bench.z - a_pos.z) * part
					};
					if (RE::Workshop::IsLocationWithinBuildableArea(_workshop, moved)) {
						return true;
					}
				}
				return false;
			}

		private:
			static constexpr float kMargin{ 1024.0F };
			static constexpr float kStep{ 256.0F };
			static constexpr float kWithoutArea{ 4096.0F };

			RE::TESObjectREFR& _workshop;
			RE::NiPoint3 _bench;
			bool _known;
		};

		[[nodiscard]] bool OffByQuest(const RE::TESObjectREFR& a_ref)
		{
			constexpr std::uint32_t kMarker{ 0x000ED3C6u };
			constexpr std::uint32_t kSwitch{ 0x00118F33u };
			if (a_ref.GetFormID() != kMarker) {
				return false;
			}
			const auto* form = RE::TESForm::FindFormByID(kSwitch);
			const auto* parent = form ? form->As<RE::TESObjectREFR>() : nullptr;
			return parent && parent->IsDisabled();
		}
	}

	bool IsIdleEnabled(const RE::TESObjectREFR& a_ref)
	{
		return !a_ref.IsDisabled();
	}

	void SetIdleEnabled(RE::TESObjectREFR& a_ref, const bool a_enabled)
	{
		if (a_enabled) {
			if (a_ref.IsDisabled()) {
				a_ref.Enable(false);
			}
			return;
		}

		if (!a_ref.IsDisabled()) {
			a_ref.Disable();
		}
	}

	std::vector<TrackedIdle> ScanWorkshopIdles(RE::TESObjectREFR& a_workshop)
	{
		std::vector<TrackedIdle> found;
		auto* tes = RE::TES::GetSingleton();
		if (!tes) {
			REX::LogWarning("IMC: TES singleton missing; scan skipped.");
			return found;
		}

		const auto& config = Config::Get();
		const Area area{ a_workshop };
		const auto* player = RE::PlayerCharacter::GetSingleton();
		const auto playerPos = AsPoint(player ? player->GetPosition() : a_workshop.GetPosition());

		std::unordered_set<std::uint32_t> seen;
		std::uint32_t nearLogged{ 0 };
		std::uint32_t outside{ 0 };

		const auto consider = [&](const RE::NiPointer<RE::TESObjectREFR>& a_ptr) {
			constexpr auto kContinue = RE::BSContainer::ForEachResult::kContinue;
			auto* ref = a_ptr.get();
			auto* base = ref ? ref->GetBaseObject() : nullptr;
			if (!base) {
				return kContinue;
			}
			const auto type = base->GetFormType();
			if ((type != RE::FormType::kFurniture && type != RE::FormType::kIdleMarker) || !seen.insert(ref->GetFormID()).second) {
				return kContinue;
			}

			const auto pos = AsPoint(ref->GetPosition());
			const auto skip = SkipReason(*ref);
			if (config.verboseLogging && nearLogged < 12u && pos.Distance(playerPos) <= 512.0F) {
				++nearLogged;
				REX::LogDebug("IMC: near {:08X}, base {:08X}: {}.", ref->GetFormID(), base->GetFormID(), skip.empty() ? MarkerName(*base) : skip);
			}
			if (!skip.empty() || OffByQuest(*ref)) {
				return kContinue;
			}
			if (!area.Has(pos)) {
				++outside;
				return kContinue;
			}

			const bool enabled = IsIdleEnabled(*ref);
			if (enabled || config.showDisabled) {
				found.push_back(TrackedIdle{
					.idle = ref->GetHandle(),
					.idleFormId = ref->GetFormID(),
					.displayName = MarkerName(*base),
					.enabled = enabled,
				});
			}
			return kContinue;
		};

		tes->ForEachRef(consider);

		RE::TESWorldSpace* world = nullptr;
		if (auto* cell = a_workshop.GetParentCell()) {
			world = cell->GetWorldSpace();
		}
		if (!world) {
			world = tes->worldSpace;
		}
		if (world && world->persistentCell) {
			world->persistentCell->ForEachRef(consider);
		}

		REX::LogDebug(
			"IMC: scan of workshop {:08X}: {} markers, {} outside the settlement, {} furniture and idle markers looked at.",
			a_workshop.GetFormID(),
			found.size(),
			outside,
			seen.size());
		return found;
	}
}
