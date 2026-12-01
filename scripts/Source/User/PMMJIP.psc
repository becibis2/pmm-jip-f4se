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
