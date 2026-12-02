// 0.4.0: image spaces, water and weather traits, climate weather lists, cell extras, player
// perks and regions, spell flags, quest targets, impact models, sound state. Ports of JIP LN.
// Trait ids follow Fallout 4's record order: FNV's layouts differ.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		template <class T>
		T* AsType(RE::TESForm* a_form, RE::ENUM_FORM_ID a_type)
		{
			return a_form && a_form->GetFormType() == a_type ? static_cast<T*>(a_form) : nullptr;
		}

		RE::TESClimate* AsClimate(RE::TESForm* f) { return AsType<RE::TESClimate>(f, RE::ENUM_FORM_ID::kCLMT); }

		// ---- Image spaces -----------------------------------------------------------------
		// 22 consecutive floats: HDR 0-8, cinematic 9-11, tint 12-15, depth of field 16-21.
		float* ImageSpaceTrait(RE::TESForm* a_form, std::int32_t a_id)
		{
			static_assert(sizeof(RE::ImageSpaceBaseData) == 22 * sizeof(float));
			const auto is = AsType<RE::TESImageSpace>(a_form, RE::ENUM_FORM_ID::kIMGS);
			return is && a_id >= 0 && a_id < 22 ? reinterpret_cast<float*>(&is->data) + a_id : nullptr;
		}

		float GetImageSpaceTrait(Static, RE::TESForm* a_is, std::int32_t a_id)
		{
			const auto p = ImageSpaceTrait(a_is, a_id);
			return p ? *p * (a_id >= 13 && a_id <= 15 ? 255.0f : 1.0f) : 0.0f;
		}

		void SetImageSpaceTrait(Static, RE::TESForm* a_is, std::int32_t a_id, float a_value)
		{
			// 21 (depth-of-field mode) may not be a plain number in the record: read-only.
			if (const auto p = ImageSpaceTrait(a_is, a_id); p && a_id != 21) {
				*p = a_value * (a_id >= 13 && a_id <= 15 ? 1.0f / 255.0f : 1.0f);
			}
		}

		// JIP ids 0-2 and 64-67. The animated curves (3-63) aren't ported.
		float GetImageSpaceModTrait(Static, RE::TESImageSpaceModifier* a_imod, std::int32_t a_id)
		{
			if (!a_imod) {
				return 0.0f;
			}
			const auto& d = a_imod->data;
			switch (a_id) {
			case 0: return d.duration;
			case 1: return d.radialBlurCenter.x;
			case 2: return d.radialBlurCenter.y;
			case 64: return d.animatable ? 1.0f : 0.0f;
			case 65: return d.useTargetForRadialBlur ? 1.0f : 0.0f;
			case 66: return d.useTargetForDepthOfField ? 1.0f : 0.0f;
			case 67: return static_cast<float>(static_cast<std::uint8_t>(d.depthOfFieldMode));
			default: return 0.0f;
			}
		}

		void SetImageSpaceModTrait(Static, RE::TESImageSpaceModifier* a_imod, std::int32_t a_id, float a_value)
		{
			if (!a_imod) {
				return;
			}
			auto& d = a_imod->data;
			switch (a_id) {
			case 0: d.duration = a_value; break;
			case 1: d.radialBlurCenter.x = a_value; break;
			case 2: d.radialBlurCenter.y = a_value; break;
			case 64: d.animatable = a_value != 0.0f; break;
			case 65: d.useTargetForRadialBlur = a_value != 0.0f; break;
			case 66: d.useTargetForDepthOfField = a_value != 0.0f; break;
			case 67: d.depthOfFieldMode = static_cast<std::int8_t>(std::clamp(a_value, 0.0f, 3.0f)); break;
			default: break;
			}
		}

		// ---- Water ------------------------------------------------------------------------
		constexpr std::int32_t kWaterSSR = 50;  // ids 0-49 are the 4-byte fields 0x00-0xC4

		bool WaterIsColor(std::int32_t i) { return i == 1 || i == 2 || i == 9 || i == 24 || i == 48 || i == 49; }

		float GetWaterTrait(Static, RE::TESWaterForm* a_water, std::int32_t a_id)
		{
			if (!a_water || a_id < 0 || a_id > kWaterSSR || WaterIsColor(a_id)) {
				return 0.0f;
			}
			if (a_id == kWaterSSR) {
				return a_water->data.ssrEnabled ? 1.0f : 0.0f;
			}
			return reinterpret_cast<const float*>(&a_water->data)[a_id];
		}

		void SetWaterTrait(Static, RE::TESWaterForm* a_water, std::int32_t a_id, float a_value)
		{
			if (!a_water || a_id < 0 || a_id > kWaterSSR || WaterIsColor(a_id)) {
				return;
			}
			if (a_id == kWaterSSR) {
				a_water->data.ssrEnabled = a_value != 0.0f;
			} else {
				reinterpret_cast<float*>(&a_water->data)[a_id] = a_value;
			}
		}

		// Colours get their own Int functions: RRRGGGBBB doesn't fit a float exactly.
		std::int32_t GetWaterColor(Static, RE::TESWaterForm* a_water, std::int32_t a_id)
		{
			if (!a_water || !WaterIsColor(a_id)) {
				return 0;
			}
			const auto c = reinterpret_cast<const std::uint32_t*>(&a_water->data)[a_id];
			return static_cast<std::int32_t>((c & 0xFF) * 1000000 + ((c >> 8) & 0xFF) * 1000 + ((c >> 16) & 0xFF));
		}

		void SetWaterColor(Static, RE::TESWaterForm* a_water, std::int32_t a_id, std::int32_t a_rgb)
		{
			if (!a_water || !WaterIsColor(a_id) || a_rgb < 0) {
				return;
			}
			auto& c = reinterpret_cast<std::uint32_t*>(&a_water->data)[a_id];
			const auto r = std::min(a_rgb / 1000000, 255), g = std::min(a_rgb / 1000 % 1000, 255), b = std::min(a_rgb % 1000, 255);
			c = (c & 0xFF000000u) | static_cast<std::uint32_t>(r | (g << 8) | (b << 16));
		}

		// ---- Weather and climate ----------------------------------------------------------
		// Raw bytes 0-255, TESWeather::WeatherData order.
		std::int32_t GetWeatherTraitNumeric(Static, RE::TESWeather* a_weather, std::int32_t a_id)
		{
			return a_weather && a_id >= 0 && a_id < 20 ? static_cast<std::uint8_t>(a_weather->weatherData[a_id]) : 0;
		}

		void SetWeatherTraitNumeric(Static, RE::TESWeather* a_weather, std::int32_t a_id, std::int32_t a_value)
		{
			if (a_weather && a_id >= 0 && a_id < 20) {
				a_weather->weatherData[a_id] = static_cast<std::int8_t>(static_cast<std::uint8_t>(std::clamp(a_value, 0, 255)));
			}
		}

		// The sky walks these lists on the main thread, so edits are queued there.
		bool ClimateAddWeatherType(Static, RE::TESForm* a_climate, RE::TESWeather* a_weather, std::int32_t a_chance, RE::TESGlobal* a_global)
		{
			const auto climate = AsClimate(a_climate);
			const auto tasks = F4SE::GetTaskInterface();
			if (!climate || !a_weather || a_chance < 0 || !tasks) {
				return false;
			}
			tasks->AddTask([=]() {
				RE::WeatherEntry* entry = nullptr;
				for (const auto e : climate->weatherList) {
					if (e && e->weather == a_weather) {
						entry = e;
						break;
					}
				}
				const bool add = !entry;
				if (add) {
					// Game heap, because the game frees these with the climate.
					entry = static_cast<RE::WeatherEntry*>(RE::malloc(sizeof(RE::WeatherEntry)));
					if (!entry) {
						return;
					}
				}
				entry->weather = a_weather;
				entry->chance = static_cast<std::uint32_t>(a_chance % 101);
				entry->chanceVar = a_global;
				if (add) {
					climate->weatherList.insert_after(climate->weatherList.before_begin(), entry);
				}
			});
			return true;
		}

		// The entry's 24 bytes are left allocated: the sky may still hold the pointer.
		bool ClimateRemoveWeatherType(Static, RE::TESForm* a_climate, RE::TESWeather* a_weather)
		{
			const auto climate = AsClimate(a_climate);
			const auto tasks = F4SE::GetTaskInterface();
			if (!climate || !a_weather || !tasks) {
				return false;
			}
			tasks->AddTask([=]() {
				auto& list = climate->weatherList;
				for (auto prev = list.before_begin(), it = list.begin(); it != list.end(); prev = it++) {
					if (*it && (*it)->weather == a_weather) {
						list.erase_after(prev);
						return;
					}
				}
			});
			return true;
		}

		// ---- Cells and regions ------------------------------------------------------------
		// CommonLibF4 has no classes for these two extra data types. Each holds one value right
		// after the BSExtraData header (0x18), as their constructors in Fallout4.exe show.
		RE::TESForm* GetCellImageSpace(Static, RE::TESObjectCELL* a_cell)
		{
			const auto x = a_cell && a_cell->extraList ? a_cell->extraList->GetByType(RE::EXTRA_DATA_TYPE::kImageSpace) : nullptr;
			return x ? *reinterpret_cast<RE::TESForm**>(reinterpret_cast<std::uintptr_t>(x) + 0x18) : nullptr;
		}

		// Interiors only, degrees.
		float GetCellNorthRotation(Static, RE::TESObjectCELL* a_cell)
		{
			const auto x = a_cell && a_cell->IsInterior() && a_cell->extraList ? a_cell->extraList->GetByType(RE::EXTRA_DATA_TYPE::kNorthRotation) : nullptr;
			return x ? *reinterpret_cast<float*>(reinterpret_cast<std::uintptr_t>(x) + 0x18) * 57.29577951308232f : 0.0f;
		}

		// Regions of the player's cell.
		std::vector<RE::TESForm*> GetPlayerRegions(Static)
		{
			std::vector<RE::TESForm*> out;
			const auto player = RE::PlayerCharacter::GetSingleton();
			const auto cell = player ? player->GetParentCell() : nullptr;
			if (const auto list = cell ? cell->GetRegionList(false) : nullptr) {
				for (const auto region : *list) {
					if (region) {
						out.push_back(region);
					}
				}
			}
			return out;
		}

		// ---- Perks, spells, movement ------------------------------------------------------
		std::vector<RE::BGSPerk*> GetPlayerPerks(Static)
		{
			std::vector<RE::BGSPerk*> out;
			const auto player = RE::PlayerCharacter::GetSingleton();
			const auto data = RE::TESDataHandler::GetSingleton();
			if (player && data) {
				for (const auto perk : data->GetFormArray<RE::BGSPerk>()) {
					if (perk && player->GetPerkRank(perk) > 0) {
						out.push_back(perk);
					}
				}
			}
			return out;
		}

		std::uint32_t* MagicFlags(RE::TESForm* a_form)
		{
			if (!a_form) {
				return nullptr;
			}
			switch (a_form->GetFormType()) {
			case RE::ENUM_FORM_ID::kSPEL: return &static_cast<RE::SpellItem*>(a_form)->data.flags;
			case RE::ENUM_FORM_ID::kENCH: return &static_cast<RE::EnchantmentItem*>(a_form)->data.flags;
			case RE::ENUM_FORM_ID::kALCH: return &static_cast<RE::AlchemyItem*>(a_form)->data.flags;
			default: return nullptr;
			}
		}

		// Bit index 0-31 (FO4 bits).
		bool GetEffectFlag(Static, RE::TESForm* a_item, std::int32_t a_flag)
		{
			const auto f = MagicFlags(a_item);
			return f && a_flag >= 0 && a_flag <= 31 && (*f & (1u << a_flag)) != 0;
		}

		void SetEffectFlag(Static, RE::TESForm* a_item, std::int32_t a_flag, bool a_value)
		{
			if (const auto f = MagicFlags(a_item); f && a_flag >= 0 && a_flag <= 31) {
				*f = a_value ? (*f | (1u << a_flag)) : (*f & ~(1u << a_flag));
			}
		}

		// Raw 14-bit movement mode from the actor's state.
		std::int32_t GetActorMovementFlags(Static, RE::Actor* a_actor)
		{
			return a_actor ? static_cast<std::int32_t>(a_actor->moveMode) : 0;
		}

		// ---- Quests -----------------------------------------------------------------------
		// Quests with a displayed objective; a_completed picks completed quests, else open ones.
		std::vector<RE::TESQuest*> GetQuests(Static, bool a_completed)
		{
			std::vector<RE::TESQuest*> out;
			if (const auto data = RE::TESDataHandler::GetSingleton()) {
				for (const auto q : data->GetFormArray<RE::TESQuest>()) {
					if (!q || ((q->data.flags & 2) != 0) != a_completed) {
						continue;
					}
					for (const auto o : q->objectives) {
						if (o && (o->state & 1)) {
							out.push_back(q);
							break;
						}
					}
				}
			}
			return out;
		}

		// Targets of an objective, from its quest aliases. JIP also tests each target's
		// conditions and that the objective is open; this lists all filled targets.
		std::vector<RE::TESObjectREFR*> FindTargets(RE::TESQuest* a_quest, std::int32_t a_index)
		{
			std::vector<RE::TESObjectREFR*> out;
			if (!a_quest) {
				return out;
			}
			for (const auto o : a_quest->objectives) {
				if (!o || o->index != a_index || !o->targets) {
					continue;
				}
				for (std::uint32_t i = 0; i < o->numTargets; ++i) {
					if (const auto t = o->targets[i]) {
						if (const auto ref = a_quest->GetAliasedRef(t->targetAlias).get()) {
							out.push_back(ref.get());
						}
					}
				}
				break;
			}
			return out;
		}

		std::vector<RE::TESObjectREFR*> GetObjectiveTargets(Static, RE::TESQuest* a_quest, std::int32_t a_index)
		{
			return FindTargets(a_quest, a_index);
		}

		bool GetObjectiveHasTarget(Static, RE::TESQuest* a_quest, std::int32_t a_index, RE::TESObjectREFR* a_ref)
		{
			const auto targets = FindTargets(a_quest, a_index);
			return a_ref && std::ranges::find(targets, a_ref) != targets.end();
		}

		// ---- Impact data and sound --------------------------------------------------------
		std::string GetImpactDataModel(Static, RE::TESForm* a_impact)
		{
			const auto i = AsType<RE::BGSImpactData>(a_impact, RE::ENUM_FORM_ID::kIPCT);
			return i && !i->model.empty() ? std::string(i->model.c_str()) : std::string{};
		}

		void SetImpactDataModel(Static, RE::TESForm* a_impact, std::string_view a_path)
		{
			if (const auto i = AsType<RE::BGSImpactData>(a_impact, RE::ENUM_FORM_ID::kIPCT)) {
				i->model = a_path;
			}
		}

		// 0-100. None = master volume.
		float GetGameVolume(Static, RE::BGSSoundCategory* a_category)
		{
			if (a_category) {
				return a_category->volumeMult * 100.0f;
			}
			const auto audio = RE::BSAudioManager::GetSingleton();
			return audio ? audio->masterVolume * 100.0f : 0.0f;
		}

		// a_instance: the number Sound.Play() returned.
		bool IsSoundPlaying(Static, std::int32_t a_instance)
		{
			if (a_instance <= 0) {
				return false;
			}
			RE::BSSoundHandle handle;
			handle.soundID = static_cast<std::uint32_t>(a_instance);
			return handle.IsPlaying();
		}
	}

	void RegisterBatch4(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetImageSpaceTrait", GetImageSpaceTrait);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetImageSpaceTrait", SetImageSpaceTrait);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetImageSpaceModTrait", GetImageSpaceModTrait);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetImageSpaceModTrait", SetImageSpaceModTrait);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWaterTrait", GetWaterTrait);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWaterTrait", SetWaterTrait);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWaterColor", GetWaterColor);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWaterColor", SetWaterColor);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeatherTraitNumeric", GetWeatherTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeatherTraitNumeric", SetWeatherTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "ClimateAddWeatherType", ClimateAddWeatherType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "ClimateRemoveWeatherType", ClimateRemoveWeatherType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellImageSpace", GetCellImageSpace);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCellNorthRotation", GetCellNorthRotation);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPlayerRegions", GetPlayerRegions);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPlayerPerks", GetPlayerPerks);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetEffectFlag", GetEffectFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetEffectFlag", SetEffectFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorMovementFlags", GetActorMovementFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetQuests", GetQuests);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetObjectiveTargets", GetObjectiveTargets);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetObjectiveHasTarget", GetObjectiveHasTarget);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetImpactDataModel", GetImpactDataModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetImpactDataModel", SetImpactDataModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetGameVolume", GetGameVolume);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsSoundPlaying", IsSoundPlaying);
	}
}
