// Actor and actor-base data. Ports of JIP LN's jip_fn_actor.h / ln_fn_actor.h.
//
// JIP calls most of these on a reference with an optional base form argument. Papyrus has no
// implicit reference, so they take (Actor akActor, ActorBase akBase = None): the base wins when
// given, otherwise the actor's base is used. That's the same precedence as JIP.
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

		// JIP sums active value-modifying effects: aiDuration 1 = effects without a duration,
		// 2 = timed effects, 3 = both. FO4 already keeps these sums per actor value as the
		// Permanent and Temporary modifiers, so they're read directly. Bit 4 (PMM extension)
		// also adds the Damage modifier (negative when damaged).
		float GetActorValueModifier(Static, RE::Actor* a_actor, RE::ActorValueInfo* a_av, std::int32_t a_duration)
		{
			if (!a_actor || !a_av) {
				return 0.0f;
			}
			float sum = 0.0f;
			if (a_duration & 1) {
				sum += a_actor->GetModifier(RE::ACTOR_VALUE_MODIFIER::kPermanent, *a_av);
			}
			if (a_duration & 2) {
				sum += a_actor->GetModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, *a_av);
			}
			if (a_duration & 4) {
				sum += a_actor->GetModifier(RE::ACTOR_VALUE_MODIFIER::kDamage, *a_av);
			}
			return sum;
		}

		// Factions on the base record. JIP also folds in factions added at runtime to the
		// reference (ExtraFactionChanges); that part isn't ported yet.
		std::vector<RE::TESFaction*> GetFactions(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			std::vector<RE::TESFaction*> out;
			if (const auto base = Base(a_actor, a_base)) {
				for (const auto& fr : base->factions) {
					if (fr.faction && std::ranges::find(out, fr.faction) == out.end()) {
						out.push_back(fr.faction);
					}
				}
			}
			return out;
		}

		// Rank in the base record, or -1 if not a member (as in JIP).
		std::int32_t GetBaseFactionRank(Static, RE::TESFaction* a_faction, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!a_faction || !base) {
				return -1;
			}
			for (const auto& fr : base->factions) {
				if (fr.faction == a_faction) {
					return fr.rank;
				}
			}
			return -1;
		}

		RE::BGSVoiceType* GetActorVoiceType(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return base ? base->voiceType : nullptr;
		}

		void SetActorVoiceType(Static, RE::BGSVoiceType* a_voice, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (a_voice && base) {
				base->voiceType = a_voice;
			}
		}

		// With a base: the base record's style. With only an actor: the style the actor is
		// actually using (Actor::GetCombatStyle), as in JIP.
		RE::TESCombatStyle* GetCombatStyle(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			if (a_base) {
				return a_base->combatStyle;
			}
			return a_actor ? a_actor->GetCombatStyle() : nullptr;
		}

		RE::TESLevItem* GetDeathItem(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return base ? base->deathItem : nullptr;
		}

		// The base's template (NPC or leveled character), or None.
		RE::TESForm* GetActorTemplate(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return base ? base->baseTemplateForm : nullptr;
		}

		// JIP GetRaceVoice: default voice type for males (abFemale False) or females.
		RE::BGSVoiceType* GetRaceVoice(Static, RE::TESRace* a_race, bool a_female)
		{
			return a_race ? a_race->defaultVoiceType[a_female ? 1 : 0] : nullptr;
		}

		// JIP ids: 0 trait, 1 playable, 2 hidden.
		bool GetPerkFlag(Static, RE::BGSPerk* a_perk, std::int32_t a_flag)
		{
			if (!a_perk) {
				return false;
			}
			switch (a_flag) {
			case 0: return a_perk->data.trait;
			case 1: return a_perk->data.playable;
			case 2: return a_perk->data.hidden;
			default: return false;
			}
		}

		// Minimum character level (JIP GetPerkLevel).
		std::int32_t GetPerkLevel(Static, RE::BGSPerk* a_perk)
		{
			return a_perk ? a_perk->data.level : 0;
		}

		// FO4 addition: number of ranks.
		std::int32_t GetPerkNumRanks(Static, RE::BGSPerk* a_perk)
		{
			return a_perk ? a_perk->data.numRanks : 0;
		}

		std::string GetIdleAnimPath(Static, RE::TESIdleForm* a_idle)
		{
			return a_idle && !a_idle->animFileName.empty() ? std::string(a_idle->animFileName.c_str()) : std::string{};
		}

		// The leveled character list an actor was spawned from, or None (JIP reads the
		// leveled-creature extra data's base and returns its template if it is a list).
		RE::TESForm* GetActorLeveledList(Static, RE::Actor* a_actor)
		{
			if (!a_actor || !a_actor->extraList) {
				return nullptr;
			}
			const auto x = a_actor->extraList->GetByType<RE::ExtraLeveledCreature>();
			const auto base = x ? x->originalBase : nullptr;
			const auto tpl = base ? base->baseTemplateForm : nullptr;
			return tpl && tpl->GetFormType() == RE::ENUM_FORM_ID::kLVLN ? tpl : nullptr;
		}

		// Bit index 0-31 of the MGEF flags. FO4 bit meanings differ from FNV (0 hostile,
		// 1 recover, 2 detrimental, 3 snap to navmesh, ...: see the Creation Kit).
		bool GetBaseEffectFlag(Static, RE::EffectSetting* a_effect, std::int32_t a_flag)
		{
			return a_effect && a_flag >= 0 && a_flag <= 31 && (a_effect->data.flags.underlying() & (1u << a_flag)) != 0;
		}

		void SetBaseEffectFlag(Static, RE::EffectSetting* a_effect, std::int32_t a_flag, bool a_value)
		{
			if (!a_effect || a_flag < 0 || a_flag > 31) {
				return;
			}
			using F = RE::EffectSetting::EffectSettingData::Flag;
			const auto bit = static_cast<F>(1u << a_flag);
			a_value ? a_effect->data.flags.set(bit) : a_effect->data.flags.reset(bit);
		}
	}

	void RegisterActors(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorValueModifier", GetActorValueModifier);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFactions", GetFactions);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBaseFactionRank", GetBaseFactionRank);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorVoiceType", GetActorVoiceType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActorVoiceType", SetActorVoiceType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCombatStyle", GetCombatStyle);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetDeathItem", GetDeathItem);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorTemplate", GetActorTemplate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetRaceVoice", GetRaceVoice);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPerkFlag", GetPerkFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPerkLevel", GetPerkLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPerkNumRanks", GetPerkNumRanks);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetIdleAnimPath", GetIdleAnimPath);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorLeveledList", GetActorLeveledList);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBaseEffectFlag", GetBaseEffectFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetBaseEffectFlag", SetBaseEffectFlag);
	}
}
