// Climate and weather data, water forms, grass, land textures and activators. Ports of JIP
// LN's jip_fn_climate.h, jip_fn_weather.h, jip_fn_water.h, jip_fn_grass.h,
// jip_fn_land_texture.h and jip_fn_activator.h.
//
// Texture and model path setters change the form; anything already loaded keeps its old
// assets until it reloads.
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

		RE::TESClimate*     AsClimate(RE::TESForm* f) { return AsType<RE::TESClimate>(f, RE::ENUM_FORM_ID::kCLMT); }
		RE::TESWaterForm*   AsWater(RE::TESForm* f) { return AsType<RE::TESWaterForm>(f, RE::ENUM_FORM_ID::kWATR); }
		RE::TESGrass*       AsGrass(RE::TESForm* f) { return AsType<RE::TESGrass>(f, RE::ENUM_FORM_ID::kGRAS); }
		RE::TESLandTexture* AsLandTexture(RE::TESForm* f) { return AsType<RE::TESLandTexture>(f, RE::ENUM_FORM_ID::kLTEX); }
		RE::TESImageSpace*  AsImageSpace(RE::TESForm* f) { return AsType<RE::TESImageSpace>(f, RE::ENUM_FORM_ID::kIMGS); }

		std::string Str(const RE::BSFixedString& a_s) { return a_s.empty() ? std::string{} : std::string(a_s.c_str()); }

		// JIP packs colours as decimal RRRGGGBBB (e.g. 255128000). FO4 stores R, G, B bytes
		// with red in the low byte.
		std::int32_t ToDecRGB(std::uint32_t a_c)
		{
			return static_cast<std::int32_t>((a_c & 0xFF) * 1000000 + ((a_c >> 8) & 0xFF) * 1000 + ((a_c >> 16) & 0xFF));
		}

		std::uint32_t FromDecRGB(std::int32_t a_dec, std::uint32_t a_old)
		{
			const auto r = std::min(a_dec / 1000000, 255), g = std::min((a_dec / 1000) % 1000, 255), b = std::min(a_dec % 1000, 255);
			return (a_old & 0xFF000000u) | static_cast<std::uint32_t>(r) | (static_cast<std::uint32_t>(g) << 8) | (static_cast<std::uint32_t>(b) << 16);
		}

		// ---- Climate ----------------------------------------------------------------------

		std::string GetClimateSunTexture(Static, RE::TESForm* a_climate)
		{
			const auto c = AsClimate(a_climate);
			return c ? Str(c->skyObjects[0].textureName) : std::string{};
		}

		void SetClimateSunTexture(Static, RE::TESForm* a_climate, std::string_view a_path)
		{
			if (const auto c = AsClimate(a_climate)) {
				c->skyObjects[0].textureName = a_path;
			}
		}

		std::string GetClimateSunGlareTexture(Static, RE::TESForm* a_climate)
		{
			const auto c = AsClimate(a_climate);
			return c ? Str(c->skyObjects[1].textureName) : std::string{};
		}

		void SetClimateSunGlareTexture(Static, RE::TESForm* a_climate, std::string_view a_path)
		{
			if (const auto c = AsClimate(a_climate)) {
				c->skyObjects[1].textureName = a_path;
			}
		}

		std::string GetClimateNightSkyModel(Static, RE::TESForm* a_climate)
		{
			const auto c = AsClimate(a_climate);
			return c ? Str(c->nightSky.model) : std::string{};
		}

		void SetClimateNightSkyModel(Static, RE::TESForm* a_climate, std::string_view a_path)
		{
			if (const auto c = AsClimate(a_climate)) {
				c->nightSky.model = a_path;
			}
		}

		// JIP ids (same TNAM layout in FO4): 0 sunrise begin, 1 sunrise end, 2 sunset begin,
		// 3 sunset end (minutes after midnight, stored in 10-minute steps), 4 volatility,
		// 5 moon flags (top 2 bits of the phase byte), 6 moon phase length (days).
		std::int32_t GetClimateTraitNumeric(Static, RE::TESForm* a_climate, std::int32_t a_id)
		{
			const auto c = AsClimate(a_climate);
			if (!c || a_id < 0 || a_id > 6) {
				return 0;
			}
			const auto d = reinterpret_cast<const std::uint8_t*>(c->data);
			if (a_id <= 3) {
				return d[a_id] * 10;
			}
			if (a_id == 4) {
				return d[4];
			}
			return a_id == 5 ? (d[5] >> 6) : (d[5] & 63);
		}

		void SetClimateTraitNumeric(Static, RE::TESForm* a_climate, std::int32_t a_id, std::int32_t a_value)
		{
			const auto c = AsClimate(a_climate);
			if (!c || a_value < 0) {
				return;
			}
			const auto d = reinterpret_cast<std::uint8_t*>(c->data);
			switch (a_id) {
			case 0:
			case 1:
			case 2:
			case 3: d[a_id] = static_cast<std::uint8_t>(a_value > 1430 ? 143 : a_value / 10); break;
			case 4: d[4] = static_cast<std::uint8_t>(std::min(a_value, 255)); break;
			case 5: d[5] = static_cast<std::uint8_t>((d[5] & 63) | ((std::min(a_value, 3)) << 6)); break;
			case 6: d[5] = static_cast<std::uint8_t>((d[5] & 0xC0) | std::min(a_value, 63)); break;
			default: break;
			}
		}

		// Switches the sky to this climate now (until the game picks the area's climate again).
		void SetCurrentClimate(Static, RE::TESForm* a_climate)
		{
			const auto c = AsClimate(a_climate);
			const auto sky = RE::Sky::GetSingleton();
			if (c && sky) {
				sky->currentClimate = c;
			}
		}

		// ---- Weather ----------------------------------------------------------------------

		// Cloud layer textures: FO4 has 32 layers (0-31; JIP/FNV had 4).
		std::string GetWeatherTexture(Static, RE::TESWeather* a_weather, std::int32_t a_layer)
		{
			if (!a_weather || a_layer < 0 || a_layer > 31) {
				return {};
			}
			return Str(a_weather->cloudTexture[a_layer].textureName);
		}

		void SetWeatherTexture(Static, RE::TESWeather* a_weather, std::int32_t a_layer, std::string_view a_path)
		{
			if (a_weather && a_layer >= 0 && a_layer <= 31) {
				a_weather->cloudTexture[a_layer].textureName = a_path;
			}
		}

		// FO4 colour types 0-18 and times of day 0-7 (see PMMJIP.psc). Returned as RRRGGGBBB.
		std::int32_t GetWeatherRGBColor(Static, RE::TESWeather* a_weather, std::int32_t a_type, std::int32_t a_time)
		{
			if (!a_weather || a_type < 0 || a_type > 18 || a_time < 0 || a_time > 7) {
				return 0;
			}
			return ToDecRGB(a_weather->colorData[a_type][a_time]);
		}

		void SetWeatherRGBColor(Static, RE::TESWeather* a_weather, std::int32_t a_type, std::int32_t a_time, std::int32_t a_rgb)
		{
			if (!a_weather || a_type < 0 || a_type > 18 || a_time < 0 || a_time > 7 || a_rgb < 0 || a_rgb > 255255255) {
				return;
			}
			auto& c = a_weather->colorData[a_type][a_time];
			c = FromDecRGB(a_rgb, c);
		}

		// FO4 weathers hold an image space per time of day (FNV/JIP: image space modifiers).
		RE::TESForm* GetWeatherImageSpaceMod(Static, RE::TESWeather* a_weather, std::int32_t a_time)
		{
			return a_weather && a_time >= 0 && a_time <= 7 ? a_weather->imageSpace[a_time] : nullptr;
		}

		void SetWeatherImageSpaceMod(Static, RE::TESWeather* a_weather, std::int32_t a_time, RE::TESForm* a_imageSpace)
		{
			if (a_weather && a_time >= 0 && a_time <= 7 && (!a_imageSpace || AsImageSpace(a_imageSpace))) {
				a_weather->imageSpace[a_time] = AsImageSpace(a_imageSpace);
			}
		}

		// ---- Water ------------------------------------------------------------------------

		// JIP's drink effect: FO4's "consume" spell.
		RE::SpellItem* GetWaterFormEffect(Static, RE::TESForm* a_water)
		{
			const auto w = AsWater(a_water);
			return w ? w->consumeSpell : nullptr;
		}

		void SetWaterFormEffect(Static, RE::TESForm* a_water, RE::SpellItem* a_spell)
		{
			if (const auto w = AsWater(a_water)) {
				w->consumeSpell = a_spell;
			}
		}

		// FO4 addition: the spell applied on contact.
		RE::SpellItem* GetWaterContactEffect(Static, RE::TESForm* a_water)
		{
			const auto w = AsWater(a_water);
			return w ? w->contactSpell : nullptr;
		}

		RE::BGSSoundDescriptorForm* GetWaterSound(Static, RE::TESForm* a_water)
		{
			const auto w = AsWater(a_water);
			return w ? w->waterSound : nullptr;
		}

		void SetWaterSound(Static, RE::TESForm* a_water, RE::BGSSoundDescriptorForm* a_sound)
		{
			if (const auto w = AsWater(a_water)) {
				w->waterSound = a_sound;
			}
		}

		RE::TESTexture* WaterNoise(RE::TESWaterForm* a_w, std::int32_t a_layer)
		{
			switch (a_layer) {
			case 0: return &a_w->noiseTexture0;
			case 1: return &a_w->noiseTexture1;
			case 2: return &a_w->noiseTexture2;
			default: return nullptr;
			}
		}

		// FO4 water has 3 noise layers (0-2; JIP/FNV had one).
		std::string GetWaterNoiseTexture(Static, RE::TESForm* a_water, std::int32_t a_layer)
		{
			const auto w = AsWater(a_water);
			const auto t = w ? WaterNoise(w, a_layer) : nullptr;
			return t ? Str(t->textureName) : std::string{};
		}

		void SetWaterNoiseTexture(Static, RE::TESForm* a_water, std::string_view a_path, std::int32_t a_layer)
		{
			const auto w = AsWater(a_water);
			if (const auto t = w ? WaterNoise(w, a_layer) : nullptr) {
				t->textureName = a_path;
			}
		}

		// ---- Grass ------------------------------------------------------------------------

		std::string GetGrassModel(Static, RE::TESForm* a_grass)
		{
			const auto g = AsGrass(a_grass);
			return g ? Str(g->model) : std::string{};
		}

		void SetGrassModel(Static, RE::TESForm* a_grass, std::string_view a_path)
		{
			if (const auto g = AsGrass(a_grass)) {
				g->model = a_path;
			}
		}

		// JIP ids (same GRAS layout): 0 density, 1 min slope, 2 max slope, 3 units from water,
		// 4 water condition type, 5 position range, 6 height range, 7 colour range,
		// 8 wave period, 9 flags.
		float GetGrassTraitNumeric(Static, RE::TESForm* a_grass, std::int32_t a_id)
		{
			const auto g = AsGrass(a_grass);
			if (!g) {
				return 0.0f;
			}
			const auto& d = g->data;
			switch (a_id) {
			case 0: return static_cast<std::uint8_t>(d.density);
			case 1: return static_cast<std::uint8_t>(d.minSlopeDegrees);
			case 2: return static_cast<std::uint8_t>(d.maxSlopeDegrees);
			case 3: return d.distanceFromWaterLevel;
			case 4: return static_cast<float>(d.underwater.underlying());
			case 5: return d.positionRange;
			case 6: return d.heightRange;
			case 7: return d.colorRange;
			case 8: return d.wavePeriod;
			case 9: return static_cast<std::uint8_t>(d.flags);
			default: return 0.0f;
			}
		}

		void SetGrassTraitNumeric(Static, RE::TESForm* a_grass, std::int32_t a_id, float a_value)
		{
			const auto g = AsGrass(a_grass);
			if (!g) {
				return;
			}
			auto&      d = g->data;
			const auto b = static_cast<std::int8_t>(std::clamp(static_cast<int>(a_value), 0, 255));
			switch (a_id) {
			case 0: d.density = b; break;
			case 1: d.minSlopeDegrees = b; break;
			case 2: d.maxSlopeDegrees = b; break;
			case 3: d.distanceFromWaterLevel = static_cast<std::uint16_t>(std::clamp(static_cast<int>(a_value), 0, 65535)); break;
			case 4:
				if (a_value >= 0.0f && a_value <= 7.0f) {
					d.underwater = static_cast<RE::TESGrass::GRASS_WATER_STATE>(static_cast<int>(a_value));
				}
				break;
			case 5: d.positionRange = a_value; break;
			case 6: d.heightRange = a_value; break;
			case 7: d.colorRange = a_value; break;
			case 8: d.wavePeriod = a_value; break;
			case 9: d.flags = b; break;
			default: break;
			}
		}

		// ---- Land textures ----------------------------------------------------------------

		RE::BGSTextureSet* GetLandTextureTextureSet(Static, RE::TESForm* a_landTex)
		{
			const auto l = AsLandTexture(a_landTex);
			return l ? l->textureSet : nullptr;
		}

		void SetLandTextureTextureSet(Static, RE::TESForm* a_landTex, RE::BGSTextureSet* a_set)
		{
			if (const auto l = AsLandTexture(a_landTex); l && a_set) {
				l->textureSet = a_set;
			}
		}

		std::int32_t GetLandTextureNumGrasses(Static, RE::TESForm* a_landTex)
		{
			const auto l = AsLandTexture(a_landTex);
			if (!l) {
				return 0;
			}
			std::int32_t n = 0;
			for (const auto g : l->textureGrassList) {
				if (g) {
					++n;
				}
			}
			return n;
		}

		RE::TESForm* GetLandTextureNthGrass(Static, RE::TESForm* a_landTex, std::int32_t a_index)
		{
			const auto l = AsLandTexture(a_landTex);
			if (!l || a_index < 0) {
				return nullptr;
			}
			std::int32_t i = 0;
			for (const auto g : l->textureGrassList) {
				if (g && i++ == a_index) {
					return g;
				}
			}
			return nullptr;
		}

		// JIP ids: 1 friction, 2 restitution, 3 specular exponent (0-255). JIP's id 0 (havok
		// material type number) has no FO4 equivalent: FO4 uses a material type form.
		std::int32_t GetLandTextureTraitNumeric(Static, RE::TESForm* a_landTex, std::int32_t a_id)
		{
			const auto l = AsLandTexture(a_landTex);
			if (!l) {
				return 0;
			}
			switch (a_id) {
			case 1: return static_cast<std::uint8_t>(l->havokData.friction);
			case 2: return static_cast<std::uint8_t>(l->havokData.restitution);
			case 3: return static_cast<std::uint8_t>(l->specularExponent);
			default: return 0;
			}
		}

		void SetLandTextureTraitNumeric(Static, RE::TESForm* a_landTex, std::int32_t a_id, std::int32_t a_value)
		{
			const auto l = AsLandTexture(a_landTex);
			if (!l || a_value < 0 || a_value > 255) {
				return;
			}
			const auto v = static_cast<std::int8_t>(a_value);
			switch (a_id) {
			case 1: l->havokData.friction = v; break;
			case 2: l->havokData.restitution = v; break;
			case 3: l->specularExponent = v; break;
			default: break;
			}
		}

		// Adds a grass to the land texture's list if it isn't there (new terrain only).
		bool LandTextureAddGrass(Static, RE::TESForm* a_landTex, RE::TESForm* a_grass)
		{
			const auto l = AsLandTexture(a_landTex);
			const auto g = AsGrass(a_grass);
			if (!l || !g) {
				return false;
			}
			for (const auto e : l->textureGrassList) {
				if (e == g) {
					return false;
				}
			}
			l->textureGrassList.insert_after(l->textureGrassList.before_begin(), g);
			return true;
		}

		bool LandTextureRemoveGrass(Static, RE::TESForm* a_landTex, RE::TESForm* a_grass)
		{
			const auto l = AsLandTexture(a_landTex);
			const auto g = AsGrass(a_grass);
			if (!l || !g) {
				return false;
			}
			auto& list = l->textureGrassList;
			for (auto prev = list.before_begin(), it = list.begin(); it != list.end(); prev = it++) {
				if (*it == g) {
					list.erase_after(prev);
					return true;
				}
			}
			return false;
		}

		// ---- Activators -------------------------------------------------------------------

		RE::BGSSoundDescriptorForm* GetActivatorSoundLooping(Static, RE::TESObjectACTI* a_acti)
		{
			return a_acti ? a_acti->soundLoop : nullptr;
		}

		void SetActivatorSoundLooping(Static, RE::TESObjectACTI* a_acti, RE::BGSSoundDescriptorForm* a_sound)
		{
			if (a_acti) {
				a_acti->soundLoop = a_sound;
			}
		}

		RE::BGSSoundDescriptorForm* GetActivatorSoundActivate(Static, RE::TESObjectACTI* a_acti)
		{
			return a_acti ? a_acti->soundActivate : nullptr;
		}

		void SetActivatorSoundActivate(Static, RE::TESObjectACTI* a_acti, RE::BGSSoundDescriptorForm* a_sound)
		{
			if (a_acti) {
				a_acti->soundActivate = a_sound;
			}
		}

		RE::TESForm* GetActivatorWaterType(Static, RE::TESObjectACTI* a_acti)
		{
			return a_acti ? a_acti->waterForm : nullptr;
		}

		void SetActivatorWaterType(Static, RE::TESObjectACTI* a_acti, RE::TESForm* a_water)
		{
			if (a_acti && (!a_water || AsWater(a_water))) {
				a_acti->waterForm = AsWater(a_water);
			}
		}
	}

	void RegisterSky(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateSunTexture", GetClimateSunTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetClimateSunTexture", SetClimateSunTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateSunGlareTexture", GetClimateSunGlareTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetClimateSunGlareTexture", SetClimateSunGlareTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateNightSkyModel", GetClimateNightSkyModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetClimateNightSkyModel", SetClimateNightSkyModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetClimateTraitNumeric", GetClimateTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetClimateTraitNumeric", SetClimateTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCurrentClimate", SetCurrentClimate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeatherTexture", GetWeatherTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeatherTexture", SetWeatherTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeatherRGBColor", GetWeatherRGBColor);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeatherRGBColor", SetWeatherRGBColor);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeatherImageSpaceMod", GetWeatherImageSpaceMod);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeatherImageSpaceMod", SetWeatherImageSpaceMod);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWaterFormEffect", GetWaterFormEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWaterFormEffect", SetWaterFormEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWaterContactEffect", GetWaterContactEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWaterSound", GetWaterSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWaterSound", SetWaterSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWaterNoiseTexture", GetWaterNoiseTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWaterNoiseTexture", SetWaterNoiseTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetGrassModel", GetGrassModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetGrassModel", SetGrassModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetGrassTraitNumeric", GetGrassTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetGrassTraitNumeric", SetGrassTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLandTextureTextureSet", GetLandTextureTextureSet);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetLandTextureTextureSet", SetLandTextureTextureSet);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLandTextureNumGrasses", GetLandTextureNumGrasses);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLandTextureNthGrass", GetLandTextureNthGrass);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLandTextureTraitNumeric", GetLandTextureTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetLandTextureTraitNumeric", SetLandTextureTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "LandTextureAddGrass", LandTextureAddGrass);
		a_vm.BindNativeMethod(SCRIPT_NAME, "LandTextureRemoveGrass", LandTextureRemoveGrass);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActivatorSoundLooping", GetActivatorSoundLooping);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActivatorSoundLooping", SetActivatorSoundLooping);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActivatorSoundActivate", GetActivatorSoundActivate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActivatorSoundActivate", SetActivatorSoundActivate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActivatorWaterType", GetActivatorWaterType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActivatorWaterType", SetActivatorWaterType);
	}
}
