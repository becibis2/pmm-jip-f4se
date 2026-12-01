// Quests, objectives and message forms. Ports of JIP LN's jip_fn_quest.h and the message
// parts of jip_fn_ui.h.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		RE::BGSQuestObjective* FindObjective(RE::TESQuest* a_quest, std::int32_t a_index)
		{
			if (!a_quest) {
				return nullptr;
			}
			for (const auto obj : a_quest->objectives) {
				if (obj && obj->index == a_index) {
					return obj;
				}
			}
			return nullptr;
		}

		// FO4 quest flags are 16 bits (JIP/FNV had 8): 0 start game enabled, 2 allow repeated
		// stages, 3 run once... ids 0-15.
		bool GetQuestFlag(Static, RE::TESQuest* a_quest, std::int32_t a_flag)
		{
			return a_quest && a_flag >= 0 && a_flag <= 15 && (a_quest->data.flags & (1u << a_flag)) != 0;
		}

		void SetQuestFlag(Static, RE::TESQuest* a_quest, std::int32_t a_flag, bool a_value)
		{
			if (!a_quest || a_flag < 0 || a_flag > 15) {
				return;
			}
			const auto bit = static_cast<std::uint16_t>(1u << a_flag);
			a_quest->data.flags = a_value ? (a_quest->data.flags | bit) : (a_quest->data.flags & ~bit);
		}

		// Indices of displayed objectives that are still open, or with abCompleted those that
		// are completed and displayed. Same state test as JIP ((state & 3) == 1 or 3).
		std::vector<std::int32_t> GetQuestObjectives(Static, RE::TESQuest* a_quest, bool a_completed)
		{
			std::vector<std::int32_t> out;
			if (!a_quest) {
				return out;
			}
			const auto want = std::to_underlying(a_completed ? RE::QUEST_OBJECTIVE_STATE::kCompletedDisplayed : RE::QUEST_OBJECTIVE_STATE::kDisplayed);
			for (const auto obj : a_quest->objectives) {
				if (obj && (obj->state & 3) == want) {
					out.push_back(obj->index);
				}
			}
			return out;
		}

		std::string GetObjectiveText(Static, RE::TESQuest* a_quest, std::int32_t a_index)
		{
			const auto obj = FindObjective(a_quest, a_index);
			if (!obj) {
				return {};
			}
			std::string_view text = obj->displayText;
			// Unresolved localized strings look like "<ID=00012345>text"; drop the tag.
			if (text.starts_with("<ID=")) {
				if (const auto end = text.find('>'); end != std::string_view::npos) {
					text.remove_prefix(end + 1);
				}
			}
			return std::string(text);
		}

		// Takes effect the next time the objective is shown. Plain text only (no JIP format
		// specifiers: build the string in Papyrus first).
		bool SetObjectiveText(Static, RE::TESQuest* a_quest, std::int32_t a_index, std::string_view a_text)
		{
			const auto obj = FindObjective(a_quest, a_index);
			if (!obj) {
				return false;
			}
			obj->displayText = a_text;
			return true;
		}

		// Bit 0 = message box, bit 1 = initial delay (same meaning as FNV).
		std::int32_t GetMessageFlags(Static, RE::BGSMessage* a_message)
		{
			return a_message ? static_cast<std::int32_t>(a_message->flags) : 0;
		}

		// Only 0-3 are accepted, as in JIP.
		void SetMessageFlags(Static, RE::BGSMessage* a_message, std::int32_t a_flags)
		{
			if (a_message && a_flags >= 0 && a_flags <= 3) {
				a_message->flags = static_cast<std::uint32_t>(a_flags);
			}
		}

		std::int32_t GetMessageDisplayTime(Static, RE::BGSMessage* a_message)
		{
			return a_message ? static_cast<std::int32_t>(a_message->displayTime) : 0;
		}

		void SetMessageDisplayTime(Static, RE::BGSMessage* a_message, std::int32_t a_seconds)
		{
			if (a_message && a_seconds >= 0) {
				a_message->displayTime = static_cast<std::uint32_t>(a_seconds);
			}
		}
	}

	void RegisterQuests(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetQuestFlag", GetQuestFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetQuestFlag", SetQuestFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetQuestObjectives", GetQuestObjectives);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetObjectiveText", GetObjectiveText);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetObjectiveText", SetObjectiveText);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMessageFlags", GetMessageFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMessageFlags", SetMessageFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMessageDisplayTime", GetMessageDisplayTime);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetMessageDisplayTime", SetMessageDisplayTime);
	}
}
