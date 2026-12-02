#pragma once

// Each Papyrus module registers its natives onto the "PMMJIP" script.
namespace PMMJIP::Papyrus
{
	void RegisterInfo(VM& a_vm);
	void RegisterCells(VM& a_vm);
	void RegisterActors(VM& a_vm);
	void RegisterQuests(VM& a_vm);
	void RegisterWorld(VM& a_vm);
	void RegisterModels(VM& a_vm);
	void RegisterAI(VM& a_vm);
	void RegisterSky(VM& a_vm);
	void RegisterNodes(VM& a_vm);
	void RegisterEffects(VM& a_vm);
	void RegisterBatch4(VM& a_vm);
	void RegisterPerks(VM& a_vm);

	bool RegisterAll(VM* a_vm);
}
