// Actor-base data setters, combat styles, packages, processing levels, spell lists and magic
// item effects. Ports of JIP LN's jip_fn_actor.h, ln_fn_actor.h, jip_fn_combat_style.h,
// jip_fn_package.h, jip_fn_effect.h, jip_fn_perk.h, jip_fn_race.h and jip_fn_idle.h.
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

		RE::MagicItem* AsMagicItem(RE::TESForm* a_form) { return a_form ? a_form->As<RE::MagicItem>() : nullptr; }

		RE::EffectItem* NthEffect(RE::TESForm* a_item, std::int32_t a_index)
		{
			const auto item = AsMagicItem(a_item);
			if (!item || a_index < 0 || static_cast<std::uint32_t>(a_index) >= item->listOfEffects.size()) {
				return nullptr;
			}
			return item->listOfEffects[a_index];
		}

		// ---- Actor base setters -----------------------------------------------------------

		void SetRaceVoice(Static, RE::TESRace* a_race, RE::BGSVoiceType* a_voice, bool a_female)
		{
			if (a_race) {
				a_race->defaultVoiceType[a_female ? 1 : 0] = a_voice;
			}
		}

		// None clears the death item.
		void SetDeathItem(Static, RE::TESLevItem* a_item, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			if (const auto base = Base(a_actor, a_base)) {
				base->deathItem = a_item;
			}
		}

		// As JIP: sets the rank on the base record, adding the faction if it's missing.
		// A rank of -1 (or less) removes the faction from the base record.
		void SetBaseFactionRank(Static, RE::TESFaction* a_faction, std::int32_t a_rank, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!a_faction || !base) {
				return;
			}
			auto& list = base->factions;
			for (auto it = list.begin(); it != list.end(); ++it) {
				if (it->faction == a_faction) {
					if (a_rank < 0) {
						list.erase(it);
					} else {
						it->rank = static_cast<std::int8_t>(std::min(a_rank, 127));
					}
					return;
				}
			}
			if (a_rank >= 0) {
				RE::FACTION_RANK fr{};
				fr.faction = a_faction;
				fr.rank = static_cast<std::int8_t>(std::min(a_rank, 127));
				list.push_back(fr);
			}
		}

		// JIP GetActorTemplateFlag: aiFlagMask against the "use template" flags
		// (1 traits, 2 stats, 4 factions, 8 spells, 16 AI data, 32 AI packages, 128 base data,
		// 256 inventory, 512 script, 1024 def pack list, 2048 attack data, 4096 keywords).
		bool GetActorTemplateFlag(Static, std::int32_t a_mask, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return base && (base->actorData.templateUseFlags.underlying() & static_cast<std::uint16_t>(a_mask)) != 0;
		}

		void SetActorTemplateFlag(Static, std::int32_t a_mask, bool a_value, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!base) {
				return;
			}
			using F = RE::ACTOR_BASE_DATA::TEMPLATE_USE_FLAG;
			for (std::uint32_t bit = 0; bit < 16; ++bit) {
				if (a_mask & (1 << bit)) {
					const auto f = static_cast<F>(1u << bit);
					a_value ? base->actorData.templateUseFlags.set(f) : base->actorData.templateUseFlags.reset(f);
				}
			}
		}

		// JIP LNSetActorTemplate: NPC or leveled character, or None to clear.
		void SetActorTemplate(Static, RE::TESForm* a_template, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!base) {
				return;
			}
			if (!a_template || a_template->GetFormType() == RE::ENUM_FORM_ID::kNPC_ || a_template->GetFormType() == RE::ENUM_FORM_ID::kLVLN) {
				base->baseTemplateForm = a_template;
			}
		}

		// JIP ids: 0 level (a multiplier when "PC level mult" is set: level / 1000), 1 calc
		// min level, 2 calc max level.
		float GetActorLevelingData(Static, std::int32_t a_id, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!base) {
				return 0.0f;
			}
			const auto& d = base->actorData;
			switch (a_id) {
			case 0: return base->HasPCLevelMult() ? d.level * 0.001f : static_cast<float>(d.level);
			case 1: return static_cast<float>(d.calcLevelMin);
			case 2: return static_cast<float>(d.calcLevelMax);
			default: return 0.0f;
			}
		}

		void SetActorLevelingData(Static, std::int32_t a_id, float a_value, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!base || a_value < 0.0f) {
				return;
			}
			auto& d = base->actorData;
			switch (a_id) {
			case 0: d.level = static_cast<std::uint16_t>(base->HasPCLevelMult() ? a_value * 1000.0f : a_value); break;
			case 1: d.calcLevelMin = static_cast<std::uint16_t>(a_value); break;
			case 2: d.calcLevelMax = static_cast<std::uint16_t>(a_value); break;
			default: break;
			}
		}

		// ---- Perks and idles --------------------------------------------------------------

		void SetPerkFlag(Static, RE::BGSPerk* a_perk, std::int32_t a_flag, bool a_value)
		{
			if (!a_perk) {
				return;
			}
			switch (a_flag) {
			case 0: a_perk->data.trait = a_value; break;
			case 1: a_perk->data.playable = a_value; break;
			case 2: a_perk->data.hidden = a_value; break;
			default: break;
			}
		}

		void SetPerkLevel(Static, RE::BGSPerk* a_perk, std::int32_t a_level)
		{
			if (a_perk && a_level >= 0 && a_level <= 127) {
				a_perk->data.level = static_cast<std::int8_t>(a_level);
			}
		}

		void SetIdleAnimPath(Static, RE::TESIdleForm* a_idle, std::string_view a_path)
		{
			if (a_idle) {
				a_idle->animFileName = a_path;
			}
		}

		// abMax False = minimum loop count, True = maximum.
		std::int32_t GetIdleLoopTimes(Static, RE::TESIdleForm* a_idle, bool a_max)
		{
			return a_idle ? static_cast<std::uint8_t>(a_max ? a_idle->data.loopMax : a_idle->data.loopMin) : 0;
		}

		void SetIdleLoopTimes(Static, RE::TESIdleForm* a_idle, std::int32_t a_times, bool a_max)
		{
			if (!a_idle || a_times < 0 || a_times > 255) {
				return;
			}
			(a_max ? a_idle->data.loopMax : a_idle->data.loopMin) = static_cast<std::int8_t>(a_times);
		}

		// Skeleton model of the actor's race for its sex (JIP: GetActorModel(base)).
		std::string GetSkeletonModel(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			const auto race = base ? base->GetFormRace() : nullptr;
			if (!race) {
				return {};
			}
			const auto& model = race->skeletonModel[base->IsFemale() ? 1 : 0].model;
			return model.empty() ? std::string{} : std::string(model.c_str());
		}

		// ---- Combat styles ----------------------------------------------------------------

		// Bit index 0-15 of the CSTY flags. FO4: 0 dueling, 1 flanking, 2 allow dual wielding,
		// 3 charging, 4 allow melee retarget.
		bool GetCombatStyleFlag(Static, RE::TESCombatStyle* a_style, std::int32_t a_flag)
		{
			return a_style && a_flag >= 0 && a_flag <= 15 && (std::to_underlying(a_style->flags) & (1u << a_flag)) != 0;
		}

		void SetCombatStyleFlag(Static, RE::TESCombatStyle* a_style, std::int32_t a_flag, bool a_value)
		{
			if (!a_style || a_flag < 0 || a_flag > 15) {
				return;
			}
			auto v = std::to_underlying(a_style->flags);
			v = a_value ? (v | (1u << a_flag)) : (v & ~(1u << a_flag));
			a_style->flags = static_cast<RE::TESCombatStyle::FLAG>(v);
		}

		// FO4's combat style values, numbered in record order (JIP's FNV ids don't apply; the
		// layout is different). See PMMJIP.psc for the table.
		float* CombatTrait(RE::TESCombatStyle* a_style, std::int32_t a_id)
		{
			if (!a_style || a_id < 0) {
				return nullptr;
			}
			auto& g = a_style->generalData;
			auto& m = a_style->meleeData;
			auto& c = a_style->closeRangeData;
			auto& l = a_style->longRangeData;
			auto& f = a_style->flightData;
			float* table[] = {
				&g.offensiveMult, &g.defensiveMult, &g.groupOffensiveMult, &g.meleeScoreMult, &g.magicScoreMult,
				&g.rangedScoreMult, &g.shoutScoreMult, &g.unarmedScoreMult, &g.staffScoreMult, &g.avoidThreatChance,
				&g.dodgeThreatChance, &g.evadeThreatChance,                                                     // 0-11
				&m.attackIncapacitatedMult, &m.powerAttackIncapacitatedMult, &m.powerAttackBlockingMult, &m.bashMult,
				&m.bashRecoiledMult, &m.bashAttackMult, &m.bashPowerAttackMult, &m.specialAttackMult,
				&m.blockWhenIncapacitatedMult, &m.attackWhenIncapacitatedMult,                                  // 12-21
				&a_style->rangedData.accuracyMult,                                                               // 22
				&c.circleMult, &c.fallbackMult, &c.flankDistanceMult, &c.stalkTimeMult, &c.chargeDistanceMult,
				&c.flipThrowProbability, &c.sprintChargeProbability, &c.sideswipeProbability, &c.disengageProbability,
				&c.flankVarianceMult,                                                                            // 23-32
				&l.strafeMult, &l.adjustRangeMult, &l.crouchMult, &l.waitMult, &l.rangeMult,                     // 33-37
				&a_style->coverData.coverSearchDistanceMult,                                                     // 38
				&f.hoverChance, &f.diveBombChance, &f.groundAttackChance, &f.hoverTimeMult, &f.groundAttackTimeMult,
				&f.perchAttackChance, &f.perchAttackTimeMult, &f.flyingAttackChance,                             // 39-46
			};
			return a_id < static_cast<std::int32_t>(std::size(table)) ? table[a_id] : nullptr;
		}

		float GetCombatStyleTraitNumeric(Static, RE::TESCombatStyle* a_style, std::int32_t a_id)
		{
			if (a_style && a_id == 47) {
				return static_cast<float>(a_style->closeRangeData.throwMaxTargets);
			}
			const auto p = CombatTrait(a_style, a_id);
			return p ? *p : 0.0f;
		}

		void SetCombatStyleTraitNumeric(Static, RE::TESCombatStyle* a_style, std::int32_t a_id, float a_value)
		{
			if (a_style && a_id == 47) {
				a_style->closeRangeData.throwMaxTargets = static_cast<std::uint32_t>(std::max(0.0f, a_value));
			} else if (const auto p = CombatTrait(a_style, a_id)) {
				*p = a_value;
			}
		}

		// ---- Packages ---------------------------------------------------------------------

		bool GetPackageFlag(Static, RE::TESPackage* a_package, std::int32_t a_flag)
		{
			return a_package && a_flag >= 0 && a_flag <= 31 && (a_package->data.packFlags & (1u << a_flag)) != 0;
		}

		void SetPackageFlag(Static, RE::TESPackage* a_package, std::int32_t a_flag, bool a_value)
		{
			if (!a_package || a_flag < 0 || a_flag > 31) {
				return;
			}
			const auto bit = 1u << a_flag;
			a_package->data.packFlags = a_value ? (a_package->data.packFlags | bit) : (a_package->data.packFlags & ~bit);
		}

		// ---- Runtime actor state ----------------------------------------------------------

		// Who killed the actor; None if alive or unknown (as in JIP).
		RE::Actor* GetKiller(Static, RE::Actor* a_actor)
		{
			if (!a_actor || !a_actor->IsDead(false)) {
				return nullptr;
			}
			return a_actor->myKiller.get().get();
		}

		// 0 high, 1 middle high, 2 middle low, 3 low; -1 if the actor has no AI process.
		std::int32_t GetActorProcessingLevel(Static, RE::Actor* a_actor)
		{
			return a_actor && a_actor->currentProcess ? a_actor->currentProcess->processLevel : -1;
		}

		std::vector<RE::Actor*> GetActorsByProcessingLevel(Static, std::int32_t a_level)
		{
			std::vector<RE::Actor*> out;
			const auto lists = RE::ProcessLists::GetSingleton();
			if (!lists || a_level < 0 || a_level > 3) {
				return out;
			}
			const RE::BSTArray<RE::ActorHandle>* arrays[] = {
				&lists->highActorHandles, &lists->middleHighActorHandles, &lists->middleLowActorHandles, &lists->lowActorHandles
			};
			for (const auto& h : *arrays[a_level]) {
				if (const auto a = h.get()) {
					out.push_back(a.get());
				}
			}
			return out;
		}

		// True if the actor's base record is in any faction in the list (runtime faction
		// changes aren't read yet; see GetFactions).
		bool GetInFactionList(Static, RE::Actor* a_actor, RE::BGSListForm* a_list)
		{
			const auto base = a_actor ? a_actor->GetNPC() : nullptr;
			if (!base || !a_list) {
				return false;
			}
			for (const auto& fr : base->factions) {
				if (fr.faction && a_list->ContainsItem(fr.faction)) {
					return true;
				}
			}
			return false;
		}

		// Speed in units per second ("" = total), or one axis: "X", "Y" or "Z".
		float GetActorVelocity(Static, RE::Actor* a_actor, std::string_view a_axis)
		{
			if (!a_actor) {
				return 0.0f;
			}
			RE::NiPoint3 v{};
			a_actor->GetLinearVelocity(v);
			if (a_axis.empty()) {
				return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
			}
			switch (a_axis[0] | 0x20) {
			case 'x': return v.x;
			case 'y': return v.y;
			case 'z': return v.z;
			default: return 0.0f;
			}
		}

		// FO4 actor values are forms: returns the ActorValue whose editor ID matches, or None.
		RE::ActorValueInfo* StringToActorValue(Static, std::string_view a_name)
		{
			if (a_name.empty()) {
				return nullptr;
			}
			return RE::TESForm::GetFormByEditorID<RE::ActorValueInfo>(RE::BSFixedString(a_name));
		}

		// ---- Spell lists and magic item effects ------------------------------------------

		// Spells on the base record's spell list (JIP GetNumActorEffects / GetNthActorEffect).
		std::int32_t GetNumActorEffects(Static, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			return base && base->spellData ? static_cast<std::int32_t>(base->spellData->numSpells) : 0;
		}

		RE::SpellItem* GetNthActorEffect(Static, std::int32_t a_index, RE::Actor* a_actor, RE::TESNPC* a_base)
		{
			const auto base = Base(a_actor, a_base);
			if (!base || !base->spellData || a_index < 0 || static_cast<std::uint32_t>(a_index) >= base->spellData->numSpells) {
				return nullptr;
			}
			return base->spellData->spells[a_index];
		}

		RE::EffectSetting* GetNthEffectBase(Static, RE::TESForm* a_item, std::int32_t a_index)
		{
			const auto e = NthEffect(a_item, a_index);
			return e ? e->effectSetting : nullptr;
		}

		void SetNthEffectBase(Static, RE::TESForm* a_item, std::int32_t a_index, RE::EffectSetting* a_effect)
		{
			if (const auto e = NthEffect(a_item, a_index); e && a_effect) {
				e->effectSetting = a_effect;
			}
		}

		// JIP ids: 0 magnitude, 1 area, 2 duration.
		float GetNthEffectTraitNumeric(Static, RE::TESForm* a_item, std::int32_t a_index, std::int32_t a_trait)
		{
			const auto e = NthEffect(a_item, a_index);
			if (!e) {
				return 0.0f;
			}
			switch (a_trait) {
			case 0: return e->data.magnitude;
			case 1: return static_cast<float>(e->data.area);
			case 2: return static_cast<float>(e->data.duration);
			default: return 0.0f;
			}
		}

		// Affects effects applied afterwards (JIP also refreshes active ones).
		void SetNthEffectTraitNumeric(Static, RE::TESForm* a_item, std::int32_t a_index, std::int32_t a_trait, float a_value)
		{
			const auto e = NthEffect(a_item, a_index);
			if (!e) {
				return;
			}
			switch (a_trait) {
			case 0: e->data.magnitude = a_value; break;
			case 1: e->data.area = static_cast<std::int32_t>(a_value); break;
			case 2: e->data.duration = static_cast<std::int32_t>(a_value); break;
			default: break;
			}
		}
	}

	void RegisterAI(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetRaceVoice", SetRaceVoice);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetDeathItem", SetDeathItem);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetBaseFactionRank", SetBaseFactionRank);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorTemplateFlag", GetActorTemplateFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActorTemplateFlag", SetActorTemplateFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActorTemplate", SetActorTemplate);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorLevelingData", GetActorLevelingData);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetActorLevelingData", SetActorLevelingData);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetPerkFlag", SetPerkFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetPerkLevel", SetPerkLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetIdleAnimPath", SetIdleAnimPath);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetIdleLoopTimes", GetIdleLoopTimes);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetIdleLoopTimes", SetIdleLoopTimes);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetSkeletonModel", GetSkeletonModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCombatStyleFlag", GetCombatStyleFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCombatStyleFlag", SetCombatStyleFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCombatStyleTraitNumeric", GetCombatStyleTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetCombatStyleTraitNumeric", SetCombatStyleTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPackageFlag", GetPackageFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetPackageFlag", SetPackageFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetKiller", GetKiller);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorProcessingLevel", GetActorProcessingLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorsByProcessingLevel", GetActorsByProcessingLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetInFactionList", GetInFactionList);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetActorVelocity", GetActorVelocity);
		a_vm.BindNativeMethod(SCRIPT_NAME, "StringToActorValue", StringToActorValue);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNumActorEffects", GetNumActorEffects);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthActorEffect", GetNthActorEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthEffectBase", GetNthEffectBase);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthEffectBase", SetNthEffectBase);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthEffectTraitNumeric", GetNthEffectTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthEffectTraitNumeric", SetNthEffectTraitNumeric);
	}
}
