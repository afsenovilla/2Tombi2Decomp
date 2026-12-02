# Tomba! 2 research Ghidra database

The Tomba! 2 research group (**Tramontane, RiSNFoX and their Ghidra server team**) keeps an annotated Ghidra
database of the USA `MAIN.EXE` with every overlay (A00..A0L, CRD, DEMO, GAME as overlay spaces), and a smaller one
of the Japanese demo. On 2026-12-02 they gave permission to use their names, types and comments in this project
(MIT), with credit. Tomba2Edit's names (`// t2e`, docs/TOMBA2EDIT.md) are an older export of the same research: of
the 786 addresses both name, 761 agree.

Their workflow: names, types and comments are added by hand in a shared Ghidra server, and each plate comment says
what the code does with a stated confidence ("exact role unresolved", "exact mechanic unresolved" where it is not
known). Treat the names and comments as strong hints, not as proof: the matched C and the retail bytes decide.

## What came into the repo

| what | where | how many |
|---|---|---|
| function names | `config/symbol_addrs_<prog>.txt`, `// type:func ghidra` | 1544 new + 25 replaced (main 451 + 7, a00 274 + 6, a01 48, a02 42, a03 15 + 3, a04 78, a05 95 + 1, a06 106 + 1, a07 52, a08 113, a09 27 + 2, a0a 15, a0b 26, a0c 24, a0d 29, a0e 29, a0f 39 + 2, a0g 6, a0h 9 + 1, a0i 9 + 1, a0j 10, a0k 35 + 1, a0l 12) |
| data names | `config/symbol_addrs_<prog>.txt`, `// ghidra`; old `D_` names kept as aliases in `config/aliases_<prog>.ld` | 517 (main 234, a06 52, a05 27, a08 27, a02 26, a0f 22, a0k 20, a0c..a0e 16 each, a0a 15, a0b 15, a01 8, a00 7, a04 7, others 1-2) |
| structs and enums | `include/t2research.h` (generated; offsets checked with `offsetof`) | 48 structs, 5 enums |
| actor fields | `include/actor.h`: `GR:` comments (Tomba2PickupObject = our 0xC0 actor record, Tomba2PlayerActor = Tomba's 0x184 actor) | 39 offsets + 29 past 0xC8 |
| comments | `docs/ghidra_comments.tsv` (prog, address, name, kind, comment): plate, repeatable and function comments at named addresses | 5751 |

Not imported: their decompiler output (never committed), Psy-Q names (`IMPORTED`: ours stay), names at an address
that does not start a function of our split (519: Ghidra splits differently or the address is mid-function), data
names at an address our split has no `D_` label for (654: a new label would split a data blob), scratchpad names
(0x1F8xxxxx, 43: `config/scratchpad.ld` is shared by every program; they are in the comments tsv), 4 names that are
not C identifiers, and 42 names another symbol of the program already uses (a duplicate routine name, or library data
such as `GEnv`, `StRgb24`, `CChannel` that library C defines). CRD / DEMO / GAME only carry Ghidra's default names.
The JP demo database adds little (CD library labels, a few audio / animation structs) and was not imported.

## The tool

`python3 -I tools/import_ghidra.py DUMPDIR [--write] [--conflicts docs/ghidra_conflicts.tsv]` reads the dump and
rewrites the `// ghidra` lines of the symbol files (idempotent; it needs the split of the current build, `asm/`).
`--header include/t2research.h` and `--comments docs/ghidra_comments.tsv` regenerate the other two files. After
`--write`: a clean full build (`rm -rf build asm && python3 tools/build.py`): `sync_src` renames the `func_X` tokens
of the C; a replaced Tomba2Edit name is renamed in `src/<prog>/` by the tool itself. `tools/import_names.py` keeps an
address that a `// ghidra` line names.

Making the dump: Ghidra 12.1.2 with the [ghidra_psx_ldr](https://github.com/lab313ru/ghidra_psx_ldr) extension, the
`.gzf` export of their database (from the user, not in the repo), and the two scripts in `tools/ghidra/`:

    $GHIDRA/support/analyzeHeadless PROJDIR t2 -import MAIN.EXE_US_DECOMP.gzf -noanalysis -readOnly \
      -scriptPath tools/ghidra -postScript T2Dump.java OUTDIR -postScript T2Fields.java OUTDIR

(`OUTDIR`: functions.tsv, data.tsv, comments.tsv, types.h, types.tsv, fields.tsv; keep it outside the repo.)

## Conflicts (2026-12-02)

25 addresses where our name (all from Tomba2Edit) differed. Theirs is the newer revision of the same research, so
theirs was taken everywhere (`KEEP_OURS` in the tool is empty); several are swapped pairs (main 0x8001FAE0 /
0x80020868, a03 0x8010F1A0 / 0x8010F968, a00 0x8013989C / 0x8013A184) or generic Tomba2Edit names (`block`, `Door`,
`Guards`, `menu`). Psy-Q names they spell differently (`PadStartCom` for our `_padStartCom`, `start` for
`__SN_ENTRY_POINT`) are `IMPORTED` in their database and were not considered. Also in `docs/ghidra_conflicts.tsv`.

| program | address | ours (Tomba2Edit) | theirs (now used) |
|---|---|---|---|
| main | 0x8001FAE0 | f_ResolveTombaPlaneTransitionActorContact | f_ArmTombaFacingInteraction44 |
| main | 0x80020868 | f_ArmTombaFacingInteraction44 | f_ResolveTombaPlaneTransitionActorContact |
| main | 0x80055634 | f_TryStartTombaContactAction | f_ProcessTombaAttackInput |
| main | 0x80074A38 | f_SetSoundEffectHandleVolume | f_RefreshSoundEffectHandleLifetime |
| main | 0x80074AF0 | f_ComputeDirectionalStereoVolume | f_StopSoundEffectHandle |
| main | 0x80075D24 | f_RefreshSoundEffectHandleLifetime | f_SetCommonAudioMixTarget |
| main | 0x8007A624 | f_ResolveEffectEightByteStreamPayload | f_DestroyActor |
| a00 | 0x8010C5A8 | f_UpdateTombaInteriorEntry | f_UpdateA00TombaSurfaceContactEffectActor |
| a00 | 0x801168C4 | block | f_UpdateCrabBasketRewardFlight |
| a00 | 0x8012982C | f_InitializeTableDrivenInteriorEffect | f_InitializeWindmillInteriorRotorEffect |
| a00 | 0x8013989C | f_InitializeDryingRackControllerState | f_SpawnDryingRackContents |
| a00 | 0x8013A184 | f_SpawnStarShapedCogPickup | f_InitializeDryingRackControllerState |
| a00 | 0x801467BC | f_UpdateWindmillCollapseParticleActor | f_DrawOverlayGt4Batch |
| a03 | 0x8010F1A0 | f_SubdivideProjectedTrolleyQuad | f_DrawSubdividedTrolleyTexturedQuad |
| a03 | 0x8010F968 | f_DrawSubdividedTrolleyTexturedQuad | f_SubdivideProjectedTrolleyQuad |
| a03 | 0x8011185C | f_UpdateTrolleyCourseOverlayActor | f_RunTrolleyFinishMenuWorker |
| a05 | 0x80128A74 | Door | f_UpdateCryingDoorEntrance |
| a06 | 0x8013275C | Guards | f_UpdateTreasureHouseGuardActor |
| a09 | 0x8010BE20 | f_UpdateRemainingEvilPigStatueArrivalSequence | f_UpdateEvilFlamePigPlateDestructionPresentation |
| a09 | 0x8010DF68 | f_UpdateEvilPigInteriorEntranceDoorActor | f_PlayEvilPigDoorStreamedAudioSegment |
| a0f | 0x8010D394 | f_InitializeLastEvilPigCopiedWeaponProjectile | f_InitializeLastEvilPigCopiedWeaponActor |
| a0f | 0x8010DD30 | f_SpawnLastEvilPigCopiedWeaponProjectile | f_SpawnLastEvilPigCopiedWeaponActor |
| a0h | 0x8010C528 | f_UpdateStrengthTowerInteriorEntranceActor | f_PlayStrengthTowerStreamedAudioSegment |
| a0i | 0x8010C9AC | f_UpdateWisdomTowerInteriorEntranceActor | f_PlayWisdomTowerStreamedAudioSegment |
| a0k | 0x80110560 | menu | f_UpdateBerryNutsPauseMenu |
