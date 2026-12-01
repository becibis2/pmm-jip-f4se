// Water, worldspace flags, light forms and map markers. Ports of JIP LN's ln_fn_cell.h,
// jip_fn_cell.h, jip_fn_worldspace.h, jip_fn_light.h and ln_fn_map_marker.h.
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

		RE::TESWaterForm* AsWater(RE::TESForm* a_form)
		{
			return a_form && a_form->GetFormType() == RE::ENUM_FORM_ID::kWATR ? static_cast<RE::TESWaterForm*>(a_form) : nullptr;
		}

		// ---- Water ------------------------------------------------------------------------

		// The cell's own water, else its worldspace's, else the game default (as JIP, which
		// falls back to the worldspace). None = the player's cell.
		RE::TESForm* GetCellWaterForm(Static, RE::TESObjectCELL* a_cell)
		{
			const auto cell = a_cell ? a_cell : PlayerCell();
			return cell ? cell->GetWaterType() : nullptr;
		}

		// JIP adds or removes the cell's water extra data. PMM JIP can only change cells that
		// already have their own water entry (creating engine extra data from a plugin isn't
		// safe yet); None clears it so the worldspace water applies. Returns whether it applied.
		bool SetCellWaterForm(Static, RE::TESObjectCELL* a_cell, RE::TESForm* a_water)
		{
			if (!a_cell || (a_water && !AsWater(a_water)) || !a_cell->extraList) {
				return false;
			}
			const auto xWater = a_cell->extraList->GetByType<RE::ExtraCellWaterType>();
			if (!xWater) {
				return false;
			}
			xWater->water = AsWater(a_water);
			return true;
		}

		// The worldspace's own water setting (no parent lookup, as in JIP).
		RE::TESForm* GetWorldspaceWaterType(Static, RE::TESWorldSpace* a_world)
		{
			return a_world ? a_world->worldWater : nullptr;
		}

		void SetWorldspaceWaterType(Static, RE::TESWorldSpace* a_world, RE::TESForm* a_water)
		{
			if (a_world && (!a_water || AsWater(a_water))) {
				a_world->worldWater = AsWater(a_water);
			}
		}

		// The exterior cell at grid (x, y) in the worldspace, if the game has created it (cells
		// far from the player may not exist yet). Searches by coordinates rather than relying
		// on the cell map's key format.
		RE::TESObjectCELL* GetExteriorCell(Static, RE::TESWorldSpace* a_world, std::int32_t a_x, std::int32_t a_y)
		{
			if (!a_world) {
				return nullptr;
			}
			for (const auto& [key, cell] : a_world->cellMap) {
				if (cell && cell->IsExterior() && cell->cellData.exterior &&
					cell->cellData.exterior->cellX == a_x && cell->cellData.exterior->cellY == a_y) {
					return cell;
				}
			}
			return nullptr;
		}

		// ---- Worldspace flags -------------------------------------------------------------

		// Bits 0-7 of the WRLD DATA flags, as in JIP.
		bool GetWorldspaceFlag(Static, RE::TESWorldSpace* a_world, std::int32_t a_flag)
		{
			return a_world && a_flag >= 0 && a_flag <= 7 && (static_cast<std::uint8_t>(a_world->worldFlags) & (1u << a_flag)) != 0;
		}

		void SetWorldspaceFlag(Static, RE::TESWorldSpace* a_world, std::int32_t a_flag, bool a_value)
		{
			if (!a_world || a_flag < 0 || a_flag > 7) {
				return;
			}
			auto flags = static_cast<std::uint8_t>(a_world->worldFlags);
			flags = a_value ? (flags | (1u << a_flag)) : (flags & ~(1u << a_flag));
			a_world->worldFlags = static_cast<std::int8_t>(flags);
		}

		// ---- Light forms ------------------------------------------------------------------
		// Changes apply to lights loaded afterwards; JIP also refreshes lights already in the
		// scene, which isn't ported yet.

		bool GetLightFlag(Static, RE::TESObjectLIGH* a_light, std::int32_t a_flag)
		{
			return a_light && a_flag >= 0 && a_flag <= 31 && (a_light->data.flags & (1u << a_flag)) != 0;
		}

		void SetLightFlag(Static, RE::TESObjectLIGH* a_light, std::int32_t a_flag, bool a_value)
		{
			if (!a_light || a_flag < 0 || a_flag > 31) {
				return;
			}
			const auto bit = 1u << a_flag;
			a_light->data.flags = a_value ? (a_light->data.flags | bit) : (a_light->data.flags & ~bit);
		}

		// Trait ids 0-6 are JIP's: 0 radius, 1 red, 2 green, 3 blue, 4 falloff exponent, 5 FOV,
		// 6 fade. FO4-only additions: 7 near clip distance, 8 flicker intensity amplitude,
		// 9 flicker movement amplitude.
		// FO4 packs the colour as R, G, B, unused bytes (low byte = red).
		float GetLightTraitNumeric(Static, RE::TESObjectLIGH* a_light, std::int32_t a_trait)
		{
			if (!a_light) {
				return 0.0f;
			}
			const auto& d = a_light->data;
			switch (a_trait) {
			case 0: return static_cast<float>(d.radius);
			case 1: return static_cast<float>(d.color & 0xFF);
			case 2: return static_cast<float>((d.color >> 8) & 0xFF);
			case 3: return static_cast<float>((d.color >> 16) & 0xFF);
			case 4: return d.fallOffExponent;
			case 5: return d.fov;
			case 6: return a_light->fade;
			case 7: return d.nearDistance;
			case 8: return d.flickerIntensityAmplitude;
			case 9: return d.flickerMovementAmplitude;
			default: return 0.0f;
			}
		}

		void SetLightTraitNumeric(Static, RE::TESObjectLIGH* a_light, std::int32_t a_trait, float a_value)
		{
			if (!a_light) {
				return;
			}
			auto& d = a_light->data;
			const auto setByte = [&](std::uint32_t a_shift) {
				const auto v = static_cast<std::uint32_t>(std::clamp(static_cast<int>(a_value), 0, 255));
				d.color = (d.color & ~(0xFFu << a_shift)) | (v << a_shift);
			};
			switch (a_trait) {
			case 0: d.radius = static_cast<std::uint32_t>(std::max(0, static_cast<int>(a_value))); break;
			case 1: setByte(0); break;
			case 2: setByte(8); break;
			case 3: setByte(16); break;
			case 4: d.fallOffExponent = a_value; break;
			case 5: d.fov = a_value; break;
			case 6: a_light->fade = a_value; break;
			case 7: d.nearDistance = a_value; break;
			case 8: d.flickerIntensityAmplitude = a_value; break;
			case 9: d.flickerMovementAmplitude = a_value; break;
			default: break;
			}
		}

		// ---- Map markers ------------------------------------------------------------------
		// Flags are the same bits as in FNV / JIP: 1 visible, 2 can travel, 4 hidden.

		RE::MapMarkerData* MarkerData(RE::TESObjectREFR* a_ref)
		{
			if (!a_ref || !a_ref->extraList) {
				return nullptr;
			}
			const auto x = a_ref->extraList->GetByType<RE::ExtraMapMarker>();
			return x ? x->mapMarkerData : nullptr;
		}

		void SetMarkerBit(RE::TESObjectREFR* a_ref, std::uint8_t a_bit, bool a_value)
		{
			if (const auto m = MarkerData(a_ref)) {
				m->flags = a_value ? (m->flags | a_bit) : (m->flags & ~a_bit);
			}
		}

		// JIP: the reference's base is the MapMarker static (form 0x10), which FO4 shares.
		bool IsMapMarker(Static, RE::TESObjectREFR* a_ref)
		{
			const auto base = a_ref ? a_ref->GetObjectReference() : nullptr;
			return base && base->GetFormID() == 0x10;
		}

		std::string GetMapMarkerName(Static, RE::TESObjectREFR* a_ref)
		{
			const auto m = MarkerData(a_ref);
			return m ? std::string(static_cast<std::string_view>(m->fullName)) : std::string{};
		}

		void SetMapMarkerName(Static, RE::TESObjectREFR* a_ref, std::string_view a_name)
		{
			if (const auto m = MarkerData(a_ref)) {
				m->fullName = a_name;
			}
		}

		bool GetMapMarkerVisible(Static, RE::TESObjectREFR* a_ref)
		{
			const auto m = MarkerData(a_ref);
			return m && (m->flags & 1);
		}

		void SetMapMarkerVisible(Static, RE::TESObjectREFR* a_ref, bool a_value) { SetMarkerBit(a_ref, 1, a_value); }

		bool GetMapMarkerTravel(Static, RE::TESObjectREFR* a_ref)
		{
			const auto m = MarkerData(a_ref);
			return m && (m->flags & 2);
		}

		void SetMapMarkerTravel(Static, RE::TESObjectREFR* a_ref, bool a_value) { SetMarkerBit(a_ref, 2, a_value); }

		bool GetMapMarkerHidden(Static, RE::TESObjectREFR* a_ref)
		{
			const auto m = MarkerData(a_ref);
			return m && (m->flags & 4);
		}

		void SetMapMarkerHidden(Static, RE::TESObjectREFR* a_ref, bool a_value) { SetMarkerBit(a_ref, 4, a_value); }

		// -1 if not a map marker (as in JIP). FO4 has 91 icon types (0-90).
		std::int32_t GetMapMarkerType(Static, RE::TESObjectREFR* a_ref)
		{
			const auto m = MarkerData(a_ref);
			return m ? static_cast<std::int32_t>(m->type.underlying()) : -1;
		}

		void SetMapMarkerType(Static, RE::TESObjectREFR* a_ref, std::int32_t a_type)
		{
			const auto m = MarkerData(a_ref);
			if (m && a_type >= 0 && a_type < static_cast<std::int32_t>(RE::MARKER_TYPE::kCountTotal)) {
				m->type = static_cast<RE::MARKER_TYPE>(a_type);
			}
		}
	}

	void RegisterWorld(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellWaterForm", GetCellWaterForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCellWaterForm", SetCellWaterForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWorldspaceWaterType", GetWorldspaceWaterType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWorldspaceWaterType", SetWorldspaceWaterType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetExteriorCell", GetExteriorCell);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWorldspaceFlag", GetWorldspaceFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWorldspaceFlag", SetWorldspaceFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLightFlag", GetLightFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetLightFlag", SetLightFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLightTraitNumeric", GetLightTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetLightTraitNumeric", SetLightTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsMapMarker", IsMapMarker);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMapMarkerName", GetMapMarkerName);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMapMarkerName", SetMapMarkerName);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMapMarkerVisible", GetMapMarkerVisible);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMapMarkerVisible", SetMapMarkerVisible);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMapMarkerTravel", GetMapMarkerTravel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMapMarkerTravel", SetMapMarkerTravel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMapMarkerHidden", GetMapMarkerHidden);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMapMarkerHidden", SetMapMarkerHidden);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMapMarkerType", GetMapMarkerType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMapMarkerType", SetMapMarkerType);
	}
}
