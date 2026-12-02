#include "Papyrus/Registry.h"

#include "BigIronLink.h"

namespace PMMJIP::Papyrus
{
	namespace
	{
		std::int32_t GetVersion(Static) { return API_VERSION; }

		std::string GetVersionString(Static)
		{
			const auto v = F4SE::GetPluginVersion();
			return std::format("{}.{}.{}", v.major(), v.minor(), v.patch());
		}

		// True when Big Iron is installed and the shared-services link passed its self-test.
		bool IsBigIronLinked(Static) { return BigIronLink::Get() != nullptr; }

		// Big Iron's Papyrus API version as seen through the link, or 0 if not linked.
		std::int32_t GetBigIronVersion(Static)
		{
			const auto link = BigIronLink::Get();
			return link ? link->GetBigIronVersion() : 0;
		}
	}

	void RegisterInfo(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetVersion", GetVersion, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetVersionString", GetVersionString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsBigIronLinked", IsBigIronLinked, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBigIronVersion", GetBigIronVersion, true);
	}

	bool RegisterAll(VM* a_vm)
	{
		if (!a_vm) {
			return false;
		}
		RegisterInfo(*a_vm);
		RegisterCells(*a_vm);
		RegisterActors(*a_vm);
		RegisterQuests(*a_vm);
		RegisterWorld(*a_vm);
		RegisterModels(*a_vm);
		RegisterAI(*a_vm);
		RegisterSky(*a_vm);
		RegisterNodes(*a_vm);
		RegisterEffects(*a_vm);
		RegisterBatch4(*a_vm);
		RegisterPerks(*a_vm);
		REX::INFO("Registered Papyrus functions on script {}", SCRIPT_NAME);
		return true;
	}
}
