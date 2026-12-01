#include "BigIronLink.h"

namespace PMMJIP::BigIronLink
{
	namespace
	{
		const BigIronAPI::Interface001* g_received = nullptr;
		const BigIronAPI::Interface001* g_live = nullptr;

		void OnBigIronMessage(F4SE::MessagingInterface::Message* a_msg)
		{
			if (!a_msg || a_msg->type != BigIronAPI::kMessage_Interface || !a_msg->data) {
				return;
			}
			if (a_msg->dataLen < sizeof(BigIronAPI::Interface001)) {
				REX::WARN("Big Iron interface too small ({} bytes); ignoring", a_msg->dataLen);
				return;
			}
			const auto iface = static_cast<const BigIronAPI::Interface001*>(a_msg->data);
			if (iface->interfaceVersion < 1) {
				REX::WARN("Big Iron interface version {} unsupported", iface->interfaceVersion);
				return;
			}
			g_received = iface;
			REX::INFO("Received Big Iron interface v{}", iface->interfaceVersion);
		}
	}

	void Install(const F4SE::MessagingInterface& a_messaging)
	{
		if (!a_messaging.RegisterListener(OnBigIronMessage, BigIronAPI::kPluginName)) {
			REX::WARN("Could not listen for Big Iron messages");
		}
	}

	void SelfTest()
	{
		if (!g_received) {
			REX::INFO("Big Iron not found; running standalone");
			return;
		}
		// '*' prefix = temporary, never written to the co-save. Owner 0 = global.
		constexpr auto name = "*PMMJIP_LinkTest";
		float back = 0.0f;
		const bool ok = g_received->AuxVarSetFloat(0, name, 0, 1234.5f) &&
		                g_received->AuxVarGetFloat(0, name, 0, &back) && back == 1234.5f &&
		                g_received->AuxVarGetType(0, name, 0) == BigIronAPI::kAuxVar_Float;
		g_received->AuxVarErase(0, name, -1);
		if (ok) {
			g_live = g_received;
			REX::INFO("Big Iron link OK (Big Iron API version {})", g_live->GetBigIronVersion());
		} else {
			REX::ERROR("Big Iron link self-test failed; aux-variable sharing disabled");
		}
	}

	const BigIronAPI::Interface001* Get() { return g_live; }
}
