# Tomba2Edit (external reference)

[SiergiejW/Tomba2Edit](https://github.com/SiergiejW/Tomba2Edit): a modding / translation / asset tool for Tomba! 2
(PyQt6), built on Tomba Club research ([wiki](https://tomba.club/wiki/Tomba!_2:_The_Evil_Swine_Return/Technical_information)).
Reviewed 2026-11-13 (commit 1f0b0c6) and again 2026-11-24 (release 0.5.0, commit b3fd4a6; section below). Since December 2026 it is **MIT** (Copyright (c) 2026 SiergiejW; it had no license before): we still mostly use the facts it states (names,
addresses, format descriptions) with credit, and copy none of its code or data files. Clone it outside this repo:
`git clone --depth 1 https://github.com/SiergiejW/Tomba2Edit /opt/tomba2edit` (the bootstrap does).

## What it has that we use

| Item | Where in Tomba2Edit | Use here |
|---|---|---|
| ~4950 USA-retail symbols (1022 real names, the rest Ghidra `FUN_*`), from an annotated Ghidra decomp of the USA `MAIN.EXE` + overlays (the `.c` itself is not in the repo) | `decomp/symbols_us.json` `{name: [image, us_addr]}` | `tools/import_names.py` |
| USA -> other build address maps (EU, ES, FR, DE, IT, JP, JP demo, US demo, two prototypes 0928 / 1111) | `decomp/builds/<build>.json`: `exe_base`, `overlay_base`, `area_base`, per image `code` runs `[us_addr, build_addr, words]`, MAIN `data` ranges, `unsettled` | translating names to EU; confirms our load addresses: EU overlays 0x80109D84, OPN/CRD area 0x80188000 (USA overlays 0x80108F9C) |
| Area names per overlay (A00 Town of the Fishermen, A01 Large Mine Underground, A02 Coal Mining Town, A03 Trolley minigame, A04 Kujara Ranch, A05 Kujara Ranch Summit, A06 Donglin Forest, A07 Circus Village, A08 Water Temple, A09 question-mark room, A0A..A0F the boss pigs, ...) | `labels/us-retail.json` | naming / plan |
| `TOMBA2.IDX/DAT/IMG` layout (below), DAT resource formats, IMG compression | `formats/archive/idx_parser.py`, `format_detect.py`, `formats/images/img_codec.py` | docs/DISCS.md, the port later |
| A MIPS interpreter that runs area code to place objects | `psx/`, `game/actor_sim.py` | ideas for `tools/psxemu` |
| Other builds known to exist: FR, DE, IT retail; JP retail and demo; USA demo; prototypes "0928" and "1111" | `decomp/builds/` | future versions |

## Name import (tools/import_names.py)

USA (the reference) takes Tomba2Edit's addresses as they are; `--eu` translates them with the EU run table. A name is
kept only when it lands exactly on a function start of our splat split. **Tomba2Edit parks names it could not place on
one shared address** (40 A00 names on 0x801467BC, 13 A04 names on 0x8013F6E4, ...): 133 names sit on addresses shared
by several names and are all dropped. Result: **USA 886 functions named, EU 885** (MAIN 451, A00 ~210, the rest a few
per overlay); 3 land mid-function in USA.

Function starts: of Tomba2Edit's 3935 unnamed `FUN_*` addresses, 3817 are function starts of our USA split; 118 are
not (MAIN 18, A05 18, A08 18, A04 11, ...): either Ghidra splits where splat does not, or Ghidra is wrong. Splat finds
more functions overall (7037 against ~4800 known to Tomba2Edit). Checking those 118 is open. Lines carry `// t2e` in `config/symbol_addrs_*.txt`; hand-made names never
do and are never overwritten. The 29 programs still rebuild byte-identical with the names.
Names in Tomba2Edit's style (`f_UpdateCircusSeesawLaunchedActor`) are kept as given; Psy-Q functions have their SDK names.

## Containers (from its parser)

- `TOMBA2.IDX`: 48 chunks of 0x800 bytes, one per "area" (load unit). Chunk header: u32 `img_start, img_end,
  dat_start, dat_end, count`, then `count` u32 pointers into the chunk's DAT range ("SDAT" entries); the last 0x700
  bytes of the chunk are a "trail" table of (start, end) DAT pairs (shared files every area also lists). A slot whose
  start equals the next one's is empty (9 on retail).
- `TOMBA2.DAT`: the files, untagged (no magic numbers anywhere); types found by shape: SMST (models), MDAT (level
  geometry + DRWA grid), SCLD (collision), DRWB (52x52 flag maps), BGMP (backgrounds), SPRT (sprites), TXTD / TXT1 /
  TXT2 (text), ANMP family (TANP, MDAP, ALFP, BETP, ALFD: animation tables).
- `TOMBA2.IMG`: per area, the VRAM as rectangular shards, each LZ77-compressed with only seven back distances (1, or
  the row above give or take 3 columns): byte = `amount<<3 | how`.

## Release 0.5.0 (reviewed 2026-11-24, commit b3fd4a6)

New since 1f0b0c6: level / event / NPC editors, character swap, warp destinations, an item scan of the NPC handlers
(`docs/npc-item-scan.md`), `game/native_decode.py` (a reader of handler code that says what it does in words) and
`game/decomp_view.py`, which shows Ghidra's C of a handler from `decomp/MAIN.EXE_US_DECOMP.c`. **That C export is
still not in the repo** (not shipped, so nothing to compare against), and `decomp/symbols_us.json` is unchanged: no
new function names (every engine routine the new code calls already has its `t2e` name here). Nothing in it changes
bytes, so it gives no matches; what it adds is meaning:

- Globals (USA addresses; not renamed here yet, the C uses `D_` names): `0x800BF80A` item-use flag, `0x800BF80B` the
  item Tomba is using, `0x800BF80E` Tomba's cutscene control, `0x800BF817` the current interior (`src_Interior`),
  `0x800BF83A` warp destination (u16: area << 8 | arrival index), `0x800BF844` the spawned pickup, `0x800BF854` the
  linked door, `0x800BFAB4` the inventory table (a byte per item id), `0x800A54A8` warp spawn coordinates (a pointer
  per area), `0x800A55B0` section base index per area, `0x800A2B84` section name pointers, `0x800ECF58` the file
  table (a pointer per file id), `0x800A3FA8`.. the costume body tables (Tomba, Squirrel 0x800A4030, Wing 0x800A40C8,
  Pig 0x800A4160, Pig Robes 0x800A41E8, Invisible 0x800A4270).
- The NPC skeleton (AGENTS.md "Round 10 / 11 forms") in words, from Tomba2Edit's generated talker handler (a copy of
  A00's 0x80121978): `a[4]` phase 0 init / 1 run / 3 release (`func_8007A624`); init builds the multi-part model
  (`f_InitializeMultiPartActorModel` with the file table entry), starts animation 0, sets the talk box (+0x80..0x86),
  scale (+0xB8..0xBC), yaw (+0x56), `a[0] = 9`; run starts the script (`f_InitializeActorScript`), `a[5] = 1` while it
  runs, `a[0x70] == 255` when it is done, then animation, render queue, transforms and `a[0x2B] = 0`. These are
  comments in include/actor.h (`T2E`).
- Item routines: give 0x8004D4C4 / 0x8004D4F4 / 0x8004D338, take 0x8004D604 / 0x8004D650 / 0x8004D688, pickups
  0x8006FB0C / 0x8006FF10 (already named).

## Review 2026-12-25 (commit a22ada7, MIT)

- License: MIT, Copyright (c) 2026 SiergiejW. Anything copied from it must keep that notice (THIRD_PARTY_NOTICES.md).
- It now bundles a source snapshot of this repository (`decomp/2Tombi2Decomp.zip`, our commit 283a67e) to show C next
  to its Ghidra export: no new C for the functions still pending here.
- `decomp/symbols_us.json`: 5138 entries (1136 real names). Against our configs: 1111 equal, 13 addresses we had not
  named, 11 different. Imported 8 (all MAIN library internals): f_TransferImageToVram 0x80082734,
  f_TransferImageFromVram 0x80082970, f_ResetGpuBackend 0x80083214, set_alarm 0x800834A0, f_CheckGpuTimeout 0x800834D4,
  f_ProbeGpuRevision 0x80083618, memset2 0x80083AF8, f_InitializeCdHardwareAndVolume 0x80089930 (files, main.yaml and
  callers renamed; build 29 / 29, port 200 / 6000 frames unchanged). Not imported: `main` 0x80050B08 (would clash with
  the port's host `main`), `SSSTART_OBJ_0` (a section label), `copFunction` and `f_UpdateDialogueTextAnimation`
  (not function starts of our split), A0A `f_UpdateEvilPigBagOfferingSequence` 0x8010E7A4 (glabel func_8010E7A4: open).
- The 11 different names (e.g. MAIN 0x8007C654 / 0x8007C688 Berry-nuts vs Ice-candy glyphs swapped, A08 0x8013036C /
  0x80130424 clamshell pair swapped, MAIN 0x80074AF0, 0x80075D24, 0x8007ADD0, A0F 0x8010D394 / 0x8010DD30, MAIN
  0x8007C3CC, 0x8007C780) keep ours: 0x80074AF0's matched C is a sound-handle stop, not its "directional stereo
  volume", so its newer names are not reliably better. Check the others against the C before renaming any.
- `decomp/builds/*.json`: USA -> build maps for EU, ES, FR, DE, IT, JP retail, JP and US demos, prototypes 0928 and
  1111 (code runs per image; 933-946 K words mapped for the retail builds). Only EU is used here (`import_names.py
  --eu`); the others are the starting point if those versions get configs (`tools/gen_configs.py --out config/<ver>`).
- Its `docs/` describe formats and game logic useful for naming fields and for the port: `npc-events.md` (the
  script command table with handler names and actor field use: state +0x04..+0x06, dialogue selector +0x7A, rest
  animation +0x7B, camera block 0x800E8008), `collision-editing.md`, `anmp-sequences.md`, `warp-destinations.md`
  (pipe destination +0x74 / +0x76), `npc-item-scan.md` (src_LastUsedItem 0x800BF80B), `skip-intro.md`,
  `version-support.md` (layouts of all builds), `disc-images.md`. Its FMV playback (intro / ending) is for the
  port's video work.

## Names imported 2026-12-31 (commit 3f57375, MIT)

- `scripts/ghidra/function_names.tsv` (program, address, name, reason) gave the names of the 2817 game functions that had none here,
  each compared with the matched C first. These 61 keep another name here, because of what the code does (or, for the three
  `DrawOverlayGt3Batch` / `ClassifyActorCylinderContact` ones, because the name was taken):

| Program | Address | Tomba2Edit | Here |
|---|---|---|---|
| a00 | 0x8010DFD8 | f_ClassifyActorCylinderContact | f_ClassifyRotatedActorCylinderContact |
| a02 | 0x8010BEBC | f_UpdateTinyTombaTalkToNpc | f_UpdateTinyTombaWalkToInteraction |
| a02 | 0x8010C8E4 | f_WalkTombaToFixedSpot | f_UpdateTombaCureScene |
| a02 | 0x8010E3D8 | f_UpdateTinyTombaClimbPath | f_UpdateTinyTombaHatchLadder |
| a02 | 0x80117BCC | f_QueueRenderOnly | f_UpdateDoorOpeningWrapper_80117BCC |
| a02 | 0x80117BEC | f_QueueRenderOnly_80117BEC | f_UpdateDoorOpeningWrapper_80117BEC |
| a04 | 0x801139F4 | f_UpdateTombaShedPropSequence | f_UpdateTombaRanchSceneSteps |
| a04 | 0x801149B8 | f_UpdateTombaIceSlideJump | f_UpdateTombaIceSlideSteep |
| a04 | 0x801150C4 | f_UpdateTombaIceSlideSteered | f_UpdateTombaIceSlideOnBelly |
| a04 | 0x80121FB8 | f_UpdateRollingStoneActor | f_UpdatePushedOffBlockActor |
| a04 | 0x8012296C | f_UpdateZippoActor | f_UpdateHolyTreeActor |
| a04 | 0x80126A20 | f_UpdateRanchPigRunAndTurn | f_UpdateRanchPigJumpAttack |
| a05 | 0x8010F304 | f_WalkTombaThroughScriptedDrop | f_UpdateTombaRestUntilHealed |
| a05 | 0x80126AB4 | f_EmptyFunction | f_DoNothing |
| a05 | 0x8012950C | f_QueueRenderOnly | f_UpdateDropInEntranceSequenceWrapper |
| a05 | 0x80129924 | f_InitializeRanchHandActor | f_SpawnRanchHandHeldPropActor |
| a06 | 0x80110F28 | f_SetForestQuestStepByPosition | f_SetAreaSectionByPosition |
| a06 | 0x801145EC | f_QueueRenderOnly | f_UpdateDonglinTombaSwimmingWrapper |
| a06 | 0x801197C0 | f_ShowUnscaledModel | f_ShowTimedFrameSprite |
| a06 | 0x80119974 | f_ShowTimedFrameSprite | f_ShowUnscaledModel_80119974 |
| a06 | 0x801205E8 | f_QueueRenderOnly_801205E8 | f_RunCryingDoorMode0Or12EntranceSequenceWrapper |
| a06 | 0x8012070C | f_QueueRenderOnly_8012070C | f_RunLaughingDoorEntranceTransitionWrapper |
| a06 | 0x8012072C | f_QueueRenderOnly_8012072C | f_RunCryingDoorEntranceTransitionWrapper |
| a06 | 0x8012074C | f_QueueRenderOnly_8012074C | f_UpdateInteriorEntranceDoorTransitionWrapper_8012074C |
| a06 | 0x8012076C | f_QueueRenderOnly_8012076C | f_UpdateInteriorEntranceDoorTransitionWrapper_8012076C |
| a06 | 0x80122E00 | f_UpdateDoorHintInState0 | f_RunSwitchActivationCutsceneInState0 |
| a06 | 0x80136C10 | f_UpdateKomaPigForestState0_1 | f_SpawnKomaPigForestHandsActor |
| a07 | 0x8010E864 | f_UpdateTinyTombaTalkToNpc | f_UpdateTinyTombaWalkToInteraction |
| a07 | 0x8010F28C | f_WalkTombaToFixedSpot | f_UpdateTombaCureScene |
| a07 | 0x80110A30 | f_UpdateTinyTombaClimbDownObject | f_UpdateTinyTombaClimbLadder |
| a07 | 0x80119418 | f_UpdateCircusVillagerWomanState1_2_7 | f_SpawnWomanHeldItemActor |
| a07 | 0x8011A83C | f_QueueRenderOnly_8011A83C | f_UpdateCircusInteriorEntranceTransitionWrapper_8011A83C |
| a07 | 0x8011A85C | f_QueueRenderOnly_8011A85C | f_UpdateCircusInteriorEntranceTransitionWrapper_8011A85C |
| a07 | 0x8011A87C | f_QueueRenderOnly_8011A87C | f_UpdateCircusInteriorEntranceTransitionWrapper_8011A87C |
| a07 | 0x8011A980 | f_QueueRenderOnly_8011A980 | f_UpdateCircusInteriorEntranceTransitionWrapper_8011A980 |
| a07 | 0x8011A9EC | f_QueueRenderOnly_8011A9EC | f_UpdateCircusInteriorEntranceTransitionWrapper_8011A9EC |
| a07 | 0x8011AAFC | f_QueueRenderOnly_8011AAFC | f_UpdateCircusInteriorEntranceTransitionWrapper_8011AAFC |
| a07 | 0x8011AB1C | f_QueueRenderOnly_8011AB1C | f_UpdateCircusInteriorEntranceTransitionWrapper_8011AB1C |
| a07 | 0x8012A9DC | f_TakeSixteenPigBallsScriptStep | f_TakeTenPigBallsScriptStep |
| a07 | 0x8012C7E0 | f_DrawOverlayGt3Batch | f_DrawOverlayGt3Batch_8012C7E0 |
| a08 | 0x8010F47C | f_QueueRenderOnly | f_LandTombaOnObjectAnyHeightWrapper |
| a08 | 0x80112BCC | f_UpdateTombaWaterHazard | f_UpdateTombaTempleCaught |
| a08 | 0x80120848 | f_UpdateTinyMouseState1_2 | f_UpdateFirstGameSaveStoneState1_2 |
| a08 | 0x80120998 | f_UpdateTinyMouseState1_3 | f_UpdateFirstGameSaveStoneState1_3 |
| a08 | 0x80120BC8 | f_UpdateTinyMouseActor | f_UpdateFirstGameSaveStoneActor |
| a08 | 0x80122C70 | f_InitializeGeyserActor | f_SpawnGeyserTopPlatform |
| a08 | 0x801247C4 | f_UpdateFlyingSpikerState2 | f_SpawnFlyingSpikerSpikeActor |
| a08 | 0x80129760 | f_ShowTimedFrameSprite | f_ShowUnscaledModel |
| a08 | 0x8012C8AC | f_ResetCameraScriptStep | f_SpawnTempleQuestPropType5ScriptStep |
| a08 | 0x80138398 | f_InitializeCrabActor | f_SpawnCrabSpikeActor |
| a08 | 0x8013900C | f_QueueTemplePigWhenVisible_8013900C | f_QueueSpikerWhenVisible |
| a0a | 0x80118C8C | f_UpdateAreaEffect06State1 | f_SpawnVolcanoRockActor |
| a0d | 0x80117378 | f_UpdateEarthEvilPigDetachedPartsState1_2 | f_SpawnFallingStalactiteActor |
| a0e | 0x8010B3E8 | f_QueueRenderOnly | f_UpdateTombaSwimmingWrapper |
| a0f | 0x801175B8 | f_EmptyFunction | f_DoNothing |
| a0k | 0x8010CD70 | f_UpdateTinyTombaTalkToNpc | f_UpdateTinyTombaWalkToInteraction |
| a0k | 0x8010D750 | f_WalkTombaToFixedSpot | f_UpdateTombaCureScene |
| a0k | 0x8011014C | f_UpdateApLockedBlockActor | f_UpdateAdventurersChestActor |
| a0l | 0x8010AA4C | f_DrawOverlayGt3Batch | f_DrawOverlayGt3Batch_8010AA4C |
| main | 0x8007413C | f_UpdateAdventurersChestState1_3 | f_SpawnAdventurersChestItemActor |
| main | 0x8007AC6C | f_ClearRuntimeBlock80100660 | f_ClearPauseMenuState |
