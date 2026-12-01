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
	}
}
