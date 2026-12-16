# Two-seat lockstep (Linux spike)

Use the `local/netplay` notae flake under `games/return-to-dinosaur-land/flake` with `--override-input smwsrc github:recompithecus/reditus/<full-commit>`. It builds with `-DNETPLAY`, OpenSSL, json-c and the shared C ABI of Tailcat v0.8.0. Plain Make builds without the flag keep offline play only. Run from two independent, set-up game directories. No launcher integration.

```sh
smw --netplay host --netplay-delay 3
smw --netplay join 192.168.1.5:27886 --netplay-delay 3

smw --netplay-transport tailcat --netplay host
smw --netplay-transport tailcat --netplay join "$INVITE"
```

UDP (default) binds IPv4 port 27886 on all interfaces. For simultaneous runs give each pair a distinct UDP port (1–65535), e.g. `--netplay host:29531` and `--netplay join 127.0.0.1:29531`. Use only with trusted peers on a restricted network. There is **no authentication or encryption** in UDP; the first valid hello selects the peer, which receives a copy of the save. Tailcat instead uses an encrypted tunnel with relay rendezvous. `NP_TAILCAT_SERVER_CONFIG` can supply server JSON. The host creates `netplay.invite` (0600, refuses overwrite). Transfer this bearer secret privately, delete the file after use and never commit it. The join argument may be visible to other local users. No discovery or public matchmaking.

Each machine runs the game, including co-op, independently. Use local **Player 1** controls on both. Host drives Mario (P1), guest drives Luigi (P2); the second local pad is ignored. Use the host to navigate the title, files and map. `--netplay-delay` (0–30 frames) sets a minimum, not a fixed delay. The larger request wins; omit for automatic. The first D frames are neutral. An input sampled before logic step F is used on F+D. Both machines must have both inputs to advance. The host also samples the music acknowledgement port, the one audio callback value that feeds back into RAM. It travels with its pad, so this feedback is delayed too. Audio output is not synchronized.

## What is shared

| Feature | Rule |
| --- | --- |
| Build, assets, ROM, delay | Require the same protocol version, full source revision, simulation build flags, asset and ROM SHA-256 and agree the delay before step zero. The pinned flake generates `src/netplay_build.h` from the source input and build flags. The local executable SHA-256 is logged, not compared. x86_64 and aarch64 peers can play together; checkpoint mismatches still stop play. |
| Co-op, view | Force co-op. Seal `[Coop] CatchUp` (Bubble by default, Warp for instant recovery). Markers is a local display switch, on by default. Each peer marks the remote seat at its own picture edge. Both peers advertise their startup logical view. Seal the maximum width and maximum height for sprite activation, loading, erasure and co-op bounds. Each renderer uses its own integer scale, aspect and HUD. The local view slides at level edges around the same shared camera. In levels, resize up to the sealed area; center and pad beyond it. The overworld border always uses the local window as in solo Fill, even after resizing beyond the seal. This avoids a window change affecting gameplay or requiring a new agreement. At less than 1× the existing centered clipping rule applies. |
| SaveAfterLevel, Retry, SkipTally, SkipIntro, ExitAnywhere | Sealed at launch; both values must match for each. SkipTally's extra logic steps also pass through the input barrier. |
| Extend Y, no sprite limits, new renderer | Conservatively sealed. |
| Rewind, Continue, SkipSeenMessages, MapSpeed | Disabled; map speed fixed to 1. |
| Companion port, writes and settings | Disabled, including reads. |
| Collectibles | Host-only, opt in with `--collect-coins Vanilla --collect-banner On --collect-hud On`. The host can also draw Marks. Ghost, Hidden and Found requests become Vanilla: no tile removal, respawn, or game counter patches. Each newly observed coin or map exit is written to the host `.collect` without forcing a game save. `exit XX` records an observed overworld event number (hex), never an instruction to unlock an exit. Existing file-slot and erase rules apply. |
| Checklist, tracker, play time, achievements | Disabled. No sidecar-dependent rules. Only host may access `.collect`, `.qol` and SRAM. The host sends the complete initial SRAM with size and SHA-256; guest applies it in memory before boot. No sidecar transfer. |
| State slots, replay keys, autosave, playthrough recording, turbo, cheats, emulator pause, native toggle | Disabled. In-game Start is a normal delayed input, not a local simulation pause. |
| Options | Press X while standing on the map or in the game's pause. The menu consumes only this peer's pad before transmission. Simulation continues. CRT, HUD/hide groups, volumes and mono are session-local. Other rows remain visible but cannot be changed. No ini write. |
| Smooth motion, window, CRT, HUD style, audio | Local presentation. Choose motion at launch. Volume keys and window commands are local. |
| Test aids | Reject `SMW_TEST_*`. A separate `-DNETPLAY_DIAGNOSTICS` build permits `SMW_NET_FLIP=N` to flip one guest score bit after step N for the fault test. |

## Protocol and checks

Ported from `vegas-dream-recomp` 370e9a3, `port/recipe/`. The adapters see bounded opaque datagrams only. A worker isolates blocking Tailcat I/O from the SDL loop. Each session uses random nonces with echoes. Save transfer is sequential with offset acknowledgements. Live packets repeat the last 64 inputs, enough for both peers' maximum lead plus delay. No prediction or rollback. A missing input stalls both machines rather than dropping a logic step. A peer slower than 60 fps stalls both. At 60 Hz or above the interpolating presenter only attempts a second catch-up step when two remote inputs are already buffered. Otherwise a late packet can turn into two blocking steps on every refresh. Startup expires after 120 seconds; a blocked step after 10 seconds.

Every 120 completed steps, compare SHA-256 of work RAM, SRAM and private co-op actor, lifecycle, held-sprite and tick state asynchronously. Continue admitting steps only with both inputs. Each packet carries the newest two checkpoints. Compare in sequence as soon as both digests exist. At N+D, block before sampling if N remains missing: both wait reports are needed to choose the next delay. The peer timeout still applies. A mismatch reports both the offending checkpoint and the local stop frame. `hash_stalls` counts deadline waits, including short ones. A normal close is not a transport failure. This is a divergence detector, not a complete emulator snapshot. Check lines report cumulative waits of at least 16 ms and their total duration. A mismatch stops play and names the checkpoint. Rejoin is deferred: existing snapshots do not save all private actor state. A safe implementation needs a versioned checkpoint, both input streams including music feedback since that checkpoint, and a verified catch-up barrier.

Measure input waits separately from video proof. Run the same route and windows with `SMW_FRAME_LOG=frames` on both peers and the harness recorder **off**. A slow present on one peer can exhaust the other peer's input buffer even at low RTT. Compare the waiting peer's `netplay: wait` frames with the other peer's frame intervals (column 3 in ms; column 6 is present with motion interpolation off). Record video in a separate run; do not tune delay from capture stalls.

For repeatable tests log `SMW_NET_RECORD=pads SMW_RAM_HASH_LOG=hash` on each peer. Each line of `pads` contains two packed 12-bit pads and a separate audio byte in hex. From the same initial save, settings and a view equal to the sealed active area run a single process without `--netplay` with `SMW_NET_REPLAY=pads SMW_RAM_HASH_LOG=solo`. Stop before EOF (EOF stops with a diagnostic). Compare hashes over the common prefix; compare checkpoint digests too. Use scratch copies of saves. Never share saves or invites as test artifacts.


### Link timing

During the countdown the host times 24 echoed probes. LINK displays p95 in ms. Initial D is `ceil((p95/2 + 4) / 16.7) + 1`, clamped to 2–12, then raised to either explicit floor. Every 120 steps both checkpoints include the count of input waits lasting at least 16 ms in that window. Three or more on either seat shows SLOW LINK for about three seconds and raises D by one (automatic ceiling 12). Three successive zero-wait windows reduce D by one, never below the negotiated start. Both apply at N+D. To grow the queue, repeat the preceding input once. To shrink it, keep published inputs intact and merge this pad with the next sample. This can stretch a held button or combine transitions for one step. No simulation frames are dropped.
