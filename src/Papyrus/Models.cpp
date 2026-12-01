// Texture sets. Ports of JIP LN's jip_fn_texture_set.h.
#include "Papyrus/Registry.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		// FO4 texture sets have 8 maps (JIP/FNV had 6): 0 diffuse, 1 normal, 2 wrinkles/mask,
		// 3 glow, 4 height, 5 environment, 6 multilayer, 7 smoothness/specular.
		// JIP's SetTextureSetTexture isn't ported: FO4 also keeps a resource ID per map that a
		// path change alone wouldn't update.
		std::string GetTextureSetTexture(Static, RE::BGSTextureSet* a_set, std::int32_t a_map)
		{
			if (!a_set || a_map < 0 || a_map > 7) {
				return {};
			}
			const auto& name = a_set->textures[a_map].textureName;
			return name.empty() ? std::string{} : std::string(name.c_str());
		}

		// FO4 TXST flags are one 16-bit field (bit 0 no specular map, 1 facegen tinting,
		// 2 has model space normal map), so aiFlag is a bit index 0-15. JIP's FNV ids
		// (0 = any texture flag, 1-3 = decal flags) don't carry over.
		bool GetTextureSetFlag(Static, RE::BGSTextureSet* a_set, std::int32_t a_flag)
		{
			return a_set && a_flag >= 0 && a_flag <= 15 && (a_set->flags & (1u << a_flag)) != 0;
		}

		void SetTextureSetFlag(Static, RE::BGSTextureSet* a_set, std::int32_t a_flag, bool a_value)
		{
			if (!a_set || a_flag < 0 || a_flag > 15) {
				return;
			}
			const auto bit = static_cast<std::uint16_t>(1u << a_flag);
			a_set->flags = a_value ? (a_set->flags | bit) : (a_set->flags & ~bit);
		}
	}

	void RegisterModels(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureSetTexture", GetTextureSetTexture);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureSetFlag", GetTextureSetFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetTextureSetFlag", SetTextureSetFlag);
	}
}
