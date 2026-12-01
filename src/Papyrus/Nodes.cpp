// Nodes in a reference's loaded 3D. Ports of JIP LN's jip_fn_nif.h block functions.
//
// asNode is a node name in the reference's model ("" = the root). abFirstPerson picks the
// player's first-person model. Getters read the current 3D directly. Setters are queued with
// F4SE's task interface and run on the game's main thread, as JIP's do (scene graph edits
// from a Papyrus thread would race the renderer); they apply within a frame.
// Changes last until the reference's 3D reloads.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		constexpr float kRadToDeg = 57.29577951308232f;
		constexpr float kDegToRad = 0.017453292519943295f;

		RE::NiAVObject* FindNode(RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_firstPerson)
		{
			if (!a_ref) {
				return nullptr;
			}
			const auto root = a_ref->Get3D(a_firstPerson);
			if (!root || a_name.empty()) {
				return root;
			}
			return root->GetObjectByName(RE::BSFixedString(a_name));
		}

		// Runs a_edit on the main thread against the node, then updates its transforms.
		template <class F>
		void QueueEdit(RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_firstPerson, F&& a_edit)
		{
			const auto tasks = F4SE::GetTaskInterface();
			if (!a_ref || !tasks) {
				return;
			}
			RE::NiPointer<RE::TESObjectREFR> ref{ a_ref };
			tasks->AddTask([ref, name = std::string(a_name), a_firstPerson, edit = std::forward<F>(a_edit)]() {
				if (const auto node = FindNode(ref.get(), name, a_firstPerson)) {
					edit(*node);
					RE::NiUpdateData data{};
					node->Update(data);
				}
			});
		}

		bool ModelHasBlock(Static, RE::TESObjectREFR* a_ref, std::string_view a_name)
		{
			return !a_name.empty() && FindNode(a_ref, a_name, false) != nullptr;
		}

		// [x, y, z]. abWorld = world space instead of relative to the parent node.
		std::vector<float> GetNifBlockTranslation(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_world, bool a_firstPerson)
		{
			const auto node = FindNode(a_ref, a_name, a_firstPerson);
			if (!node) {
				return {};
			}
			const auto& t = a_world ? node->world.translate : node->local.translate;
			return { t.x, t.y, t.z };
		}

		// aiMode (JIP): 0 set, 1 add to the current local position.
		void SetNifBlockTranslation(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, float a_x, float a_y, float a_z, std::int32_t a_mode, bool a_firstPerson)
		{
			QueueEdit(a_ref, a_name, a_firstPerson, [=](RE::NiAVObject& a_node) {
				auto& t = a_node.local.translate;
				if (a_mode == 1) {
					t.x += a_x;
					t.y += a_y;
					t.z += a_z;
				} else {
					t = { a_x, a_y, a_z };
				}
			});
		}

		// Euler angles in degrees, X then Y then Z (FO4's NiMatrix3 XYZ order; JIP used FNV's
		// pitch-roll-yaw helper, so mixed-axis rotations can read differently).
		std::vector<float> GetNifBlockRotation(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_world, bool a_firstPerson)
		{
			const auto node = FindNode(a_ref, a_name, a_firstPerson);
			if (!node) {
				return {};
			}
			float x = 0.0f, y = 0.0f, z = 0.0f;
			(a_world ? node->world.rotate : node->local.rotate).ToEulerAnglesXYZ(x, y, z);
			return { x * kRadToDeg, y * kRadToDeg, z * kRadToDeg };
		}

		// aiMode: 0 set, 1 rotate further by these angles (applied after the current rotation).
		void SetNifBlockRotation(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, float a_x, float a_y, float a_z, std::int32_t a_mode, bool a_firstPerson)
		{
			QueueEdit(a_ref, a_name, a_firstPerson, [=](RE::NiAVObject& a_node) {
				RE::NiMatrix3 m;
				m.FromEulerAnglesXYZ(a_x * kDegToRad, a_y * kDegToRad, a_z * kDegToRad);
				a_node.local.rotate = a_mode == 1 ? a_node.local.rotate * m : m;
			});
		}

		float GetNifBlockScale(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_firstPerson)
		{
			const auto node = FindNode(a_ref, a_name, a_firstPerson);
			return node ? node->local.scale : 0.0f;
		}

		void SetNifBlockScale(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, float a_scale, bool a_firstPerson)
		{
			if (a_scale < 0.0f) {
				return;
			}
			QueueEdit(a_ref, a_name, a_firstPerson, [=](RE::NiAVObject& a_node) { a_node.local.scale = a_scale; });
		}

		// Bit index 0-31 of the node flags. FO4 meanings differ from FNV (bit 0 = hidden /
		// app-culled is the same).
		bool GetNifBlockFlag(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, std::int32_t a_flag, bool a_firstPerson)
		{
			const auto node = FindNode(a_ref, a_name, a_firstPerson);
			return node && a_flag >= 0 && a_flag <= 31 && (node->flags.flags & (1ull << a_flag)) != 0;
		}

		void SetNifBlockFlag(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, std::int32_t a_flag, bool a_value, bool a_firstPerson)
		{
			if (a_flag < 0 || a_flag > 31) {
				return;
			}
			QueueEdit(a_ref, a_name, a_firstPerson, [=](RE::NiAVObject& a_node) {
				const auto bit = 1ull << a_flag;
				a_node.flags.flags = a_value ? (a_node.flags.flags | bit) : (a_node.flags.flags & ~bit);
			});
		}

		// Renames a node (queued). Scripts that look it up afterwards must use the new name.
		void RenameNifBlock(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, std::string_view a_newName, bool a_firstPerson)
		{
			if (a_name.empty() || a_newName.empty()) {
				return;
			}
			QueueEdit(a_ref, a_name, a_firstPerson, [newName = std::string(a_newName)](RE::NiAVObject& a_node) {
				a_node.name = RE::BSFixedString(newName);
			});
		}

		// Detaches a node (and its children) from its parent (queued). Not the root.
		void RemoveNifBlock(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_firstPerson)
		{
			const auto tasks = F4SE::GetTaskInterface();
			if (!a_ref || a_name.empty() || !tasks) {
				return;
			}
			RE::NiPointer<RE::TESObjectREFR> ref{ a_ref };
			tasks->AddTask([ref, name = std::string(a_name), a_firstPerson]() {
				const auto node = FindNode(ref.get(), name, a_firstPerson);
				if (node && node->parent) {
					node->parent->DetachChild(node);
				}
			});
		}

		// Names of the node's parents, nearest first, up to the model root.
		std::vector<std::string> GetNifBlockParentNodes(Static, RE::TESObjectREFR* a_ref, std::string_view a_name, bool a_firstPerson)
		{
			std::vector<std::string> out;
			const auto root = a_ref ? a_ref->Get3D(a_firstPerson) : nullptr;
			auto       node = FindNode(a_ref, a_name, a_firstPerson);
			while (node && node != root && (node = node->parent) != nullptr) {
				const auto& n = node->GetName();
				out.emplace_back(n.empty() ? "" : n.c_str());
			}
			return out;
		}
	}

	void RegisterNodes(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "ModelHasBlock", ModelHasBlock);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNifBlockTranslation", GetNifBlockTranslation);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNifBlockTranslation", SetNifBlockTranslation);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNifBlockRotation", GetNifBlockRotation);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNifBlockRotation", SetNifBlockRotation);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNifBlockScale", GetNifBlockScale);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNifBlockScale", SetNifBlockScale);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNifBlockFlag", GetNifBlockFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNifBlockFlag", SetNifBlockFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNifBlockParentNodes", GetNifBlockParentNodes);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RenameNifBlock", RenameNifBlock);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RemoveNifBlock", RemoveNifBlock);
	}
}
