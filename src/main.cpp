#include "BigIronLink.h"
#include "Papyrus/Registry.h"

namespace
{
	void OnF4SEMessage(F4SE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case F4SE::MessagingInterface::kPostPostLoad:
			// Big Iron broadcasts on kPostLoad, so by now its interface has arrived (if present).
			PMMJIP::BigIronLink::SelfTest();
			break;
		case F4SE::MessagingInterface::kGameDataReady:
			REX::INFO("Game data ready");
			break;
		default:
			break;
		}
	}
}

F4SE_PLUGIN_LOAD(const F4SE::LoadInterface* a_f4se)
{
	F4SE::Init(a_f4se);

	REX::INFO("PMM JIP F4SE v{} loading", PMMJIP::API_VERSION);

	if (const auto papyrus = F4SE::GetPapyrusInterface(); !papyrus || !papyrus->Register(PMMJIP::Papyrus::RegisterAll)) {
		REX::CRITICAL("Failed to register Papyrus functions");
		return false;
	}

	if (const auto messaging = F4SE::GetMessagingInterface()) {
		messaging->RegisterListener(OnF4SEMessage);
		PMMJIP::BigIronLink::Install(*messaging);
	}

	REX::INFO("PMM JIP loaded");
	return true;
}
