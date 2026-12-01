#pragma once

#include "BigIronAPI.h"

// Optional link to Big Iron Script Extender (src/BigIronAPI.h, copied from Big Iron's
// include/BigIronAPI.h). PMM JIP works without Big Iron; features that need it check Get().
namespace PMMJIP::BigIronLink
{
	// Call from F4SEPlugin_Load: listens for Big Iron's interface broadcast.
	void Install(const F4SE::MessagingInterface& a_messaging);

	// Call on kPostPostLoad: writes and reads back a temporary aux variable through the link
	// and logs the result. The link only counts as live if this round trip passes.
	void SelfTest();

	// Null if Big Iron is missing, too old, or failed the self-test.
	[[nodiscard]] const BigIronAPI::Interface001* Get();
}
