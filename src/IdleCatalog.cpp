#include "IdleCatalog.hpp"

#include "Config.hpp"
#include "KeyCodes.hpp"

#include "F4SE/Inputs.hpp"

#include "RE/B/BGSIdleMarker.hpp"
#include "RE/B/BGSKeyword.hpp"
#include "RE/C/ControlMap.hpp"
#include "RE/F/FormType.hpp"
#include "RE/I/INPUT_DEVICE.hpp"
#include "RE/T/TESDataHandler.hpp"
#include "RE/T/TESFile.hpp"
#include "RE/T/TESForm.hpp"
#include "RE/T/TESFurniture.hpp"
#include "RE/T/TESObjectREFR.hpp"

#include <array>
#include <format>

namespace IMC
{
	namespace
	{
		struct Marker
		{
			std::uint32_t formId;
			const char* model;
			const char* name;
			const char* file{ nullptr };
		};

		constexpr std::array kMarkers{
			Marker{ 0x000FCDCBu, "CatDrinking", "Cat drinking" },
			Marker{ 0x000FFC0Du, "CatSunning", "Cat sunning" },
			Marker{ 0x0014E682u, "CatTableSitting", "Cat sitting" },
			Marker{ 0x00190CAEu, "DogmeatBarJump", "Dogmeat jumping" },
			Marker{ 0x0005E9C6u, "DogmeatLay01", "Dogmeat resting" },
			Marker{ 0x0005BC4Fu, "NPCBarInvShopKeep", "Tending the bar" },
			Marker{ 0x00144A63u, "NPCBartender", "Bartender" },
			Marker{ 0x00130BBCu, "NPCBerryGathering", "Gathering berries" },
			Marker{ 0x00144AAFu, "NPCBoxSearch", "Searching a box" },
			Marker{ 0x0015146Bu, "NPCButcher", "Butchering" },
			Marker{ 0x00183AD4u, "NPCClipboardWithPen", "Clipboard" },
			Marker{ 0x001F056Fu, "NPCClipboardWithPenVaultTec", "Clipboard" },
			Marker{ 0x00122F9Eu, "NPCHoldingClipboardIdleMarker", "Clipboard" },
			Marker{ 0x001411CBu, "NPCEatingNoodlesStanding", "Eating noodles" },
			Marker{ 0x000C189Cu, "NPCHandRailA", "Leaning" },
			Marker{ 0x000C189Du, "NPCHandRailB", "Leaning" },
			Marker{ 0x000C189Eu, "NPCHandRailC", "Leaning" },
			Marker{ 0x000C189Fu, "NPCHandRailD", "Leaning" },
			Marker{ 0x001B40BEu, "NPCHandWarmingKneeling", "Warming hands" },
			Marker{ 0x001B40BDu, "NPCHandWarmingStanding", "Warming hands" },
			Marker{ 0x000DEDD6u, "NPCInspectWounded", "Tending to the wounded" },
			Marker{ 0x0005A47Au, "NpcInvGroundSadSit", "Sitting on ground" },
			Marker{ 0x000299C2u, "NPCInvGroundSit", "Sitting on ground" },
			Marker{ 0x001ED773u, "NPCInvGroundSitNoWait", "Sitting on ground" },
			Marker{ 0x000D9C37u, "NPCPrisonerFloorSit", "Sitting on ground" },
			Marker{ 0x00024572u, "NPCInvWallLean01", "Leaning" },
			Marker{ 0x0007C610u, "NPCInvWallLean01Spouse", "Leaning" },
			Marker{ 0x000E1D01u, "NPCKickSafe", "Kicking a safe" },
			Marker{ 0x00146E92u, "NPCKidSittingOnGround", "Sitting on ground" },
			Marker{ 0x000D96BFu, "NPCKneelHammerHorizontal", "Hammering" },
			Marker{ 0x000D96C1u, "NPCKneelHammerVertical", "Hammering" },
			Marker{ 0x002469C6u, "NPCKneelPrayingSit", "Praying" },
			Marker{ 0x001CC203u, "NPCKneelSit", "Kneeling" },
			Marker{ 0x000D96C5u, "NPCKneelWrenchHorizontal", "Wrench work" },
			Marker{ 0x000D96C3u, "NPCKneelWrenchVertical", "Wrench work" },
			Marker{ 0x001B1F5Bu, "NPCMutantBodyExamine", "Examining" },
			Marker{ 0x001338F9u, "NPCNewspaperLeanLeft", "Leaning" },
			Marker{ 0x001338FAu, "NPCNewspaperLeanRight", "Leaning" },
			Marker{ 0x001338FBu, "NPCNewspaperSitting", "Reading paper" },
			Marker{ 0x001338FCu, "NPCNewspaperStanding", "Reading paper" },
			Marker{ 0x001A7B87u, "NPCPrewarNewspaperStanding", "Reading paper" },
			Marker{ 0x000366B6u, "NPCPushBroomSweep", "Sweeping" },
			Marker{ 0x001B46B8u, "NPCPushBroomSweepConstant", "Sweeping" },
			Marker{ 0x001AC040u, "NPCPushUps", "Push-ups" },
			Marker{ 0x001A8B90u, "NPCSearchCarTrunk", "Searching a car" },
			Marker{ 0x001A03E4u, "NPCSearchStanding", "Searching" },
			Marker{ 0x0014B737u, "NPCStandingExamineIdleMarker", "Examining" },
			Marker{ 0x001A6AFCu, "NPCStandDrinkCoffee", "Drinking coffee" },
			Marker{ 0x000D96C7u, "NPCStandHammerHorizontal", "Hammering" },
			Marker{ 0x000D96C9u, "NPCStandHammerVertical", "Hammering" },
			Marker{ 0x00049912u, "DN036_NPCStandHammerHorizontal", "Hammering" },
			Marker{ 0x00057A7Eu, "NPCStandingInvDoorkick01", "Kicking a door" },
			Marker{ 0x000D96CBu, "NPCStandWrenchHorizontal", "Wrench work" },
			Marker{ 0x000D96CDu, "NPCStandWrenchVertical", "Wrench work" },
			Marker{ 0x000FFC1Du, "NPCWallDigging", "Digging" },
			Marker{ 0x00130535u, "NPCWeldingHigh", "Welding" },
			Marker{ 0x0013052Fu, "NPCWeldingLow", "Welding" },
			Marker{ 0x00130534u, "NPCWeldingMedium", "Welding" },
			Marker{ 0x000DEDD4u, "NPCWoundedSit", "Wounded" },
			Marker{ 0x000E210Eu, "NPCSmokeIdleMarker", "Smoking" },
			Marker{ 0x001CB006u, "NPCUsePipBoy", "Using Pip-Boy" },
			Marker{ 0x00161F26u, "NPCMilitaryPoseIdleMarker", "Military pose" },
			Marker{ 0x00238F0Au, "StandingLoopIdleMarker", "Standing idle" },
			Marker{ 0x000EB2B4u, "NPCHoe", "Hoeing" },
			Marker{ 0x000CA064u, "NPCWeedInvA", "Weeding" },
			Marker{ 0x000CA066u, "NPCWeedInvB", "Weeding" },
			Marker{ 0x0005DD9Bu, "NPCStandingInvGuardPost", "Guard post" },
			Marker{ 0x001254E2u, "WorkshopGuardMarker", "Guard post" },
			Marker{ 0x00056916u, "NPCMortarOperation", "Mortar" },
			Marker{ 0x0011E6C7u, "NPCPaintWall", "Painting" },
			Marker{ 0x001153DCu, "NPCSinkMarker", "Using sink" },
			Marker{ 0x0005208Au, "NPCDishwashFemale", "Washing dishes" },
			Marker{ 0x0016BAE3u, "NPCMapLean", "Studying a map" },
			Marker{ 0x0016BAE5u, "NPCMapStand", "Studying a map" },
			Marker{ 0x00123678u, "NPCRefugeeFemaleA", "Refugee" },
			Marker{ 0x0012367Au, "NPCRefugeeFemaleB", "Refugee" },
			Marker{ 0x0012367Eu, "NPCRefugeeMaleA", "Refugee" },
			Marker{ 0x0012367Cu, "NPCRefugeeMaleB", "Refugee" },
			Marker{ 0x0019EDD7u, "NPCCoupleHolding", "Couple" },
			Marker{ 0x000224F7u, "FloorSitRadioListenMarker", "Listening to the radio" },
			Marker{ 0x001D2AF6u, "NPCInstituteScrewdriverLowInv01", "Screwdriver work" },
			Marker{ 0x001D2A46u, "NPCInstituteScrewdriverMedInv01", "Screwdriver work" },
			Marker{ 0x001D2A86u, "NPCWeldingLow", "Laser cutting" },
			Marker{ 0x001D2A85u, "NPCWeldingHigh", "Laser cutting" },
			Marker{ 0x00161C2Bu, "NPCUsherMarker", "Ushering" },
			Marker{ 0x001A5168u, "NPCUsherMarkerMirrored", "Ushering" },
			Marker{ 0x00032575u, "NPCInvChairSit", "Sitting" },
			Marker{ 0x00023B33u, "DLC03FeedingFish", "Feeding fish", "DLCCoast.esm" },
			Marker{ 0x0016FC1Cu, "DoctorUseSyringe", "Using a syringe" },
			Marker{ 0x0016BAE4u, "NPCMapPoint", "Studying a map" },
			Marker{ 0x0013789Eu, "NPCStandOnSoapBox", "Soap box speech" },
			Marker{ 0x001E5E8Bu, "NPCInstituteConsole", "Using a console" },
			Marker{ 0x001E5E8Cu, "NPCInstituteConsole", "Using a console" },
			Marker{ 0x001E84A2u, "NPCInstituteConsole", "Using a scanner" },
			Marker{ 0x001E88C2u, "NPCInstituteConsole", "Using a scanner" },
			Marker{ 0x001DFDEAu, "NPCPushBroomSweep", "Sweeping" },
			Marker{ 0x001DFDEBu, "NPCPushBroomSweepConstant", "Sweeping" },
			Marker{ 0x0022443Du, "NPCHandRailC", "Leaning" },
			Marker{ 0x000391E2u, "NPCHandRailC", "Leaning", "DLCCoast.esm" },
			Marker{ 0x001ED774u, "NPCWoundedSit", "Wounded" },
			Marker{ 0x0004BEF9u, "NPCWoundedSit", "Wounded", "DLCNukaWorld.esm" },
			Marker{ 0x0020CE96u, "NPCHoe", "Hoeing" },
			Marker{ 0x0020CE95u, "NPCWeedInvA", "Weeding" },
			Marker{ 0x001F6140u, "NPCMapStand", "Studying a map" },
			Marker{ 0x001F613Fu, "NPCMapLean", "Studying a map" },
			Marker{ 0x001D33E2u, "NPCHandRailC", "Leaning" },
			Marker{ 0x001B9B83u, "NPCUseJet", "Using Jet" },
			Marker{ 0x0015EFB8u, "NPCNeedlePrepIdleMarker", "Preparing a needle" },
			Marker{ 0x0014EB06u, "NPCMilitaryPoseIdleMarkerChild", "Military pose" },
			Marker{ 0x0001F86Du, "NPCShoppingIdleMarker", "Shopping" },
			Marker{ 0x00197E67u, "NPCPowerArmorExamineIdleMarker", "Examining in power armor" },
			Marker{ 0x0011B184u, "NPCLockpickingLowHeightIdleMarker", "Picking a lock" },
			Marker{ 0x000BD694u, "NPCLockpickingMediumHeightIdleMarker", "Picking a lock" },
			Marker{ 0x001B19B8u, "MrHandyIdleMarker", "Mr Handy gardening" },
			Marker{ 0x0019D592u, "MrHandyIdleMarker", "Mr Handy maintenance" },
			Marker{ 0x001ACBFAu, "MrHandyIdleMarker", "Mr Handy welding" },
			Marker{ 0x001538D9u, "MrHandyIdleMarker", "Mr Handy welding" },
			Marker{ 0x00068041u, "MrHandyIdleMarker", "Mr Handy trimming hedges" },
			Marker{ 0x0010F1E6u, "MrHandyIdleMarker", "Mr Handy trimming hedges" },
			Marker{ 0x0019FCCAu, "DogmeatSniff", "Dogmeat sniffing" },
			Marker{ 0x0016567Bu, "DogmeatSniff", "Dogmeat sniffing" },
			Marker{ 0x00001197u, "SodaDispenserNPCMarker", "Drinking soda", "DLCworkshop03.esm" },
			Marker{ 0x00051041u, "DLC04NPCUsePsycho", "Using Psycho", "DLCNukaWorld.esm" },
			Marker{ 0x00016134u, "DLC04NPCUsePsycho", "Pick-me-up station", "DLCNukaWorld.esm" },
			Marker{ 0x00053928u, "DLC04BottleChuggingIdleMarker", "Chugging a drink", "DLCNukaWorld.esm" },
			Marker{ 0x00024212u, "DLC04NPCDisciplePlayingKnifeIdleMarker", "Playing with a knife", "DLCNukaWorld.esm" },
			Marker{ 0x00024211u, "DLC04NPCDiscipleCleaningKnifeIdleMarker", "Cleaning a knife", "DLCNukaWorld.esm" },
			Marker{ 0x0003E634u, "DLC04NPCOperatorPreppingRifleIdleMarker", "Preparing a rifle", "DLCNukaWorld.esm" },
			Marker{ 0x0001B168u, "InspectUpIdleMarker", "Looking up", "DLCNukaWorld.esm" },
			Marker{ 0x000163FEu, "DLC04Primping", "Primping", "DLCNukaWorld.esm" },
			Marker{ 0x00050EF4u, "NPCPaintWall", "Painting", "DLCNukaWorld.esm" },
			Marker{ 0x00011FC4u, "NPCRefugeeMaleA", "Refugee", "DLCNukaWorld.esm" },
		};

		RE::BGSKeyword* g_workObject{ nullptr };

		[[nodiscard]] const Marker* MarkerFor(const RE::TESForm& a_base)
		{
			const auto formId = a_base.GetFormID();
			const auto localId = a_base.GetLocalFormID();
			const auto* file = a_base.GetFile(0);
			for (const auto& marker : kMarkers) {
				if (marker.file ? localId == marker.formId && file && _stricmp(file->filename.data(), marker.file) == 0 : formId == marker.formId) {
					return &marker;
				}
			}
			return nullptr;
		}

		[[nodiscard]] std::string_view BaseSkipReason(const RE::TESForm& a_base)
		{
			if (!MarkerFor(a_base)) {
				return "not supported";
			}
			if (a_base.GetIgnoredBySandbox()) {
				return "ignored by settlers";
			}
			const auto* furniture = a_base.As<RE::TESFurniture>();
			if (furniture && furniture->workbenchData.type != RE::WorkbenchData::Type::kNone) {
				return "workbench";
			}
			return {};
		}
	}

	void BuildCatalog()
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		if (!data) {
			REX::LogWarning("IMC: data handler missing; no markers will be found.");
			return;
		}
		g_workObject = data->FindForm<RE::BGSKeyword>(0x00020592u, "Fallout4.esm");

		std::uint32_t count{ 0 };
		const auto add = [&](const auto& a_forms) {
			for (const auto* form : a_forms) {
				count += form && BaseSkipReason(*form).empty();
			}
		};
		add(data->GetFormArray<RE::TESFurniture>());
		add(data->GetFormArray<RE::BGSIdleMarker>());
		REX::LogInformation("IMC: {} idle marker types supported.", count);
	}

	std::string_view SkipReason(const RE::TESObjectREFR& a_ref)
	{
		const auto* base = a_ref.GetBaseObject();
		if (!base) {
			return "no base object";
		}
		if (a_ref.IsCreated()) {
			return "placed at runtime";
		}
		if (g_workObject && RE::TESForm::ContainsKeyword(base, g_workObject).value_or(false)) {
			return "workshop job";
		}
		return BaseSkipReason(*base);
	}

	const char* MarkerName(const RE::TESForm& a_base)
	{
		const auto* marker = MarkerFor(a_base);
		return marker ? marker->name : "Idle";
	}

	std::string OverlayMeshPath(const RE::TESForm& a_base)
	{
		const auto* marker = MarkerFor(a_base);
		return marker ? std::format("IdleMarkerControl\\{}.nif", marker->model) : std::string{};
	}

	std::string ToggleKeyLabel()
	{
		auto* map = RE::ControlMap::GetSingleton();
		if (!map) {
			return "E";
		}

		const auto key = map->GetKeyCodeByControlName("Activate", RE::INPUT_DEVICE::kKeyboard);
		if (!key) {
			return "E";
		}

		if (auto name = F4SE::Inputs::GetKeyboardKeyName(*key)) {
			return std::string{ name->c_str() };
		}
		if (*key >= 'A' && *key <= 'Z') {
			return std::string(1, static_cast<char>(*key));
		}
		return "E";
	}

	std::string HologramKeyLabel()
	{
		return KeyCodes::DikName(Config::Get().toggleKey);
	}
}
