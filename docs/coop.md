# Local pair, 2026-12-15 — Path + Picture

Decision: run two actor turns inside one C level tick. No cartridge patch, no second world. Default off (`[Coop] Enabled = Off`; `--coop` overrides). Use a normal single-player file. Seat 1 navigates, pauses and saves. Seat 2 joins in gameplay. Do not enable the alternating-turn machinery. World progress, coins, midpoint, clock and lives are shared. Each actor owns power, reserve and movement. Only campaign progress goes to normal SRAM. Side state is transient; do not promise co-op snapshot compatibility.

## Prior art checked

* [Legacy provenance](https://github.com/mstan/SuperMarioWorldRecomp/blob/b6a47dc/recomp/coop/README.md), `title-coop.json`, `docs/legacy-ips-coop.md`, `recomp/coop/bank90.cfg`: a binary delta from a user-supplied archive of the [full hack](https://romhackplaza.org/romhacks/super-mario-world-2-player-co-op-hack-snes/) by Bloony Fox and NesDraug based on Noobish Noobsicle's work. Not established as a Central download. Requires an exact 512 KiB input, expands to 1 MiB in memory, its own generated dispatch, 4:3, separate saves, multiplayer pending qualification. Not stackable with an already edited cartridge.
* [Original author's ASM and notes](https://github.com/rhelmot/smw-coop) explain the lineage. Verified in mstan's IPS records: $009322 jumps to $90803D; $9080BE loads index $0F65 and checks sprite state $14C8,x and marker $1528,x == $75. The expansion references $0F63, $0F66, $0DB9 and $0DA3. Thus P2 occupies a normal sprite slot. The following details are from the ancestor, not a claim every edit survived: second pad copies at $0DA3/5/7/9, packed power/carry/duck at $0DB9, platform in $0F60, private pose/timers in sprite tables, separate graphics pointers $0F42+, custom per-sprite and object cases marked WIP. $0F63 packs active/inactive/bubble/dead pairs; $0F66 times return. Separate lives, fireballs, item drop hook; not evidence of independent reserves. OW OAM and palette hooks; no evidence of independent map travel. Scroll hack at $00F878, P2 climb/sprint scrolling on task list, not proof of a midpoint camera. `simjack.asm` forces 1-ups instead of mounts. Do not assume full-hack mount support.
* GitHub repo searches (smw coop/multiplayer/simultaneous, super mario world co-op) found no other relevant independent patch. Central's `ajax.php?a=getsectionlist&s=smwpatches` name queries for co-op, coop, simultaneous and multiplayer returned no hits; the regular page required verification. Neither the legacy hack nor rhelmot has an identified redistribution licence. mstan also has a **different**, experimental native mod (`docs/NATIVE_COOP.md`, PolyForm Noncommercial 1.0.0 at repo root): actors, contact arbitration, guest hooks, separate storage and deferred edge cases. No code, patch or graphics imported from these projects.

## Engine boundary at d2dc199

`variables.h` has no contiguous actor. $15–18 are two button bytes and edges for ONE actor, not two controllers. Pad copies $DA2–9 come from the two 12-bit lanes in main.c. Power $19, state/air/duck/climb/swim/facing/blocked $71–77, speed $7A–7D, screen $7E–81, pipes $88–89, collision and XY $90–97, prior XY $D1–D4, reserve $DC2, fractions $13DA/DC, pose $13E0, carry $1470/$148F, hurt $1497, mount $187A. $DB2/3 select alternating mode/current identity, not concurrent physics.

| Strategy | Cost |
|---|---|
| Rewrite as struct | `player_` on 842 lines of bank 00, 296 in 01, 160 in 02 and 61 in 03 alone. Aliased timer loops, address arithmetic and ROM comparison make a broad rewrite risky. |
| Swap an explicit allowlist | Reuse physics and collision; risk missing a field. Restore P1 between calls. Never swap the entire WRAM, blocks, sprite tables, score or camera. Verify independence with opposing inputs. |

`GameMode14_InLevel` ($00A1DA) scrolls, draws, snapshots XY, runs $00C47E, normal sprites then bank 02. Run `GameMode14_InLevel_HandlePlayerState` twice but world counters once. `PlayerState00` → `HandlePlayerPhysics`, `HandlePlayerLevelColl` → `RunPlayerBlockCode` handle terrain. For normal sprites select the nearer actor for each `ProcessNormalSprites_HandleSprite` so the response following `CheckPlayerToNormalSpriteCollision` sees the same actor. P1 wins ties. Pin held objects and the one shared mount to the owner until released. Cost: not simultaneous double hits; special platforms, extended hazards and bosses need separate checks. Keep `SmwScreenShape_WantMineOnly`'s margin latch; request C-only also during co-op, never disable stock checks when off.

Use native camera scroll with a bounded midpoint and a catch-up rule at separation, not an unbounded leader or a zoom. Avoid pushing a player through terrain. On lethal contact remove the victim temporarily, return small at the surviving partner with grace; both down uses normal death. First pipe/door takes both; use one transition and reunite at entry. One shared goal sequence. Preserve powers and reserves across rooms. Render the second actor from its own `PlayerDraw` pose and palette, not the last DMA's tiles. Product mode: use the existing status bar and palette, compact P2 readout alongside P1; no new panels or floating labels obscuring blocks. Check empty/full reserves and both edges from native to wide.

## Gates

First split oversized hook hosts without behavior changes. Spike on aka: two scripted lanes from YI1, terrain and normal enemy contacts, recovery, movement and HUD at phone shape, photos and video. Candidate only after that: test rules above, off replay RAM and pixels vs base and self, timers, suite, save-copy byte checks, startup and live shape ladder per proof.md. Queue exclusive fps comparison with integrator. Device proof through launcher after go-ahead. No data or captures in Git.

## Audit of writes outside the actor fields (spike)

With `SMW_COOP_TRACE=1`, lines starting `pair` give level tick, both XY pairs, held keys, wait counts and FNV-1a hashes of the complement of `fields[]` before/after the partner turn. Hex offsets between the hashes are changed bytes, not all writes. This is diagnostic, not an assertion that shared state never changes. For the opposing input, first enemy and turn-block routes, these are the reviewed exceptions:

| WRAM | Ownership and lifetime |
|---|---|
| $8D, $8F | Shared collision scratch. `HandlePlayerLevelCollision` initializes these from the active ground and air flags before testing tiles. $8E is likewise derived per layer. Ground/air flags themselves are private. |
| $98, $99, $9A, $9B | Shared lookup scratch (two words). `GetPlayerLevelCollisionMap16ID_WallRun` computes Y and X for each probe. The bounce spawner in bank 02 copies both words to the allocated sprite. Subsequent frames read the sprite coordinates, not the initiating player's probe. |
| $1693 | Shared current Map16 tile low byte loaded for the probe. This is not the original tile to put back. |
| $169C, $16A4, $16A8, $16AC, $16B0, $16B4 | Shared bounce slot 3: type, Y/X low and high, Y speed. The tile belongs to the world. |
| $16C4, $16C8, $16D0, $16D4, $16DC | Shared slot 3 replacement tile, countdown, type and hitbox X/Y low. |
| $18D1, $18FB | Shared slot 3 spinning turn-block despawn timer and interaction timer. These must tick once. |
| $1DFA | Shared sound channel 2 request. Swapping it away would mute the second jump. |

No persistent private field found in those differences. A new address needs a producer/consumer check; do not suppress an entire page. The hash excludes sprite turns, and does not detect writes restored before the end of the call. The `--p2-keys` harness mode is for input isolation, not proof of SDL hotplug or physical seat assignment.
