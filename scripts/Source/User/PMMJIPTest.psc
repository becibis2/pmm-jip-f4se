Scriptname PMMJIPTest Hidden
{Self-test for PMM JIP F4SE. Load a save where the player is outdoors in the Commonwealth,
open the console and run:
    cgf "PMMJIPTest.Run"
Results go to the Papyrus log (and Big Iron's mod log if Big Iron is installed), with a
pass/fail summary in a message box.

Checks are self-consistent rather than hard-coded: e.g. grid coordinates must match the
player's position, and the actor-value modifier sum must equal GetValue - GetBaseValue.
Values that can't be checked that way are logged as INFO lines.
Set functions are only round-tripped with the value already there, so nothing changes.}

; r[0] = passed, r[1] = failed
Function Check(Int[] r, String asName, Bool abOK, String asDetail = "") Global
	String line
	If abOK
		r[0] = r[0] + 1
		line = "PASS  " + asName
	Else
		r[1] = r[1] + 1
		line = "FAIL  " + asName
	EndIf
	If asDetail != ""
		line = line + "  (" + asDetail + ")"
	EndIf
	Note(line)
EndFunction

Function Note(String asText) Global
	Debug.Trace("[PMMJIPTest] " + asText)
	If PMMJIP.IsBigIronLinked()
		BigIron.ModLogPrint("PMMJIPTest", asText)
	EndIf
EndFunction

Bool Function Near(Float a, Float b, Float tolerance = 0.01) Global
	Return Math.Abs(a - b) <= tolerance
EndFunction

Int Function FloorDiv(Float a, Float b) Global
	Int q = (a / b) as Int
	If (q as Float) * b > a
		q -= 1
	EndIf
	Return q
EndFunction

Function Run() Global
	Int[] r = new Int[2]
	Note("===== PMM JIP self-test start =====")

	Int ver = PMMJIP.GetVersion()
	Check(r, "GetVersion", ver == 1, "got " + ver)
	If ver < 1
		Debug.MessageBox("PMMJIP.dll is not loaded (GetVersion returned " + ver + "). Check f4se.log.")
		Return
	EndIf
	Check(r, "GetVersionString", PMMJIP.GetVersionString() == "0.3.0", PMMJIP.GetVersionString())

	TestLink(r)
	TestCells(r)
	TestClimate(r)
	TestActors(r)
	TestQuests(r)
	TestBatch2(r)
	TestBatch3(r)

	String summary = "PMM JIP self-test: " + r[0] + " passed, " + r[1] + " failed"
	Note("===== " + summary + " =====")
	Debug.MessageBox(summary)
EndFunction

Function TestLink(Int[] r) Global
	Bool linked = PMMJIP.IsBigIronLinked()
	Check(r, "IsBigIronLinked", linked, "Big Iron must be installed for this test")
	If linked
		Check(r, "GetBigIronVersion", PMMJIP.GetBigIronVersion() == BigIron.GetVersion(), PMMJIP.GetBigIronVersion() + " vs " + BigIron.GetVersion())
	EndIf
EndFunction

Function TestCells(Int[] r) Global
	Actor player = Game.GetPlayer()
	Cell here = player.GetParentCell()

	Check(r, "GetCellFlag 0 = IsInterior", PMMJIP.GetCellFlag(here, 0) == here.IsInterior())

	Int[] xy = PMMJIP.GetCellCoords()
	Int[] xy2 = PMMJIP.GetCellCoords(here)
	Check(r, "GetCellCoords None = player cell", xy[0] == xy2[0] && xy[1] == xy2[1], xy[0] + "," + xy[1])
	If !here.IsInterior()
		Int ex = FloorDiv(player.GetPositionX(), 4096.0)
		Int ey = FloorDiv(player.GetPositionY(), 4096.0)
		Check(r, "GetCellCoords matches position", xy[0] == ex && xy[1] == ey, "got " + xy[0] + "," + xy[1] + " expected " + ex + "," + ey)
	Else
		Check(r, "GetCellCoords interior = 0,0", xy[0] == 0 && xy[1] == 0)
	EndIf

	Float h = PMMJIP.GetCellWaterHeight()
	PMMJIP.SetCellWaterHeight(h + 1.0)
	Float h2 = PMMJIP.GetCellWaterHeight(here)
	PMMJIP.SetCellWaterHeight(h, here)
	Check(r, "Set/GetCellWaterHeight", Near(h2, h + 1.0) && Near(PMMJIP.GetCellWaterHeight(), h), h + " -> " + h2)

	Form lt = PMMJIP.GetCellLightingTemplate(here)
	PMMJIP.SetCellLightingTemplate(here, lt)
	Check(r, "Set/GetCellLightingTemplate", PMMJIP.GetCellLightingTemplate(here) == lt, lt)

	EncounterZone zone = PMMJIP.GetZone(player)
	Note("INFO  GetZone(player) = " + zone)
	If zone
		Bool f1 = PMMJIP.GetZoneFlag(zone, 1)
		PMMJIP.SetZoneFlag(zone, 1, f1)
		Check(r, "Set/GetZoneFlag", PMMJIP.GetZoneFlag(zone, 1) == f1)
	EndIf
EndFunction

Function TestClimate(Int[] r) Global
	Actor player = Game.GetPlayer()
	Form climate = PMMJIP.GetCurrentClimate()
	Note("INFO  GetCurrentClimate = " + climate)
	If !climate
		Note("INFO  no current climate (interior?) - climate checks skipped")
		Return
	EndIf

	Int n = PMMJIP.GetClimateNumWeatherTypes(climate)
	Check(r, "GetClimateNumWeatherTypes > 0", n > 0, n)
	Int total = 0
	Int i = 0
	Bool allWeathers = True
	While i < n
		Weather w = PMMJIP.GetClimateNthWeatherType(climate, i)
		Int c = PMMJIP.GetClimateNthWeatherChance(climate, i)
		Note("INFO    weather " + i + ": " + w + " chance " + c + " global " + PMMJIP.GetClimateNthWeatherGlobal(climate, i))
		allWeathers = allWeathers && (w != None)
		total += c
		i += 1
	EndWhile
	Check(r, "GetClimateNthWeatherType all set", allWeathers)
	Check(r, "GetClimateNthWeatherType out of range = None", PMMJIP.GetClimateNthWeatherType(climate, n) == None)
	Note("INFO  weather chances sum to " + total)

	WorldSpace world = player.GetWorldSpace()
	If world
		Form wc = PMMJIP.GetWorldspaceClimate(world)
		Note("INFO  GetWorldspaceClimate(" + world + ") = " + wc + ", parent " + PMMJIP.GetWorldspaceParentWorldspace(world))
		Check(r, "GetWorldspaceClimate = current climate", wc == climate, "a weather/climate override would explain a mismatch")
	EndIf
EndFunction

Function TestActors(Int[] r) Global
	Actor player = Game.GetPlayer()
	ActorValue hp = Game.GetHealthAV()

	Float mods = PMMJIP.GetActorValueModifier(player, hp, 7)
	Float expected = player.GetValue(hp) - player.GetBaseValue(hp)
	Check(r, "GetActorValueModifier = Value - Base", Near(mods, expected, 0.5), mods + " vs " + expected)
	Note("INFO  Health permanent " + PMMJIP.GetActorValueModifier(player, hp, 1) + ", temporary " + PMMJIP.GetActorValueModifier(player, hp, 2) + ", damage " + PMMJIP.GetActorValueModifier(player, hp, 4))

	Faction[] factions = PMMJIP.GetFactions(player)
	Bool allMember = True
	Int i = 0
	While i < factions.Length
		allMember = allMember && player.IsInFaction(factions[i]) && PMMJIP.GetBaseFactionRank(factions[i], player) >= 0
		i += 1
	EndWhile
	Check(r, "GetFactions all are memberships", factions.Length > 0 && allMember, factions.Length + " factions")

	ActorBase base = player.GetActorBase()
	VoiceType v = PMMJIP.GetActorVoiceType(player)
	Check(r, "GetActorVoiceType actor = base", PMMJIP.GetActorVoiceType(None, base) == v, v)
	If v
		PMMJIP.SetActorVoiceType(v, player)
		Check(r, "SetActorVoiceType round trip", PMMJIP.GetActorVoiceType(player) == v)
	EndIf

	Note("INFO  GetCombatStyle(player) = " + PMMJIP.GetCombatStyle(player) + ", base " + PMMJIP.GetCombatStyle(None, base))
	Note("INFO  GetDeathItem(player) = " + PMMJIP.GetDeathItem(player) + ", GetActorTemplate = " + PMMJIP.GetActorTemplate(player))
	Check(r, "GetFactions(None) empty", PMMJIP.GetFactions(None).Length == 0)
EndFunction

Function TestQuests(Int[] r) Global
	Quest q = BigIron.EditorIDToForm("MQ102") as Quest
	If !q
		Note("INFO  MQ102 not found via BigIron.EditorIDToForm - quest checks skipped")
		Return
	EndIf
	Bool f0 = PMMJIP.GetQuestFlag(q, 0)
	PMMJIP.SetQuestFlag(q, 0, f0)
	Check(r, "Set/GetQuestFlag round trip", PMMJIP.GetQuestFlag(q, 0) == f0)
	Check(r, "GetQuestFlag out of range = False", !PMMJIP.GetQuestFlag(q, 16))

	Int[] open = PMMJIP.GetQuestObjectives(q)
	Int[] done = PMMJIP.GetQuestObjectives(q, True)
	Note("INFO  MQ102 objectives: " + open.Length + " open, " + done.Length + " completed")
	Bool doneOK = True
	Int i = 0
	While i < done.Length
		doneOK = doneOK && q.IsObjectiveCompleted(done[i])
		Note("INFO    [" + done[i] + "] " + PMMJIP.GetObjectiveText(q, done[i]))
		i += 1
	EndWhile
	Check(r, "GetQuestObjectives completed agree with IsObjectiveCompleted", doneOK)
EndFunction

Function TestBatch2(Int[] r) Global
	Actor player = Game.GetPlayer()
	Cell here = player.GetParentCell()

	Form w = PMMJIP.GetCellWaterForm()
	Check(r, "GetCellWaterForm None = player cell", w == PMMJIP.GetCellWaterForm(here), w)

	WorldSpace world = player.GetWorldSpace()
	If world
		Bool wf = PMMJIP.GetWorldspaceFlag(world, 0)
		PMMJIP.SetWorldspaceFlag(world, 0, wf)
		Check(r, "Set/GetWorldspaceFlag round trip", PMMJIP.GetWorldspaceFlag(world, 0) == wf)
		Form ww = PMMJIP.GetWorldspaceWaterType(world)
		PMMJIP.SetWorldspaceWaterType(world, ww)
		Check(r, "Set/GetWorldspaceWaterType round trip", PMMJIP.GetWorldspaceWaterType(world) == ww, ww)
	EndIf

	Check(r, "IsMapMarker(player) = False", !PMMJIP.IsMapMarker(player))
	Check(r, "GetMapMarkerType(player) = -1", PMMJIP.GetMapMarkerType(player) == -1)
	Form markerBase = Game.GetFormFromFile(0x10, "Fallout4.esm")
	ObjectReference marker = Game.FindClosestReferenceOfTypeFromRef(markerBase, player, 100000.0)
	If marker
		Int t = PMMJIP.GetMapMarkerType(marker)
		String name = PMMJIP.GetMapMarkerName(marker)
		Note("INFO  nearest map marker " + marker + ": '" + name + "' type " + t + " visible " + PMMJIP.GetMapMarkerVisible(marker) + " travel " + PMMJIP.GetMapMarkerTravel(marker) + " hidden " + PMMJIP.GetMapMarkerHidden(marker))
		Check(r, "IsMapMarker(marker)", PMMJIP.IsMapMarker(marker))
		Check(r, "GetMapMarkerType in 0-90", t >= 0 && t <= 90, t)
		Bool trav = PMMJIP.GetMapMarkerTravel(marker)
		PMMJIP.SetMapMarkerTravel(marker, trav)
		PMMJIP.SetMapMarkerType(marker, t)
		PMMJIP.SetMapMarkerName(marker, name)
		Check(r, "Set/GetMapMarker* round trip", PMMJIP.GetMapMarkerTravel(marker) == trav && PMMJIP.GetMapMarkerType(marker) == t && PMMJIP.GetMapMarkerName(marker) == name)
	Else
		Note("INFO  no map marker within range - marker checks skipped")
	EndIf

	Race rc = player.GetRace()
	Note("INFO  GetRaceVoice(" + rc + ") male " + PMMJIP.GetRaceVoice(rc) + ", female " + PMMJIP.GetRaceVoice(rc, True))
	Check(r, "GetActorLeveledList(player) = None", PMMJIP.GetActorLeveledList(player) == None)

	Perk pk = BigIron.EditorIDToForm("Toughness01") as Perk
	If pk
		Note("INFO  Toughness01 level " + PMMJIP.GetPerkLevel(pk) + ", ranks " + PMMJIP.GetPerkNumRanks(pk) + ", playable " + PMMJIP.GetPerkFlag(pk, 1) + ", hidden " + PMMJIP.GetPerkFlag(pk, 2))
		Check(r, "GetPerkFlag playable (Toughness01)", PMMJIP.GetPerkFlag(pk, 1))
		Check(r, "GetPerkFlag out of range = False", !PMMJIP.GetPerkFlag(pk, 3))
	Else
		Note("INFO  Toughness01 not found - perk checks skipped")
	EndIf

	Quest q = BigIron.EditorIDToForm("MQ102") as Quest
	If q
		Int[] objs = PMMJIP.GetQuestObjectives(q, True)
		If objs.Length > 0
			String txt = PMMJIP.GetObjectiveText(q, objs[0])
			Check(r, "SetObjectiveText round trip", PMMJIP.SetObjectiveText(q, objs[0], txt) && PMMJIP.GetObjectiveText(q, objs[0]) == txt, txt)
		EndIf
		Check(r, "SetObjectiveText bad index = False", !PMMJIP.SetObjectiveText(q, 9999, "x"))
	EndIf
	Note("INFO  not exercised in game: light, texture set, magic effect and cell water setters (need specific forms)")
EndFunction

Function TestBatch3(Int[] r) Global
	Actor player = Game.GetPlayer()
	ActorValue hp = Game.GetHealthAV()

	Check(r, "StringToActorValue(Health) = GetHealthAV", PMMJIP.StringToActorValue("Health") == hp)
	Check(r, "StringToActorValue(unknown) = None", PMMJIP.StringToActorValue("NoSuchAV_PMM") == None)
	Check(r, "GetBaseActorValueAlt = GetBaseValue", Near(PMMJIP.GetBaseActorValueAlt(hp, player), player.GetBaseValue(hp)))
	Check(r, "GetActorProcessingLevel(player) = 0", PMMJIP.GetActorProcessingLevel(player) == 0, PMMJIP.GetActorProcessingLevel(player))
	Note("INFO  actors by processing level: high " + PMMJIP.GetActorsByProcessingLevel(0).Length + ", low " + PMMJIP.GetActorsByProcessingLevel(3).Length)
	Check(r, "GetKiller(player) = None", PMMJIP.GetKiller(player) == None)
	Check(r, "GetActorVelocity >= 0", PMMJIP.GetActorVelocity(player) >= 0.0)
	Check(r, "GetSkeletonModel not empty", PMMJIP.GetSkeletonModel(player) != "", PMMJIP.GetSkeletonModel(player))

	MagicEffect[] mgefs = PMMJIP.GetActiveMagicEffects(player)
	Bool allHas = True
	Int i = 0
	While i < mgefs.Length
		allHas = allHas && PMMJIP.ActorHasEffect(player, mgefs[i])
		i += 1
	EndWhile
	Check(r, "GetActiveMagicEffects all pass ActorHasEffect", allHas, mgefs.Length + " effects")
	Form[] items = PMMJIP.GetActiveEffects(player)
	Bool allTarget = True
	i = 0
	While i < items.Length
		allTarget = allTarget && PMMJIP.IsSpellTargetAlt(player, items[i])
		i += 1
	EndWhile
	Check(r, "GetActiveEffects all pass IsSpellTargetAlt", allTarget, items.Length + " items")

	Form climate = PMMJIP.GetCurrentClimate()
	If climate
		Bool same = True
		i = 0
		While i <= 6
			Int v = PMMJIP.GetClimateTraitNumeric(climate, i)
			PMMJIP.SetClimateTraitNumeric(climate, i, v)
			same = same && PMMJIP.GetClimateTraitNumeric(climate, i) == v
			i += 1
		EndWhile
		Check(r, "Set/GetClimateTraitNumeric round trip", same, "sunrise " + PMMJIP.GetClimateTraitNumeric(climate, 0) + "-" + PMMJIP.GetClimateTraitNumeric(climate, 1))
		Note("INFO  sun texture '" + PMMJIP.GetClimateSunTexture(climate) + "', night sky '" + PMMJIP.GetClimateNightSkyModel(climate) + "'")
	EndIf

	Weather w = Weather.GetCurrentWeather()
	If w
		Int c = PMMJIP.GetWeatherRGBColor(w, 0, 1)
		PMMJIP.SetWeatherRGBColor(w, 0, 1, c)
		Check(r, "Set/GetWeatherRGBColor round trip", PMMJIP.GetWeatherRGBColor(w, 0, 1) == c, c)
		Note("INFO  weather cloud layer 0 '" + PMMJIP.GetWeatherTexture(w, 0) + "', day image space " + PMMJIP.GetWeatherImageSpaceMod(w, 1))
	EndIf

	Cell here = player.GetParentCell()
	WorldSpace world = player.GetWorldSpace()
	If world && !here.IsInterior()
		Int[] xy = PMMJIP.GetCellCoords()
		Check(r, "GetExteriorCell(player's coords) = player cell", PMMJIP.GetExteriorCell(world, xy[0], xy[1]) == here)
	EndIf

	Check(r, "ModelHasBlock empty name = False", !PMMJIP.ModelHasBlock(player, ""))
	Float rootScale = PMMJIP.GetNifBlockScale(player, "")
	Check(r, "GetNifBlockScale(root) > 0", rootScale > 0.0, rootScale)
	String node = ""
	If PMMJIP.ModelHasBlock(player, "Head")
		node = "Head"
	ElseIf PMMJIP.ModelHasBlock(player, "Pelvis")
		node = "Pelvis"
	ElseIf PMMJIP.ModelHasBlock(player, "COM")
		node = "COM"
	EndIf
	If node != ""
		String[] parents = PMMJIP.GetNifBlockParentNodes(player, node)
		Check(r, "GetNifBlockParentNodes(" + node + ") not empty", parents.Length > 0, parents.Length + " parents")
		Float s = PMMJIP.GetNifBlockScale(player, node)
		Float[] t = PMMJIP.GetNifBlockTranslation(player, node)
		PMMJIP.SetNifBlockScale(player, node, s)
		PMMJIP.SetNifBlockTranslation(player, node, t[0], t[1], t[2])
		Utility.Wait(0.2)
		Float[] t2 = PMMJIP.GetNifBlockTranslation(player, node)
		Check(r, "Set/GetNifBlock scale + translation round trip", Near(PMMJIP.GetNifBlockScale(player, node), s) && Near(t2[0], t[0]) && Near(t2[1], t[1]) && Near(t2[2], t[2]))
	Else
		Note("INFO  no Head/Pelvis/COM node found on the player - node checks skipped")
	EndIf
EndFunction
