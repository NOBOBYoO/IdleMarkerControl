#include "OverlayManager.hpp"

#include "Config.hpp"
#include "IdleCatalog.hpp"

#include "F4SE/TaskInterface.hpp"

#include "RE/B/BGSModelMaterialSwap.hpp"
#include "RE/B/BSGeometry.hpp"
#include "RE/B/BSShaderMaterial.hpp"
#include "RE/B/BSShaderProperty.hpp"
#include "RE/N/NiNode.hpp"
#include "RE/N/NiProperty.hpp"
#include "RE/NiRTTI.hpp"
#include "RE/B/bhkWorld.hpp"
#include "RE/C/ConcreteFormFactory.hpp"
#include "RE/N/NEW_REFR_DATA.hpp"
#include "RE/N/NiAVObject.hpp"
#include "RE/N/NiPoint.hpp"
#include "RE/P/PlayerCharacter.hpp"
#include "RE/T/TES.hpp"
#include "RE/T/TESDataHandler.hpp"
#include "RE/T/TESModel.hpp"
#include "RE/T/TESObjectCELL.hpp"
#include "RE/T/TESObjectREFR.hpp"
#include "RE/T/TESObjectSTAT.hpp"
#include "RE/T/TESWorldSpace.hpp"
#include "RE/T/TaskQueueInterface.hpp"

#include <array>
#include <cstring>

namespace IMC
{
	namespace
	{
		std::unordered_map<std::string, RE::TESObjectSTAT*> g_poseStats;
		std::unordered_set<std::string> g_missingNifs;

		void BindNewRefrVtable(RE::NEW_REFR_DATA& a_data)
		{
			const REL::Relocation<std::uintptr_t> vtable{ RE::NEW_REFR_DATA::VTABLE[0] };
			*reinterpret_cast<std::uintptr_t*>(std::addressof(a_data)) = vtable.GetAddress();
		}

		[[nodiscard]] RE::TESModel* StatModel(RE::TESObjectSTAT& a_stat)
		{
			return static_cast<RE::TESModel*>(static_cast<RE::BGSModelMaterialSwap*>(std::addressof(a_stat)));
		}

		[[nodiscard]] RE::TESObjectSTAT* GetOrCreatePoseStat(std::string_view a_nif)
		{
			if (a_nif.empty()) {
				return nullptr;
			}

			std::string key{ a_nif };
			if (g_missingNifs.contains(key)) {
				return nullptr;
			}
			if (const auto it = g_poseStats.find(key); it != g_poseStats.end()) {
				return it->second;
			}

			auto* factory = RE::ConcreteFormFactory<RE::TESObjectSTAT>::GetFormFactory();
			auto* data = RE::TESDataHandler::GetSingleton();
			if (!factory || !data) {
				return nullptr;
			}

			auto* stat = factory->Create();
			if (!stat) {
				REX::LogWarning("IMC: pose STAT factory failed for {}.", key);
				return nullptr;
			}

			stat->InitializeData();
			StatModel(*stat)->SetModel(key.c_str());
			if (!data->AddFormToDataHandler(stat)) {
				REX::LogWarning("IMC: could not register pose STAT for {}.", key);
				g_missingNifs.insert(std::move(key));
				return nullptr;
			}

			stat->SetTemporary();
			if (!stat->ReplaceModel(key.c_str())) {
				REX::LogWarning("IMC: pose mesh '{}' failed to load; skipping overlay.", key);
				g_missingNifs.insert(std::move(key));
				return nullptr;
			}

			auto* stored = stat;
			g_poseStats.emplace(std::move(key), stored);
			return stored;
		}

		void PrepareOverlay3D(RE::TESObjectREFR& a_overlay)
		{
			if (auto* ni = a_overlay.Get3D()) {
				RE::bhkWorld::EnableCollision(ni, false, true, true);
			}
		}

		void QueueOverlayVisual(RE::TESObjectREFR& a_overlay)
		{
			const auto overlayHandle = a_overlay.GetHandle();
			F4SE::GetTaskInterface()->AddTask([overlayHandle]() {
				auto* placed = overlayHandle.get().get();
				if (!placed) {
					return;
				}
				if (!placed->Is3DLoaded()) {
					if (auto* queue = RE::TaskQueueInterface::GetSingleton()) {
						queue->QueueUpdate3D(placed, 0);
					}
					F4SE::GetTaskInterface()->AddTask([overlayHandle]() {
						if (auto* ready = overlayHandle.get().get()) {
							PrepareOverlay3D(*ready);
						}
					});
					return;
				}
				PrepareOverlay3D(*placed);
			});
		}

		[[nodiscard]] RE::NiPoint3 AsPoint3(const RE::NiPoint3A& a_point)
		{
			return { a_point.x, a_point.y, a_point.z };
		}

		constexpr std::array<float, 4> kOnColor{ 0.18F, 1.0F, 0.28F, 0.5F };
		constexpr std::array<float, 4> kOffColor{ 1.0F, 0.16F, 0.10F, 0.5F };
		constexpr std::size_t kColorScanBegin{ sizeof(RE::BSShaderMaterial) };
		constexpr std::size_t kColorScanEnd{ 0x90 };
		constexpr std::uint32_t kMaxTintWaitTicks{ 600 };

		enum class TintResult
		{
			kApplied,
			kNo3D,
			kFailed
		};

		struct PendingTint
		{
			std::uint32_t idleFormId{ 0 };
			RE::TESObjectREFR* overlay{ nullptr };
			std::uint32_t ticks{ 0 };
		};

		std::vector<PendingTint> g_pendingTints;
		std::unordered_map<const RE::BSShaderMaterial*, std::uint32_t> g_materialOwner;
		std::optional<std::size_t> g_colorOffset;
		bool g_hidden{ false };

		void ApplyHidden(RE::TESObjectREFR& a_overlay)
		{
			if (auto* root = a_overlay.Get3D()) {
				if (g_hidden) {
					root->flags.set(RE::NiAVObject::Flags::kAppCulled);
				} else {
					root->flags.reset(RE::NiAVObject::Flags::kAppCulled);
				}
			}
		}

		void LogTintFailure(const RE::TESObjectREFR& a_overlay, std::string_view a_reason)
		{
			REX::LogError("IMC: hologram tint failed for overlay {:08X} ({}); its colour may not match the marker state.", a_overlay.GetFormID(), a_reason);
		}

		[[nodiscard]] bool IsEffectShaderProperty(const RE::NiProperty* a_property)
		{
			if (!a_property) {
				return false;
			}
			static const REL::Relocation<const RE::NiRTTI*> effectRtti{ RE::Ni_RTTI::BSEffectShaderProperty };
			const auto* target = effectRtti.get();
			for (const auto* rtti = a_property->GetRTTI(); rtti; rtti = rtti->GetBaseRTTI()) {
				if (rtti == target) {
					return true;
				}
			}
			return false;
		}

		void CollectEffectProperties(RE::NiAVObject* a_object, std::vector<RE::BSShaderProperty*>& a_out, std::uint32_t a_depth = 0)
		{
			if (!a_object || a_depth > 32) {
				return;
			}
			if (auto* geometry = a_object->AsGeometry()) {
				for (auto& property : geometry->properties) {
					if (IsEffectShaderProperty(property.get())) {
						a_out.push_back(static_cast<RE::BSShaderProperty*>(property.get()));
					}
				}
				return;
			}
			if (auto* node = a_object->AsNode()) {
				for (auto& child : node->children) {
					CollectEffectProperties(child.get(), a_out, a_depth + 1);
				}
			}
		}

		[[nodiscard]] bool NearColor(const float* a_values, const std::array<float, 4>& a_color)
		{
			for (std::size_t i = 0; i < 4; ++i) {
				if (std::fabs(a_values[i] - a_color[i]) > 0.002F) {
					return false;
				}
			}
			return true;
		}

		[[nodiscard]] std::optional<std::size_t> FindColorOffset(const RE::BSShaderMaterial& a_material)
		{
			const auto* bytes = reinterpret_cast<const std::byte*>(std::addressof(a_material));
			for (auto offset = kColorScanBegin; offset + sizeof(float) * 4 <= kColorScanEnd; offset += sizeof(float)) {
				float values[4];
				std::memcpy(values, bytes + offset, sizeof(values));
				if (NearColor(values, kOnColor) || NearColor(values, kOffColor)) {
					return offset;
				}
			}
			return std::nullopt;
		}

		[[nodiscard]] bool EnsurePrivateMaterial(RE::BSShaderProperty& a_property, const std::uint32_t a_overlayId)
		{
			auto* current = a_property.material;
			if (!current) {
				return false;
			}
			if (const auto it = g_materialOwner.find(current); it != g_materialOwner.end() && it->second == a_overlayId) {
				return true;
			}
			if (current->GetType() != RE::BSShaderMaterial::Type::kEffect) {
				return false;
			}

			auto* copy = current->Create();
			if (!copy) {
				return false;
			}
			copy->CopyMembers(current);
			a_property.SetMaterial(copy, true);

			auto* now = a_property.material;
			if (!now || now == current) {
				return false;
			}
			if (now != copy && copy->QRefCount() == 0) {
				delete copy;
			}
			if (const auto it = g_materialOwner.find(now); it != g_materialOwner.end() && it->second != a_overlayId) {
				return false;
			}
			g_materialOwner[now] = a_overlayId;
			return true;
		}

		[[nodiscard]] TintResult ApplyTint(RE::TESObjectREFR& a_overlay, const bool a_enabled)
		{
			auto* root = a_overlay.Get3D();
			if (!root) {
				return TintResult::kNo3D;
			}

			std::vector<RE::BSShaderProperty*> properties;
			CollectEffectProperties(root, properties);
			if (properties.empty()) {
				LogTintFailure(a_overlay, "no effect shader on the hologram");
				return TintResult::kFailed;
			}

			const auto overlayId = a_overlay.GetFormID();
			const auto& color = a_enabled ? kOnColor : kOffColor;
			for (auto* property : properties) {
				if (!EnsurePrivateMaterial(*property, overlayId)) {
					LogTintFailure(a_overlay, "could not give the hologram its own material");
					return TintResult::kFailed;
				}
				auto* material = property->material;
				const auto offset = FindColorOffset(*material);
				if (!offset || (g_colorOffset && *g_colorOffset != *offset)) {
					LogTintFailure(a_overlay, "material colour not found");
					return TintResult::kFailed;
				}
				if (!g_colorOffset) {
					g_colorOffset = offset;
					REX::LogDebug("IMC: runtime tint active (material colour at +0x{:X}).", *offset);
				}
				std::memcpy(reinterpret_cast<std::byte*>(material) + *offset, color.data(), sizeof(float) * 4);
			}
			return TintResult::kApplied;
		}

		void ForgetTint(const RE::TESObjectREFR* a_overlay)
		{
			if (!a_overlay) {
				return;
			}
			const auto overlayId = a_overlay->GetFormID();
			std::erase_if(g_materialOwner, [overlayId](const auto& a_entry) { return a_entry.second == overlayId; });
			std::erase_if(g_pendingTints, [a_overlay](const PendingTint& a_entry) { return a_entry.overlay == a_overlay; });
		}

		void QueueTint(const TrackedIdle& a_idle)
		{
			auto* overlay = a_idle.overlay.get().get();
			if (!overlay) {
				return;
			}
			for (auto& pending : g_pendingTints) {
				if (pending.overlay == overlay) {
					return;
				}
			}
			g_pendingTints.push_back({ a_idle.idleFormId, overlay, 0 });
		}
	}

	OverlayManager& OverlayManager::Get()
	{
		static OverlayManager instance;
		return instance;
	}

	void OverlayManager::SetHidden(std::vector<TrackedIdle>& a_idles, const bool a_hidden)
	{
		g_hidden = a_hidden;
		for (auto& idle : a_idles) {
			if (auto* overlay = idle.overlay.get().get()) {
				ApplyHidden(*overlay);
			}
		}
	}

	void OverlayManager::DestroyOverlay(TrackedIdle& a_idle)
	{
		if (auto* overlay = a_idle.overlay.get().get()) {
			ForgetTint(overlay);
			overlay->Disable();
			overlay->SetWantsDelete(true);
		}
		a_idle.overlay.reset();
	}

	void OverlayManager::Replace(TrackedIdle& a_idle)
	{
		DestroyOverlay(a_idle);
		auto* idleRef = a_idle.idle.get().get();
		if (!idleRef) {
			return;
		}
		if (auto* overlay = PlaceOverlay(*idleRef)) {
			a_idle.overlay = overlay->GetHandle();
			QueueTint(a_idle);
		} else {
			REX::LogWarning("IMC overlay replace failed for {:08X}.", a_idle.idleFormId);
		}
	}

	void OverlayManager::ProcessPendingTints(std::vector<TrackedIdle>& a_idles)
	{
		if (g_pendingTints.empty()) {
			return;
		}

		auto pending = std::move(g_pendingTints);
		g_pendingTints.clear();
		for (auto& entry : pending) {
			TrackedIdle* idle = nullptr;
			for (auto& candidate : a_idles) {
				if (candidate.idleFormId == entry.idleFormId && candidate.overlay.get().get() == entry.overlay) {
					idle = &candidate;
					break;
				}
			}
			auto* overlay = idle ? idle->overlay.get().get() : nullptr;
			if (!overlay) {
				continue;
			}

			if (ApplyTint(*overlay, idle->enabled) != TintResult::kNo3D) {
				ApplyHidden(*overlay);
			} else {
				const auto* cell = overlay->GetParentCell();
				if (!cell || !cell->IsAttached() || ++entry.ticks < kMaxTintWaitTicks) {
					g_pendingTints.push_back(entry);
				} else {
					REX::LogError("IMC: hologram 3D for {:08X} never loaded; tint not applied.", idle->idleFormId);
				}
			}
		}
	}

	RE::TESObjectREFR* OverlayManager::PlaceOverlay(RE::TESObjectREFR& a_idle)
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			return nullptr;
		}

		auto* idleBase = a_idle.GetBaseObject();
		const auto nif = idleBase ? OverlayMeshPath(*idleBase) : std::string{};
		if (nif.empty()) {
			return nullptr;
		}

		auto* pose = GetOrCreatePoseStat(nif);
		if (!pose) {
			REX::LogWarning("IMC: overlay skipped for {:08X}; pose mesh missing.", a_idle.GetFormID());
			return nullptr;
		}

		auto* idleCell = a_idle.GetParentCell();
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* playerCell = player ? player->GetParentCell() : nullptr;
		auto* tes = RE::TES::GetSingleton();

		const auto& config = Config::Get();
		auto location = AsPoint3(a_idle.data.location);
		location.z += config.overlayPoseHeight;

		RE::NEW_REFR_DATA place{};
		BindNewRefrVtable(place);
		place.location = location;
		place.direction = AsPoint3(a_idle.data.angle);
		place.object = pose;
		place.forcePersist = false;
		place.initializeScripts = false;
		place.initiallyDisabled = false;

		const auto interiorCell = (idleCell && idleCell->IsInterior()) ? idleCell : ((playerCell && playerCell->IsInterior()) ? playerCell : nullptr);
		if (interiorCell) {
			place.interior = interiorCell;
			place.world = nullptr;
		} else {
			place.interior = nullptr;
			place.world = idleCell ? idleCell->GetWorldSpace() : nullptr;
			if (!place.world && playerCell) {
				place.world = playerCell->GetWorldSpace();
			}
			if (!place.world && tes) {
				place.world = tes->worldSpace;
			}
		}

		if (!place.interior && !place.world) {
			REX::LogWarning("IMC: overlay place failed; no cell/world for {:08X}.", a_idle.GetFormID());
			return nullptr;
		}

		auto handle = dataHandler->CreateReferenceAtLocation(place);
		auto* overlay = handle.get().get();
		if (!overlay) {
			REX::LogWarning("IMC: CreateReferenceAtLocation failed for idle {:08X}.", a_idle.GetFormID());
			return nullptr;
		}

		overlay->SetTemporary();
		overlay->SetScale(config.overlayPoseScale);
		overlay->SetLocationOnReference(location);
		overlay->SetAngle(a_idle.GetAngle());

		if (auto* queue = RE::TaskQueueInterface::GetSingleton()) {
			queue->QueueUpdate3D(overlay, 0);
		}

		QueueOverlayVisual(*overlay);

		return overlay;
	}

	void OverlayManager::RefreshVisual(TrackedIdle& a_idle)
	{
		auto* idleRef = a_idle.idle.get().get();
		if (!idleRef) {
			DestroyOverlay(a_idle);
			return;
		}

		if (!a_idle.enabled && !Config::Get().showDisabled) {
			DestroyOverlay(a_idle);
			return;
		}

		auto* overlay = a_idle.overlay.get().get();
		if (!overlay) {
			Replace(a_idle);
			return;
		}
		if (ApplyTint(*overlay, a_idle.enabled) == TintResult::kNo3D) {
			QueueTint(a_idle);
		}
	}

	void OverlayManager::Sync(std::vector<TrackedIdle>& a_idles)
	{
		std::uint32_t placed{ 0 };
		std::uint32_t failed{ 0 };
		for (auto& idle : a_idles) {
			auto* idleRef = idle.idle.get().get();
			if (!idleRef) {
				DestroyOverlay(idle);
				continue;
			}

			if (!idle.enabled && !Config::Get().showDisabled) {
				DestroyOverlay(idle);
				continue;
			}

			if (!idle.overlay.get()) {
				if (auto* overlay = PlaceOverlay(*idleRef)) {
					idle.overlay = overlay->GetHandle();
					QueueTint(idle);
					++placed;
				} else {
					++failed;
				}
			}
		}

		std::erase_if(a_idles, [](const TrackedIdle& a_idle) {
			return !a_idle.overlay.get();
		});

		if (failed > 0) {
			REX::LogWarning("IMC: {} holograms placed, {} failed.", placed, failed);
		} else {
			REX::LogDebug("IMC: {} holograms placed.", placed);
		}
	}
}
