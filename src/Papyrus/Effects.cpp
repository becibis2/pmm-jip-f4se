// Active effects, base spell lists, enchantments, addictions, perk entries and decal data.
// Ports of JIP LN's jip_fn_actor.h, jip_fn_effect.h, jip_fn_perk.h, jip_fn_ingestible.h and
// jip_fn_texture_set.h.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		RE::TESNPC* Base(RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			if (a_base) {
				return a_base;
			}
			return a_actor ? a_actor->GetNPC() : nullptr;
		}

		// Calls a_fn for each effect on the actor that is running (not inactive, dispelled or
		// worn off).
		template <class F>
		void ForEachActiveEffect(RE::Actor* a_actor, F&& a_fn)
		{
			if (!a_actor) {
				return;
			}
			const auto list = a_actor->GetActiveEffectList();
			if (!list) {
				return;
			}
			using Fl = RE::ActiveEffect::Flags;
			for (const auto& ae : list->data) {
				if (!ae || ae->flags.any(Fl::kInactive, Fl::kDispelled, Fl::kWornOff)) {
					continue;
				}
				if (!a_fn(*ae)) {
					return;
				}
			}
		}

		bool ActorHasEffect(Static, RE::Actor* a_actor, RE::EffectSetting* a_effect)
		{
			bool found = false;
			if (a_effect) {
				ForEachActiveEffect(a_actor, [&](RE::ActiveEffect& a_ae) {
					found = a_ae.effect && a_ae.effect->effectSetting == a_effect;
					return !found;
				});
			}
			return found;
		}

		// Spells, potions and enchantments with an effect running on the actor, each once.
		// aiFilter bits (JIP): 1 enchantments, 2 spells, 4 potions/food; 0 or 7 = all.
		std::vector<RE::TESForm*> GetActiveEffects(Static, RE::Actor* a_actor, std::int32_t a_filter)
		{
			std::vector<RE::TESForm*> out;
			ForEachActiveEffect(a_actor, [&](RE::ActiveEffect& a_ae) {
				const auto item = a_ae.spell;
				if (!item) {
					return true;
				}
				const auto type = item->GetFormType();
				const bool want = a_filter == 0 ||
				                  ((a_filter & 1) && type == RE::ENUM_FORM_ID::kENCH) ||
				                  ((a_filter & 2) && type == RE::ENUM_FORM_ID::kSPEL) ||
				                  ((a_filter & 4) && type == RE::ENUM_FORM_ID::kALCH);
				if (want && std::ranges::find(out, item) == out.end()) {
					out.push_back(item);
				}
				return true;
			});
			return out;
		}

		// Base magic effects running on the actor, each once (PMM addition).
		std::vector<RE::EffectSetting*> GetActiveMagicEffects(Static, RE::Actor* a_actor)
		{
			std::vector<RE::EffectSetting*> out;
			ForEachActiveEffect(a_actor, [&](RE::ActiveEffect& a_ae) {
				const auto mgef = a_ae.effect ? a_ae.effect->effectSetting : nullptr;
				if (mgef && std::ranges::find(out, mgef) == out.end()) {
					out.push_back(mgef);
				}
				return true;
			});
			return out;
		}

		// JIP IsSpellTargetAlt: an effect from this spell/potion/enchantment is running on the
		// actor. akItem is any magic item, passed as Form.
		bool IsSpellTargetAlt(Static, RE::Actor* a_actor, RE::TESForm* a_item)
		{
			bool found = false;
			if (a_item) {
				ForEachActiveEffect(a_actor, [&](RE::ActiveEffect& a_ae) {
					found = a_ae.spell == a_item;
					return !found;
				});
			}
			return found;
		}

		// True if any item in the list is affecting the actor.
		bool IsSpellTargetList(Static, RE::Actor* a_actor, RE::BGSListForm* a_list)
		{
			bool found = false;
			if (a_list) {
				ForEachActiveEffect(a_actor, [&](RE::ActiveEffect& a_ae) {
					found = a_ae.spell && a_list->ContainsItem(a_ae.spell);
					return !found;
				});
			}
			return found;
		}

		// Adds afDelta to the actor's base value of akAV.
		void ModBaseActorValue(Static, RE::Actor* a_actor, RE::ActorValueInfo* a_av, float a_delta)
		{
			if (a_actor && a_av) {
				a_actor->ModBaseActorValue(*a_av, a_delta);
			}
		}

		// Adds a spell to the base record's spell list (if missing). Only works on bases that
		// already have a spell list. Returns whether the list changed.
		bool AddBaseEffectListEffect(Static, RE::SpellItem* a_spell, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return a_spell && base && base->spellData && base->spellData->AddSpells({ a_spell });
		}

		bool RemoveBaseEffectListEffect(Static, RE::SpellItem* a_spell, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return a_spell && base && base->spellData && base->spellData->RemoveSpells({ a_spell });
		}

		// Base actor value: of akBase's record when given, else the actor's base value.
		float GetBaseActorValueAlt(Static, RE::ActorValueInfo* a_av, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			if (!a_av) {
				return 0.0f;
			}
			if (a_base) {
				return a_base->GetActorValue(*a_av);
			}
			return a_actor ? a_actor->GetBaseActorValue(*a_av) : 0.0f;
		}

		// Perks on the base record with their ranks (JIP GetAllPerks also reads the player's
		// chosen perks; that list isn't mapped for FO4 yet, so the player gives an empty list).
		std::vector<RE::BGSPerk*> GetAllPerks(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			std::vector<RE::BGSPerk*> out;
			const auto base = Base(a_actor, a_base);
			if (!base || !base->perks) {
				return out;
			}
			for (std::uint32_t i = 0; i < base->perkCount; ++i) {
				if (const auto p = base->perks[i].perk) {
					out.push_back(p);
				}
			}
			return out;
		}

		std::int32_t GetPerkEntryCount(Static, RE::BGSPerk* a_perk)
		{
			return a_perk ? static_cast<std::int32_t>(a_perk->perkEntries.size()) : 0;
		}

		// Sets or clears (None) the enchantment on an armor or weapon base form.
		bool SetObjectEffect(Static, RE::TESForm* a_form, RE::EnchantmentItem* a_ench)
		{
			const auto ench = a_form ? a_form->As<RE::TESEnchantableForm>() : nullptr;
			if (!ench) {
				return false;
			}
			ench->SetBaseEnchanting(a_ench);
			return true;
		}

		// JIP's withdrawal effect: FO4's addiction spell. Potion = ingestible (ALCH).
		RE::SpellItem* GetAddictionEffect(Static, RE::AlchemyItem* a_item)
		{
			return a_item ? a_item->data.addictionItem : nullptr;
		}

		void SetAddictionEffect(Static, RE::AlchemyItem* a_item, RE::SpellItem* a_spell)
		{
			if (a_item) {
				a_item->data.addictionItem = a_spell;
			}
		}

		// Decal data (JIP ids, same layout in FO4): 0 min width, 1 max width, 2 min height,
		// 3 max height, 4 depth, 5 shininess, 6 parallax scale, 7 parallax passes,
		// 8 colour (RRRGGGBBB). 0 if the texture set has no decal data.
		float GetTextureSetTraitNumeric(Static, RE::BGSTextureSet* a_set, std::int32_t a_id)
		{
			if (!a_set || !a_set->decalData) {
				return 0.0f;
			}
			auto& d = a_set->decalData->data;
			switch (a_id) {
			case 0: return d.decalMinWidth;
			case 1: return d.decalMaxWidth;
			case 2: return d.decalMinHeight;
			case 3: return d.decalMaxHeight;
			case 4: return d.depth;
			case 5: return d.shininess;
			case 6: return d.parallaxScale;
			case 7: return static_cast<std::uint8_t>(d.parallaxPasses);
			case 8: return static_cast<float>((d.color & 0xFF) * 1000000 + ((d.color >> 8) & 0xFF) * 1000 + ((d.color >> 16) & 0xFF));
			default: return 0.0f;
			}
		}

		void SetTextureSetTraitNumeric(Static, RE::BGSTextureSet* a_set, std::int32_t a_id, float a_value)
		{
			if (!a_set || !a_set->decalData) {
				return;
			}
			auto& d = a_set->decalData->data;
			switch (a_id) {
			case 0: d.decalMinWidth = a_value; break;
			case 1: d.decalMaxWidth = a_value; break;
			case 2: d.decalMinHeight = a_value; break;
			case 3: d.decalMaxHeight = a_value; break;
			case 4: d.depth = a_value; break;
			case 5: d.shininess = a_value; break;
			case 6: d.parallaxScale = a_value; break;
			case 7: d.parallaxPasses = static_cast<std::int8_t>(std::clamp(static_cast<int>(a_value), 0, 255)); break;
			case 8:
				if (a_value >= 0.0f && a_value <= 255255255.0f) {
					const auto dec = static_cast<std::int32_t>(a_value);
					const auto r = std::min(dec / 1000000, 255), g = std::min((dec / 1000) % 1000, 255), b = std::min(dec % 1000, 255);
					d.color = (d.color & 0xFF000000u) | static_cast<std::uint32_t>(r) | (static_cast<std::uint32_t>(g) << 8) | (static_cast<std::uint32_t>(b) << 16);
				}
				break;
			default: break;
			}
		}
	}

	void RegisterEffects(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "ActorHasEffect", ActorHasEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActiveEffects", GetActiveEffects);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActiveMagicEffects", GetActiveMagicEffects);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsSpellTargetAlt", IsSpellTargetAlt);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsSpellTargetList", IsSpellTargetList);
		a_vm.BindNativeMethod(SCRIPT_NAME, "ModBaseActorValue", ModBaseActorValue);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AddBaseEffectListEffect", AddBaseEffectListEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RemoveBaseEffectListEffect", RemoveBaseEffectListEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBaseActorValueAlt", GetBaseActorValueAlt);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAllPerks", GetAllPerks);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPerkEntryCount", GetPerkEntryCount);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetObjectEffect", SetObjectEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAddictionEffect", GetAddictionEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetAddictionEffect", SetAddictionEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureSetTraitNumeric", GetTextureSetTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetTextureSetTraitNumeric", SetTextureSetTraitNumeric);
	}
}
