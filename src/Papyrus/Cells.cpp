// Cells, climate, worldspace and encounter zones. Ports of JIP LN's ln_fn_cell.h,
// jip_fn_climate.h, jip_fn_worldspace.h and the zone/cell parts of ln_fn_miscellaneous.h.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		RE::TESObjectCELL* PlayerCell()
		{
			const auto player = RE::PlayerCharacter::GetSingleton();
			return player ? player->parentCell : nullptr;
		}

		RE::TESClimate* AsClimate(RE::TESForm* a_form)
		{
			return a_form && a_form->GetFormType() == RE::ENUM_FORM_ID::kCLMT ? static_cast<RE::TESClimate*>(a_form) : nullptr;
		}

		RE::WeatherEntry* NthWeather(RE::TESForm* a_climate, std::int32_t a_index)
		{
			const auto climate = AsClimate(a_climate);
			if (!climate || a_index < 0) {
				return nullptr;
			}
			std::int32_t i = 0;
			for (const auto entry : climate->weatherList) {
				if (i++ == a_index) {
					return entry;
				}
			}
			return nullptr;
		}

		// JIP climbs parents while the "use parent climate" flag (0x10) is set.
		RE::TESWorldSpace* ClimateRoot(RE::TESWorldSpace* a_world)
		{
			using F = RE::TESWorldSpace::PARENT_USE_FLAG;
			while (a_world && a_world->parentWorld && a_world->parentUseFlags.all(F::kClimate)) {
				a_world = a_world->parentWorld;
			}
			return a_world;
		}

		// ---- Cells ------------------------------------------------------------------------

		// JIP returns a {x, y} map; Papyrus gets [x, y]. None = the player's cell.
		// Interior cells give [0, 0], as in JIP.
		std::vector<std::int32_t> GetCellCoords(Static, RE::TESObjectCELL* a_cell)
		{
			const auto cell = a_cell ? a_cell : PlayerCell();
			if (!cell || cell->IsInterior() || !cell->cellData.exterior) {
				return { 0, 0 };
			}
			return { cell->cellData.exterior->cellX, cell->cellData.exterior->cellY };
		}

		// FO4 cell flags are 16 bits (0 interior, 1 has water, 9 warn to leave...). FNV's
		// separate "inherit" flags (JIP ids 8-16) don't exist; ids 0-15 map to the bits.
		bool GetCellFlag(Static, RE::TESObjectCELL* a_cell, std::int32_t a_flag)
		{
			if (!a_cell || a_flag < 0 || a_flag > 15) {
				return false;
			}
			return (a_cell->cellFlags.underlying() & (1u << a_flag)) != 0;
		}

		void SetCellFlag(Static, RE::TESObjectCELL* a_cell, std::int32_t a_flag, bool a_value)
		{
			if (!a_cell || a_flag < 0 || a_flag > 15) {
				return;
			}
			const auto bit = static_cast<RE::TESObjectCELL::Flag>(1u << a_flag);
			if (a_value) {
				a_cell->cellFlags.set(bit);
			} else {
				a_cell->cellFlags.reset(bit);
			}
		}

		// None = the player's cell.
		float GetCellWaterHeight(Static, RE::TESObjectCELL* a_cell)
		{
			const auto cell = a_cell ? a_cell : PlayerCell();
			return cell ? cell->waterHeight : 0.0f;
		}

		void SetCellWaterHeight(Static, float a_height, RE::TESObjectCELL* a_cell)
		{
			if (const auto cell = a_cell ? a_cell : PlayerCell()) {
				cell->waterHeight = a_height;
			}
		}

		RE::TESForm* GetCellLightingTemplate(Static, RE::TESObjectCELL* a_cell)
		{
			return a_cell ? a_cell->lightingTemplate : nullptr;
		}

		// None clears the template. Anything that isn't a lighting template is ignored.
		void SetCellLightingTemplate(Static, RE::TESObjectCELL* a_cell, RE::TESForm* a_template)
		{
			if (!a_cell) {
				return;
			}
			if (!a_template) {
				a_cell->lightingTemplate = nullptr;
			} else if (a_template->GetFormType() == RE::ENUM_FORM_ID::kLGTM) {
				a_cell->lightingTemplate = static_cast<RE::BGSLightingTemplate*>(a_template);
			}
		}

		// ---- Climate ----------------------------------------------------------------------

		RE::TESForm* GetCurrentClimate(Static)
		{
			const auto sky = RE::Sky::GetSingleton();
			return sky ? sky->currentClimate : nullptr;
		}

		std::int32_t GetClimateNumWeatherTypes(Static, RE::TESForm* a_climate)
		{
			const auto climate = AsClimate(a_climate);
			if (!climate) {
				return 0;
			}
			std::int32_t n = 0;
			for ([[maybe_unused]] const auto entry : climate->weatherList) {
				++n;
			}
			return n;
		}

		RE::TESWeather* GetClimateNthWeatherType(Static, RE::TESForm* a_climate, std::int32_t a_index)
		{
			const auto entry = NthWeather(a_climate, a_index);
			return entry ? entry->weather : nullptr;
		}

		std::int32_t GetClimateNthWeatherChance(Static, RE::TESForm* a_climate, std::int32_t a_index)
		{
			const auto entry = NthWeather(a_climate, a_index);
			return entry ? static_cast<std::int32_t>(entry->chance) : 0;
		}

		RE::TESGlobal* GetClimateNthWeatherGlobal(Static, RE::TESForm* a_climate, std::int32_t a_index)
		{
			const auto entry = NthWeather(a_climate, a_index);
			return entry ? entry->chanceVar : nullptr;
		}

		// ---- Worldspaces ------------------------------------------------------------------

		RE::TESForm* GetWorldspaceClimate(Static, RE::TESWorldSpace* a_world)
		{
			const auto root = ClimateRoot(a_world);
			return root ? root->climate : nullptr;
		}

		// As JIP: stops inheriting the parent's climate, and if the player is in this
		// worldspace the sky switches to the new climate straight away.
		void SetWorldspaceClimate(Static, RE::TESWorldSpace* a_world, RE::TESForm* a_climate)
		{
			if (!a_world || (a_climate && !AsClimate(a_climate))) {
				return;
			}
			const auto climate = AsClimate(a_climate);
			a_world->parentUseFlags.reset(RE::TESWorldSpace::PARENT_USE_FLAG::kClimate);
			a_world->climate = climate;

			const auto sky = RE::Sky::GetSingleton();
			const auto cell = PlayerCell();
			if (sky && cell && cell->IsExterior() && ClimateRoot(cell->worldSpace) == a_world) {
				sky->currentClimate = climate;
			}
		}

		RE::TESWorldSpace* GetWorldspaceParentWorldspace(Static, RE::TESWorldSpace* a_world)
		{
			return a_world ? a_world->parentWorld : nullptr;
		}

		// ---- Encounter zones --------------------------------------------------------------

		// Zone of the reference's cell. FO4's lookup also falls back to the cell's location
		// (JIP only reads the cell's own zone).
		RE::BGSEncounterZone* GetZone(Static, RE::TESObjectREFR* a_ref)
		{
			return a_ref && a_ref->parentCell ? a_ref->parentCell->GetEncounterZone() : nullptr;
		}

		// aiFlagMask as in JIP: a bit mask. FO4 bits: 1 never resets, 2 match PC below
		// minimum level, 4 disable combat boundary, 8 workshop.
		bool GetZoneFlag(Static, RE::BGSEncounterZone* a_zone, std::int32_t a_mask)
		{
			return a_zone && (a_zone->data.flags.underlying() & static_cast<std::uint8_t>(a_mask)) != 0;
		}

		void SetZoneFlag(Static, RE::BGSEncounterZone* a_zone, std::int32_t a_mask, bool a_value)
		{
			if (!a_zone) {
				return;
			}
			using F = RE::ENCOUNTER_ZONE_DATA::FLAG;
			for (std::uint32_t bit = 0; bit < 8; ++bit) {
				if (a_mask & (1 << bit)) {
					a_value ? a_zone->data.flags.set(static_cast<F>(1u << bit)) : a_zone->data.flags.reset(static_cast<F>(1u << bit));
				}
			}
		}
	}

	void RegisterCells(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellCoords", GetCellCoords);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellFlag", GetCellFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCellFlag", SetCellFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellWaterHeight", GetCellWaterHeight);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCellWaterHeight", SetCellWaterHeight);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellLightingTemplate", GetCellLightingTemplate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCellLightingTemplate", SetCellLightingTemplate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCurrentClimate", GetCurrentClimate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateNumWeatherTypes", GetClimateNumWeatherTypes);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateNthWeatherType", GetClimateNthWeatherType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateNthWeatherChance", GetClimateNthWeatherChance);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateNthWeatherGlobal", GetClimateNthWeatherGlobal);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWorldspaceClimate", GetWorldspaceClimate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWorldspaceClimate", SetWorldspaceClimate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWorldspaceParentWorldspace", GetWorldspaceParentWorldspace);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetZone", GetZone);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetZoneFlag", GetZoneFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetZoneFlag", SetZoneFlag);
	}
}
