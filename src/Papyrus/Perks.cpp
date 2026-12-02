// Perk entries. Ports of JIP LN's GetNthPerkEntry* / SetNthPerkEntry*.
//
// CommonLibF4 doesn't define these classes. The layouts were read from the constructors and
// record loaders in Fallout4.exe 1.11.240 (see MODLOG.md). Each entry's class is checked by its
// vtable before any field is touched.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		struct QuestEntry  // BGSQuestPerkEntry
		{
			void*         vtbl;      // 00
			std::uint64_t header;    // 08
			RE::TESQuest* quest;     // 10
			std::uint16_t stage;     // 18
		};
		static_assert(offsetof(QuestEntry, stage) == 0x18);

		struct AbilityEntry  // BGSAbilityPerkEntry
		{
			void*          vtbl;     // 00
			std::uint64_t  header;   // 08
			RE::SpellItem* ability;  // 10
		};
		static_assert(offsetof(AbilityEntry, ability) == 0x10);

		struct FunctionData  // BGSEntryPointFunctionData and children
		{
			void*         vtbl;    // 00
			std::uint64_t unk08;   // 08
			std::uint64_t unk10;   // 10
			union
			{
				float                   values[2];  // 18 - one or two values
				RE::TESForm*            form;       // 18 - leveled list or spell
			};
		};
		static_assert(offsetof(FunctionData, values) == 0x18);

		struct PointEntry  // BGSEntryPointPerkEntry
		{
			void*         vtbl;        // 00
			std::uint64_t header;      // 08
			std::uint8_t  entryPoint;  // 10
			std::uint8_t  function;    // 11
			std::uint8_t  numTabs;     // 12
			FunctionData* data;        // 18
		};
		static_assert(offsetof(PointEntry, data) == 0x18);

		template <class V>
		bool Is(const void* a_object, const V& a_vtable)
		{
			return a_object && *static_cast<const std::uintptr_t*>(a_object) == a_vtable[0].address();
		}

		void* Entry(RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			if (!a_perk || a_index < 0 || static_cast<std::uint32_t>(a_index) >= a_perk->perkEntries.size()) {
				return nullptr;
			}
			return a_perk->perkEntries[static_cast<std::uint32_t>(a_index)];
		}

		PointEntry* AsPoint(void* e) { return Is(e, RE::VTABLE::BGSEntryPointPerkEntry) ? static_cast<PointEntry*>(e) : nullptr; }
		QuestEntry* AsQuest(void* e) { return Is(e, RE::VTABLE::BGSQuestPerkEntry) ? static_cast<QuestEntry*>(e) : nullptr; }
		AbilityEntry* AsAbility(void* e) { return Is(e, RE::VTABLE::BGSAbilityPerkEntry) ? static_cast<AbilityEntry*>(e) : nullptr; }

		// Pointer to value 1 or 2 (a_n 0 or 1) of an entry point, or null.
		float* Value(void* a_entry, std::size_t a_n)
		{
			const auto p = AsPoint(a_entry);
			const auto d = p ? p->data : nullptr;
			if (Is(d, RE::VTABLE::BGSEntryPointFunctionDataTwoValue) || (a_n == 0 && Is(d, RE::VTABLE::BGSEntryPointFunctionDataOneValue))) {
				return &d->values[a_n];
			}
			return nullptr;
		}

		// 0 none/other, 1 one value, 2 two values, 3 leveled list, 4 activate choice, 5 ability,
		// 6 quest (JIP ids), 7 spell (FO4).
		std::int32_t GetNthPerkEntryType(Static, RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			const auto e = Entry(a_perk, a_index);
			if (AsQuest(e)) {
				return 6;
			}
			if (AsAbility(e)) {
				return 5;
			}
			const auto p = AsPoint(e);
			const auto d = p ? p->data : nullptr;
			if (Is(d, RE::VTABLE::BGSEntryPointFunctionDataOneValue)) {
				return 1;
			}
			if (Is(d, RE::VTABLE::BGSEntryPointFunctionDataTwoValue)) {
				return 2;
			}
			if (Is(d, RE::VTABLE::BGSEntryPointFunctionDataLeveledList)) {
				return 3;
			}
			if (Is(d, RE::VTABLE::BGSEntryPointFunctionDataActivateChoice)) {
				return 4;
			}
			return Is(d, RE::VTABLE::BGSEntryPointFunctionDataSpellItem) ? 7 : 0;
		}

		// The entry point id (FO4 numbering), or -1.
		std::int32_t GetNthPerkEntryFunction(Static, RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			const auto p = AsPoint(Entry(a_perk, a_index));
			return p ? p->entryPoint : -1;
		}

		RE::TESForm* GetNthPerkEntryForm(Static, RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			const auto e = Entry(a_perk, a_index);
			if (const auto q = AsQuest(e)) {
				return q->quest;
			}
			if (const auto a = AsAbility(e)) {
				return a->ability;
			}
			const auto p = AsPoint(e);
			const auto d = p ? p->data : nullptr;
			return Is(d, RE::VTABLE::BGSEntryPointFunctionDataLeveledList) || Is(d, RE::VTABLE::BGSEntryPointFunctionDataSpellItem) ? d->form : nullptr;
		}

		// Quest and ability entries only, as in JIP.
		bool SetNthPerkEntryForm(Static, RE::BGSPerk* a_perk, std::int32_t a_index, RE::TESForm* a_form)
		{
			const auto e = Entry(a_perk, a_index);
			if (!a_form) {
				return false;
			}
			if (const auto q = AsQuest(e); q && a_form->GetFormType() == RE::ENUM_FORM_ID::kQUST) {
				q->quest = static_cast<RE::TESQuest*>(a_form);
				return true;
			}
			if (const auto a = AsAbility(e); a && a_form->GetFormType() == RE::ENUM_FORM_ID::kSPEL) {
				a->ability = static_cast<RE::SpellItem*>(a_form);
				return true;
			}
			return false;
		}

		// First value, or a quest entry's stage. -1 if there is none.
		float GetNthPerkEntryValue1(Static, RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			const auto e = Entry(a_perk, a_index);
			if (const auto q = AsQuest(e)) {
				return static_cast<float>(q->stage);
			}
			const auto v = Value(e, 0);
			return v ? *v : -1.0f;
		}

		bool SetNthPerkEntryValue1(Static, RE::BGSPerk* a_perk, std::int32_t a_index, float a_value)
		{
			const auto e = Entry(a_perk, a_index);
			if (const auto q = AsQuest(e)) {
				q->stage = static_cast<std::uint16_t>(std::clamp(a_value, 0.0f, 65535.0f));
				return true;
			}
			const auto v = Value(e, 0);
			if (v) {
				*v = a_value;
			}
			return v != nullptr;
		}

		float GetNthPerkEntryValue2(Static, RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			const auto v = Value(Entry(a_perk, a_index), 1);
			return v ? *v : -1.0f;
		}

		bool SetNthPerkEntryValue2(Static, RE::BGSPerk* a_perk, std::int32_t a_index, float a_value)
		{
			const auto v = Value(Entry(a_perk, a_index), 1);
			if (v) {
				*v = a_value;
			}
			return v != nullptr;
		}

		// Button label of an activate-choice entry.
		std::string GetNthPerkEntryString(Static, RE::BGSPerk* a_perk, std::int32_t a_index)
		{
			const auto p = AsPoint(Entry(a_perk, a_index));
			const auto d = p ? p->data : nullptr;
			if (!Is(d, RE::VTABLE::BGSEntryPointFunctionDataActivateChoice)) {
				return {};
			}
			std::string_view text = *reinterpret_cast<const RE::BGSLocalizedString*>(reinterpret_cast<std::uintptr_t>(d) + 0x18);
			// Unresolved localized strings look like "<ID=00012345>text"; drop the tag.
			if (text.starts_with("<ID=")) {
				if (const auto end = text.find('>'); end != std::string_view::npos) {
					text.remove_prefix(end + 1);
				}
			}
			return std::string(text);
		}
	}

	void RegisterPerks(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthPerkEntryType", GetNthPerkEntryType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthPerkEntryFunction", GetNthPerkEntryFunction);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthPerkEntryForm", GetNthPerkEntryForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthPerkEntryForm", SetNthPerkEntryForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthPerkEntryValue1", GetNthPerkEntryValue1);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthPerkEntryValue1", SetNthPerkEntryValue1);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthPerkEntryValue2", GetNthPerkEntryValue2);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthPerkEntryValue2", SetNthPerkEntryValue2);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthPerkEntryString", GetNthPerkEntryString);
	}
}
