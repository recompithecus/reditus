# Companion port: wire contract

Proto `0`. An in-process server for a second-screen companion (a tracker, a live map), modelled on the
companion hook built for the Metroid Dread lab (`lab/dread-second-screen`, `docs/companion-hook-contract.md`):
same framing, same read semantics, plus game state and guarded writes. Code: `src/companion_proto.c` (format),
`src/companion_port.c` (server), `src/smw_qol_companion.c` (the game side).

## Turning it on

`[Enhancements] CompanionPort = On` (or `--companion-port`). Off by default. Writes need also
`CompanionWrites = On` and a client that asks (below). The game's stderr says
`companion: listening on <path> (writes off|allowed after unlock)`.

## The socket

| Item | Value |
|---|---|
| Path | `$XDG_RUNTIME_DIR/reditus/<title>.sock` (`smw.sock`) when `XDG_RUNTIME_DIR` is set; the folder is made with mode 0700. Otherwise `saves/<title>-companion.sock` relative to the game's folder |
| Type | `AF_UNIX`, `SOCK_STREAM`, file mode 0600 |
| Who may connect | the game's own user and root (`SO_PEERCRED`); others are closed at once |
| Clients | 8 |
| TCP / network | none yet. Planned (portability.md): the same messages on TCP, 127.0.0.1 or the LAN, with pairing: a short code shown in the game's toast, entered once in the client, then a stored token, limited attempts. `SO_PEERCRED` cannot gate TCP, so TCP never starts without pairing |

## Framing

Both ways: a 4-byte little-endian length `L`, then `L` bytes of one JSON object (UTF-8). Client messages are at
most 65,536 bytes (`too_large` closes the connection). Numbers are non-negative integers below 2^53.

## Messages

The server speaks first:

```json
{"type":"hello","proto":0,"runtime":{"name":"reditus"},
 "game":{"title":"smw","wram":8257536,"sram":7340032,"sram_size":2048},
 "caps":["read","state","subscribe","write"],"topics":["collectibles"],"writes":"locked",
 "limits":{"max_message":65536,"max_ranges":64,"max_read_bytes":131072,"max_write_bytes":256,"max_clients":8}}
```

`caps` has `write` and `writes` is `"locked"` only with `CompanionWrites = On`; otherwise `writes` is `"off"`.
A client that does not know `proto` disconnects. Unknown fields are ignored on both sides.

Every request has a client-chosen `id`, repeated in its answer. Each request waits for the game's main thread and
is answered between two frames; `frame` is the number of the game frame just finished, so every byte of one
answer comes from that one frame. While the game is paused from the keyboard (snesrev's Pause), requests wait.

| Request | Answer |
|---|---|
| `{"type":"read","id":1,"ranges":[[8261054,1],[8257536,256]]}` (1-64 ranges, 128 KiB in all; SNES bus addresses: WRAM `$7E0000-$7FFFFF`, cartridge RAM from `$700000`) | `{"type":"read","id":1,"frame":4512,"results":[{"ok":true,"data":"<base64>"},{"ok":false,"error":"unmapped"}]}` |
| `{"type":"state","id":2}` | `{"type":"state","id":2,"frame":4512,"mode":14,"level":41,"file":0,"lives":5,"coins":3,"power":0,"exits":{"found":3,"total":59}}`: game mode `$0100`, overworld level `$13BF`, save file `$010A`, lives (shown), coins, power-up `$0019`, exits found (`$1F2E`) and the total (the collectibles' catalogue) |
| `{"type":"unlock_writes","id":3}` | `{"type":"unlock_writes","id":3,"ok":true}`. The first unlock of a game session copies `saves/<title>.srm`, `.collect` and `.qol` to `saves/companion-backup/<unix time>/` first; a failed copy refuses (`"ok":false,"error":"backup_failed"`). Without `CompanionWrites`: `"ok":false,"error":"writes_disabled"` |
| `{"type":"write","id":4,"writes":[[8257555,"AQI="]]}` (WRAM only, 256 bytes in all; only after this connection's unlock, else error `writes_locked`) | `{"type":"write","id":4,"frame":4513,"ok":true}` after the bytes were written between two frames. Each write is appended to `saves/companion-writes.log` (time, frame, address, bytes) and recorded in the replay log, so the ROM cross-check runs both sides from the written RAM |

Errors: `{"type":"error","id":N,"error":"bad_json|bad_range|unknown_type|writes_locked|busy|too_large"}`.

## Collectibles' tracker

The collectibles tracker is a client of this port: the port registers `CompanionPort_Publish` with
`SmwCollect_SetTrackerPublisher`, and with `[Collectibles] Tracker = On` each changed checklist state goes to the
clients that sent `{"type":"subscribe","id":N,"topic":"collectibles"}` (answer
`{"type":"subscribe","id":N,"ok":true,"topic":"collectibles"}`) as
`{"type":"event","topic":"collectibles","data":<the tracker's JSON, as in its log line without the frame>}`.
Up to 16 events wait per client; a slower client loses the oldest. The tracker's log file stays as it was.

## Settings

The port is a client of the game's settings service (`src/smw_settings.c`), the same one the in-game options menu
uses: one registry (`src/settings_registry.c`), one apply path, one change event. Every setting of the options menu
(ScreenShape, MotionInterpolation and the `[Enhancements]`, `[Collectibles]` and `[Coop]` keys) is there.

| Item | Rule |
|---|---|
| Permission | `settings.list`, `settings.get` and `subscribe settings` need nothing more than the socket. `settings.set` needs `[Enhancements] CompanionSettings = On` (hello: `"settings":"on"`, cap `"settings.set"`; otherwise `"settings":"read_only"` and error `settings_locked`). It is separate from `CompanionWrites`: a setting change is validated, a memory write is not |
| Keys | `Section.Key`, as the ini names them: `Graphics.ScreenShape`, `Enhancements.Crt`, `Collectibles.Coins`, `Coop.Enabled`; the HUD groups are `Enhancements.HudHide.Lives` … `.YoshiCoins` (one ini key, `HudHide`, holds the seven) |
| Values | bool: `true`/`false` (also `"On"`/`"Off"`); enum: one of `values` (any case); int: a number from `min` to `max` |
| Applies | `now`, `next_level` (the level in play keeps the old value) or `restart`. A change that waits is `"pending":true` until then |
| Persistence | a port change applies and sends its event at once; it is written to the config file the game read (`smw.user.ini`, `--config FILE` or `smw.ini`) when no other change came for 1 s, when the menu closes or when the game exits: one write per burst (a dragged slider), each key once with its last value, every other line kept. The menu writes when it closes |
| Timing | requests are answered between two frames on the game's thread; a change made while the game waits (the menu open, paused) is answered and applied at once all the same, as the menu's are |

Messages (one JSON object per length-prefixed frame; shown here as JSON lines):

```json
{"type":"settings.list","id":1}
{"type":"settings.list","id":1,"settings":[{"key":"Enhancements.SaveAfterLevel","type":"bool","page":"PLAY","label":"SAVE AFTER EACH EXIT","default":false,"applies":"now"},{"key":"Enhancements.MapSpeed","type":"int","page":"PLAY","label":"MAP WALK SPEED","default":1,"min":1,"max":4,"step":1,"applies":"now"},{"key":"Enhancements.Crt","type":"enum","page":"PICTURE","label":"CRT LOOK","default":"Off","values":["Off","Scanlines","Crt"],"applies":"now"}, ...]}

{"type":"settings.get","id":2,"key":"Enhancements.Crt"}
{"type":"settings.get","id":2,"values":{"Enhancements.Crt":{"value":"Off","pending":false}}}
{"type":"settings.get","id":3}
{"type":"settings.get","id":3,"values":{"Enhancements.SaveAfterLevel":{"value":true,"pending":false}, ...}}

{"type":"subscribe","id":4,"topic":"settings"}
{"type":"subscribe","id":4,"ok":true,"topic":"settings"}

{"type":"settings.set","id":5,"key":"Enhancements.Crt","value":"Scanlines"}
{"type":"event","topic":"settings","data":{"key":"Enhancements.Crt","old":"Off","new":"Scanlines","source":"port","applies":"now"}}
{"type":"settings.set","id":5,"ok":true,"frame":5120,"values":{"Enhancements.Crt":{"value":"Scanlines","pending":false}}}

{"type":"settings.set","id":6,"key":"Enhancements.CompanionPort","value":false}
{"type":"settings.set","id":6,"ok":true,"frame":5121,"values":{"Enhancements.CompanionPort":{"value":false,"pending":true}}}

{"type":"settings.set","id":7,"key":"Enhancements.Crt","value":"Sepia"}
{"type":"error","id":7,"error":"bad_value"}
```

Every change from any source (the menu, the port; the ini at start sends none) is one `settings` event with `key`,
`old`, `new`, `source` (`menu`, `port`) and `applies`. A Korri overlay can therefore show and change the options with
`CompanionSettings` alone, and stay in step with what the player does in the in-game menu.
