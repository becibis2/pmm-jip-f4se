Scriptname PMMJIP Native Hidden
{PMM JIP F4SE: JIP LN NVSE functions for Fallout 4, companion to Big Iron Script Extender.
Requires PMMJIP.dll (F4SE plugin). Check PMMJIP.GetVersion() > 0 before relying on it.
Big Iron covers math, strings, files/INI, forms, refs, weapons, UI and aux variables;
PMM JIP covers actors, cells/world/weather, quests/messages, sound, nodes and events.
No function exists in both.}

; ---- Info -----------------------------------------------------------------------------
Int Function GetVersion() Global Native
String Function GetVersionString() Global Native
; True when Big Iron is installed and PMM JIP's link to it passed its load-time self-test.
; Aux variables are Big Iron's (BigIron.AuxVar*); PMM JIP reads and writes the same store.
Bool Function IsBigIronLinked() Global Native
; Big Iron's API version as seen through the link, 0 if not linked.
Int Function GetBigIronVersion() Global Native

; ---- Cells (JIP GetCellCoords/Get/SetCellFlag/WaterHeight/LightingTemplate) ------------
; [x, y] grid coordinates. None = the player's cell. Interior cells give [0, 0].
Int[] Function GetCellCoords(Cell akCell = None) Global Native
; FO4 cell flag bits 0-15 (0 interior, 1 has water, 9 warn to leave...).
Bool Function GetCellFlag(Cell akCell, Int aiFlag) Global Native
Function SetCellFlag(Cell akCell, Int aiFlag, Bool abValue) Global Native
; None = the player's cell.
Float Function GetCellWaterHeight(Cell akCell = None) Global Native
Function SetCellWaterHeight(Float afHeight, Cell akCell = None) Global Native
; Lighting templates have no Papyrus type, so they're passed as Form. None clears it.
Form Function GetCellLightingTemplate(Cell akCell) Global Native
Function SetCellLightingTemplate(Cell akCell, Form akTemplate) Global Native

; ---- Climate (JIP GetCurrentClimate, GetClimate*) ---------------------------------------
; Climates have no Papyrus type: they're passed and returned as Form.
Form Function GetCurrentClimate() Global Native
Int Function GetClimateNumWeatherTypes(Form akClimate) Global Native
Weather Function GetClimateNthWeatherType(Form akClimate, Int aiIndex) Global Native
Int Function GetClimateNthWeatherChance(Form akClimate, Int aiIndex) Global Native
GlobalVariable Function GetClimateNthWeatherGlobal(Form akClimate, Int aiIndex) Global Native

; ---- Worldspaces (JIP Get/SetWorldspaceClimate, GetWorldspaceParentWorldspace) ----------
; Follows "use parent climate" up to the worldspace that owns the climate.
Form Function GetWorldspaceClimate(WorldSpace akWorld) Global Native
; Stops inheriting the parent climate. Applies to the sky at once if the player is there.
Function SetWorldspaceClimate(WorldSpace akWorld, Form akClimate) Global Native
WorldSpace Function GetWorldspaceParentWorldspace(WorldSpace akWorld) Global Native

; ---- Encounter zones (JIP GetZone, Get/SetZoneFlag) -------------------------------------
EncounterZone Function GetZone(ObjectReference akRef) Global Native
; aiFlagMask bits: 1 never resets, 2 match PC below min level, 4 no combat boundary, 8 workshop.
Bool Function GetZoneFlag(EncounterZone akZone, Int aiFlagMask) Global Native
Function SetZoneFlag(EncounterZone akZone, Int aiFlagMask, Bool abValue) Global Native

; ---- Actors (JIP GetActorValueModifier, GetFactions, voice/combat style/death item/template)
; Functions taking (Actor akActor, ActorBase akBase = None) use akBase when given, else
; akActor's base, like JIP's optional base argument.
; aiDuration: 1 = permanent modifiers (abilities, perks), 2 = temporary (timed effects),
; 3 = both (JIP default). PMM extension: add 4 to include the damage modifier.
Float Function GetActorValueModifier(Actor akActor, ActorValue akAV, Int aiDuration = 3) Global Native
; Factions on the base record (runtime faction changes on the reference aren't included yet).
Faction[] Function GetFactions(Actor akActor, ActorBase akBase = None) Global Native
; Rank on the base record, -1 if not a member.
Int Function GetBaseFactionRank(Faction akFaction, Actor akActor, ActorBase akBase = None) Global Native
VoiceType Function GetActorVoiceType(Actor akActor, ActorBase akBase = None) Global Native
Function SetActorVoiceType(VoiceType akVoice, Actor akActor, ActorBase akBase = None) Global Native
; With akBase: the base record's style. With only akActor: the style the actor is using.
CombatStyle Function GetCombatStyle(Actor akActor, ActorBase akBase = None) Global Native
LeveledItem Function GetDeathItem(Actor akActor, ActorBase akBase = None) Global Native
; NPC or leveled-character template, or None.
Form Function GetActorTemplate(Actor akActor, ActorBase akBase = None) Global Native

; ---- Quests & messages (JIP Get/SetQuestFlag, GetQuestObjectives, GetObjectiveText, message flags)
; FO4 quest flag bits 0-15.
Bool Function GetQuestFlag(Quest akQuest, Int aiFlag) Global Native
Function SetQuestFlag(Quest akQuest, Int aiFlag, Bool abValue) Global Native
; Indices of displayed open objectives, or with abCompleted the displayed completed ones.
Int[] Function GetQuestObjectives(Quest akQuest, Bool abCompleted = False) Global Native
String Function GetObjectiveText(Quest akQuest, Int aiObjective) Global Native
; Bit 0 = message box, bit 1 = initial delay. SetMessageFlags accepts 0-3 only.
Int Function GetMessageFlags(Message akMessage) Global Native
Function SetMessageFlags(Message akMessage, Int aiFlags) Global Native
; Seconds. GetMessageDisplayTime is a PMM addition (JIP only has the setter).
Int Function GetMessageDisplayTime(Message akMessage) Global Native
Function SetMessageDisplayTime(Message akMessage, Int aiSeconds) Global Native

; ---- Water (JIP Get/SetCellWaterForm, Get/SetWorldspaceWaterType) ------------------------
; Water types have no Papyrus type, so they pass as Form.
; The cell's own water, else its worldspace's, else the game default. None = player's cell.
Form Function GetCellWaterForm(Cell akCell = None) Global Native
; Only works on cells that already have their own water entry; None clears it so the
; worldspace water applies. Returns False if nothing changed.
Bool Function SetCellWaterForm(Cell akCell, Form akWater) Global Native
; The worldspace's own water setting (parents not followed).
Form Function GetWorldspaceWaterType(WorldSpace akWorld) Global Native
Function SetWorldspaceWaterType(WorldSpace akWorld, Form akWater) Global Native

; ---- Worldspace flags (JIP Get/SetWorldspaceFlag) ---------------------------------------
; Bits 0-7 of the worldspace flags.
Bool Function GetWorldspaceFlag(WorldSpace akWorld, Int aiFlag) Global Native
Function SetWorldspaceFlag(WorldSpace akWorld, Int aiFlag, Bool abValue) Global Native

; ---- Light forms (JIP Get/SetLightFlag, Get/SetLightTraitNumeric) ------------------------
; Changes apply to lights loaded afterwards, not ones already in the scene.
; Flag: bit index 0-31 of the LIGH flags.
Bool Function GetLightFlag(Light akLight, Int aiFlag) Global Native
Function SetLightFlag(Light akLight, Int aiFlag, Bool abValue) Global Native
; Traits (JIP ids 0-6): 0 radius, 1 red, 2 green, 3 blue (0-255), 4 falloff exponent, 5 FOV,
; 6 fade. FO4 additions: 7 near clip distance, 8 flicker intensity, 9 flicker movement.
Float Function GetLightTraitNumeric(Light akLight, Int aiTrait) Global Native
Function SetLightTraitNumeric(Light akLight, Int aiTrait, Float afValue) Global Native

; ---- Map markers (JIP IsMapMarker, Get/SetMapMarker*) ----------------------------------
; JIP calls these on the marker reference; here it's the first argument.
Bool Function IsMapMarker(ObjectReference akRef) Global Native
String Function GetMapMarkerName(ObjectReference akMarker) Global Native
Function SetMapMarkerName(ObjectReference akMarker, String asName) Global Native
; GetMapMarkerVisible is a PMM addition (JIP only has the setter).
Bool Function GetMapMarkerVisible(ObjectReference akMarker) Global Native
Function SetMapMarkerVisible(ObjectReference akMarker, Bool abVisible) Global Native
Bool Function GetMapMarkerTravel(ObjectReference akMarker) Global Native
Function SetMapMarkerTravel(ObjectReference akMarker, Bool abCanTravel) Global Native
Bool Function GetMapMarkerHidden(ObjectReference akMarker) Global Native
Function SetMapMarkerHidden(ObjectReference akMarker, Bool abHidden) Global Native
; Icon type 0-90 (FO4's list, e.g. 12 Sanctuary, 15 Vault). -1 if not a map marker.
Int Function GetMapMarkerType(ObjectReference akMarker) Global Native
Function SetMapMarkerType(ObjectReference akMarker, Int aiType) Global Native

; ---- Races, perks, idles, leveled actors, magic effects ----------------------------------
VoiceType Function GetRaceVoice(Race akRace, Bool abFemale = False) Global Native
; JIP ids: 0 trait, 1 playable, 2 hidden.
Bool Function GetPerkFlag(Perk akPerk, Int aiFlag) Global Native
; Minimum character level.
Int Function GetPerkLevel(Perk akPerk) Global Native
; PMM addition.
Int Function GetPerkNumRanks(Perk akPerk) Global Native
String Function GetIdleAnimPath(Idle akIdle) Global Native
; The leveled character list the actor was spawned from, or None.
Form Function GetActorLeveledList(Actor akActor) Global Native
; Bit index 0-31 of the magic effect flags (FO4 meanings: 0 hostile, 1 recover, 2 detrimental...).
Bool Function GetBaseEffectFlag(MagicEffect akEffect, Int aiFlag) Global Native
Function SetBaseEffectFlag(MagicEffect akEffect, Int aiFlag, Bool abValue) Global Native

; ---- More quests (JIP SetObjectiveText) --------------------------------------------------
; Plain text (JIP's format specifiers aren't supported: build the string in Papyrus).
; Returns False if the quest has no objective with that index.
Bool Function SetObjectiveText(Quest akQuest, Int aiObjective, String asText) Global Native

; ---- Texture sets (JIP GetTextureSetTexture, Get/SetTextureSetFlag) ----------------------
; Maps 0-7: 0 diffuse, 1 normal, 2 wrinkles, 3 glow, 4 height, 5 environment,
; 6 multilayer, 7 smoothness/specular.
String Function GetTextureSetTexture(TextureSet akSet, Int aiMap) Global Native
; FO4 flag bits 0-15 (0 no specular, 1 facegen tinting, 2 model-space normals).
Bool Function GetTextureSetFlag(TextureSet akSet, Int aiFlag) Global Native
Function SetTextureSetFlag(TextureSet akSet, Int aiFlag, Bool abValue) Global Native
