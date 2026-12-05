# LogZ Configuration

> Automatically generated configuration reference.

Configuration is handled via a JSON file located at `$profile:dzo/logz/config.json`.
Changes require a server restart to take effect.

## Default Configuration

```json
{
  "version": "dev",
  "settings": {
    "instance_id": "",
    "level": "info",
    "events_mask": "names",
    "events": ["*"]
  },
  "file": {
    "file_name": "",
    "append": 0,
    "rotation_keep": 5,
    "buffer_size": 32,
    "flush_interval": 5
  },
  "filters": {
    "only_player_inventory_input": 1,
    "only_player_inventory_output": 0,
    "only_player_suicide": 1
  },
  "throttling": {
    "weapon_fire_ms": 250
  },
  "thresholds": {
    "hit_damage": 3.0,
    "hit_damage_vehicle": 15.0
  },
  "geo": {
    "world_effective_size": 0
  }
}
```

## Options [Config/DTO.c](./scripts/3_Game/LogZ/Config/DTO.c)

### Config

* **`version`** (`string`) = LogZ_Constants.VERSION -
  Internal configuration version. **Do not modify**.
* **`settings`** (`ref LogZ_ConfigDTO_Settings`) -
  General logging settings.
* **`file`** (`ref LogZ_ConfigDTO_File`) -
  File output and rotation settings.
* **`filters`** (`ref LogZ_ConfigDTO_Filters`) -
  Logic filters for specific events.
* **`throttling`** (`ref LogZ_ConfigDTO_Throttling`) -
  Throttling settings to prevent log spam.
* **`thresholds`** (`ref LogZ_ConfigDTO_Thresholds`) -
  Damage thresholds for hit events.
* **`geo`** (`ref LogZ_ConfigDTO_Geo`) -
  Geographic coordinate settings.
* **`quiet_zones`** (`ref array<ref LogZ_ConfigDTO_QuietZone>`) -
  Spheres in which almost all event logging is switched off (endgame fights,
  where the volume of shots, hits and explosions causes server lag). Empty
  by default: nothing is muted. Inside a zone only player kills/deaths,
  connects/disconnects, chat, admin lines and the `zone.in` / `zone.out`
  events of the zone are still written.

### Settings

* **`settings.instance_id`** (`string`) -
  Overrides the Instance ID. By default, this is detected automatically from
  serverDZ.cfg instanceID, or uses gamePort/steamQueryPort if instanceID is
  undefined or zero. Used for log file naming.
* **`settings.host_name`** (`string`) -
  Overrides the Host Name. By default, attempts to obtain it automatically.
  In some environments, reading the host name may be limited and
  unavailable. You can use this if you want to explicitly override the host
  name.
* **`settings.level`** (`string`) = "info" -
  Minimum severity level for logging. Values: `trace`, `debug`, `info`,
  `warn`, `error`, `fatal`, `off`. Default is `info`.
* **`settings.events_mask`** (`string`) = "names" -
  Which events are logged: `names` (the default) uses the `events` list
  below. Legacy form, kept for existing config files: letters A..Z or a
  decimal bitmask of the first 31 events (see the reference table). A legacy
  value reaches no event added later. `-1` (all events) is rewritten to
  `names` with `events: ["*"]` on load.
* **`settings.events`** (`ref array<string>`) -
  Events to log when `events_mask` is `names`, by their `event_type` name.
  Applied in order, a later entry wins: `*` all events, `player.*` a
  namespace, `player.hit` one event, a leading `-` disables. Example: ["*",
  "-action.start"]. Empty while a legacy `events_mask` is set.

### File

* **`file.file_name`** (`string`) -
  Log file name override (without extension). Default file path
  `$profile:dzo/logz/logs/logz_${instance_id}.ndjson`.
* **`file.append`** (`bool`) -
  Enables append mode. true - New logs are appended to the existing file.
  false - The log file is truncated (cleared) on server start.
* **`file.rotation_keep`** (`int`) = 5 -
  Number of rotated log files to keep. 0 or 1 - Disables rotation. > 1 -
  Keeps N rotated files (e.g., .0.ndjson, .1.ndjson).
* **`file.buffer_size`** (`int`) = 32 -
  Buffer size (in lines) for file writing. 0 - Disable buffer, write each
  line immediately (Direct mode). > 0 - Accumulate lines until this limit is
  reached.
* **`file.flush_interval`** (`int`) = 5 -
  Maximum time in seconds to hold lines in the buffer before flushing.
  Prevents logs from being stuck in memory if the server is quiet.

### Filters

* **`filters.only_player_inventory_input`** (`bool`) = true -
  Log `INVENTORY_IN` events only when the item's parent is a player. Reduces
  spam from item spawning on ground/zombies.
* **`filters.only_player_inventory_output`** (`bool`) -
  Log `INVENTORY_OUT` events only when the item's parent is a player.
* **`filters.only_player_suicide`** (`bool`) = true -
  Log suicide events (killer == victim) only for players. Filters out
  zombies/animals killing themselves via glitches.
* **`filters.skip_ai_snapshots`** (`bool`) = true -
  Skip AI (eAI) players in periodic snapshot events. AI has no `steam_id`;
  the analyzer ignores it anyway, so this only saves log volume.
* **`filters.projectile_events`** (`bool`) -
  Log where and how fast projectiles stop (DayZGame OnProjectileStopped*),
  for real-player shooters. Off by default: the volume is unmeasured and it
  is not proven that the engine calls the callbacks for bullets on a
  dedicated server. Rate limited by `throttling.projectile_ms`.
* **`filters.skip_ai_weapon_fire`** (`bool`) = true -
  Skip AI (eAI) shooters in `WEAPON_FIRE` events. Fire events are
  unthrottled by default and eAI fires a lot; the analyzer ignores AI
  shooters.
* **`filters.skip_ai_melee_swing`** (`bool`) = true -
  Skip AI (eAI) swingers in `melee swing` lines (PLAYER_ACTIVITY, WP-18).
  eAI swings a lot and the analyzer ignores AI attackers.
* **`filters.hit_los`** (`bool`) = true -
  Trace a server-side line of sight from the attacker's head to the hit
  point for every real-player firearm or melee hit on a player, zombie or
  animal, and put the result on the hit line (`damage.los*`). One raycast
  per such hit line. Vanilla checks no line of sight, so a blocked ray is
  the through-wall signal.

### Throttling

* **`throttling.weapon_fire_ms`** (`int`) = 250 -
  Throttling window in milliseconds for Weapon `OnFire()` events. Prevents
  logging every single shot for high RPM weapons.
* **`throttling.weapon_fire_event_ms`** (`int`) = 0 -
  Minimum interval in milliseconds between `WEAPON_FIRE` events per weapon.
  0 - log every shot (default), the analyzer needs the true inter-shot
  intervals.
* **`throttling.inventory_failure_ms`** (`int`) = 1000 -
  Minimum interval in milliseconds between `INVENTORY_FAILURE` events per
  player and failure reason. 0 - log every failure.
* **`throttling.player_snapshot_s`** (`int`) = 10 -
  Interval in seconds between periodic player movement snapshots. 0 -
  disabled.
* **`throttling.transport_snapshot_s`** (`int`) = 15 -
  Interval in seconds between periodic transport snapshots (only while a
  driver is present). 0 - disabled.
* **`throttling.quantity_change_ms`** (`int`) = 500 -
  Minimum interval in milliseconds between item quantity change events per
  item. 0 - log every change.
* **`throttling.projectile_ms`** (`int`) = 200 -
  Minimum interval in milliseconds between projectile stop events per
  shooter. 0 - log every projectile.
* **`throttling.hit_claim_ms`** (`int`) = 0 -
  Minimum interval in milliseconds between hit claim lines (`firearm claim`
  / `melee claim`, `SYSTEM_GAME`) per shooter. 0 - log every claim
  (default). Claims that would make the server spawn a gas zone or explosion
  from a source that is not a launcher in the shooter's hands are always
  logged.
* **`throttling.plant_lookup_ms`** (`int`) = 500 -
  Minimum interval in milliseconds between tree/bush lookups for firearm
  claims on a foliage surface (`plant_m` on the claim line), per shooter.
  The lookup walks the map objects around the claim point (1.5-12 ms in
  forest), so it is limited; a claim inside the window within 5 m of the
  last lookup reuses its result when that found a plant, otherwise it
  carries no `plant_m`. 0 - look up for every such claim.
* **`throttling.juncture_timeout_ms`** (`int`) = 5000 -
  Minimum interval in milliseconds between `action juncture timeout` lines
  per player. A stuck action re-triggers OnJunctureTimedOut roughly once a
  second, so this bounds the volume.
* **`throttling.sync_juncture_ms`** (`int`) = 0 -
  Minimum interval in milliseconds between `sync juncture` lines per
  (player, juncture type). 0 - log every occurrence (default); these are
  DEBUG unless upgraded to WARN (delete-item bursts).
* **`throttling.rpc_audit_ms`** (`int`) = 1000 -
  Minimum interval in milliseconds between `rpc sender mismatch` lines per
  player.
* **`throttling.code_lock_ms`** (`int`) = 250 -
  Minimum interval in milliseconds between `code lock wrong code` and `code
  lock request rejected` lines per lock (one shared budget). Dropped lines
  are counted in `suppressed` on the next line that is logged.

### Thresholds

* **`thresholds.hit_damage`** (`float`) = 3.0 -
  Minimum damage required to log hit events in `EEHitBy()`. Values of -1 or
  less disable this threshold.
* **`thresholds.hit_damage_vehicle`** (`float`) = 15.0 -
  Minimum damage from vehicles required to log hit events. Values of -1 or
  less disable this threshold.
* **`thresholds.delete_item_burst`** (`int`) = 3 -
  `SJ_DELETE_ITEM` sync junctures from one player within
  `throttling.sync_juncture_ms`'s window (or 1000 ms if that throttle is
  off) at or above this count escalate the line to WARN: the
  delete-spam-while-an-action-or-throw-is-running pattern (plan 2.13).
* **`thresholds.plant_radius_m`** (`float`) = 12.0 -
  Radius in metres around a firearm claim on a foliage surface within which
  a map tree or bush must stand (distance to its base, so a canopy hit can
  lie ~19 m from the trunk; 14 days of live claims: p99 12.5 m). Written as
  `plant_m` on the claim line, -1 when none was found. 0 - no lookup.

### Geo

* **`geo.world_effective_size`** (`float`) -
  Overrides the effective map tile size in world units. Useful if the web
  map size is larger than the game world size. (For example, iZurvive tiles
  for Chernarus have a size of `15926`, although the world size is `15360`).

### QuietZone

* **`name`** (`string`) = "quiet" -
  Zone name, written on the `zone.in` / `zone.out` lines.
* **`x`** (`float`) -
  Centre of the sphere in world coordinates. `y` is the height, so the zone
  is a globe, not a cylinder: set it to the ground height at the centre.
* **`y`** (`float`) -
* **`z`** (`float`) -
* **`radius`** (`float`) = 300 -
  Radius in metres. 0 or less disables the zone.

## Event Filters

Events control what gets logged. Logging every hit or step costs disk I/O on
high-pop servers, so each event can be switched off.

### Event names (default)

Set `settings.events_mask` to `"names"` and list the events in
`settings.events`, by the `event_type` name they have in the log lines.
The list is applied in order and a later entry wins:

* `"*"` enables all events.
* `"player.*"` enables every event of a namespace (`player.hit`, `player.kill`, ...).
* `"player.hit"` enables one event.
* A leading `-` disables instead: `"-action.start"`.
* Names are case-insensitive and `_` counts as `.`, so `PLAYER_HIT` works too.
  An entry that matches no event is reported in the script log and ignored.

* **Example**: `"events": ["*", "-action.start", "-entity.kill"]`
  logs everything except action starts and item kills.
* **Example**: `"events": ["system.*", "player.session", "player.chat"]`
  logs only system lines, sessions and chat.

### Legacy mask

Config files written before event names keep working with their
`settings.events_mask` value: letters (`"AFG"`, case-insensitive, events 1 to 26)
or a decimal sum of the legacy values (`33` = `system.game` + `player.session`;
`0` disables all). A legacy mask covers only the first 31 events in the table;
**events added later are never enabled by it**. Switch to `"names"` to use them.

`"-1"` (or `2147483647`, all bits) means all events. LogZ rewrites such a file
on load to `"events_mask": "names"` with `"events": ["*"]`, which keeps the
meaning and includes events added later.

### Reference Table [Logger/Event.c](./scripts/3_Game/LogZ/Logger/Event.c)

| Name (`settings.events`) | Legacy letter | Legacy decimal | Description |
| :--- | :---: | :---: | :--- |
| `system.game` | **A** | `1` | 3_Game scope logs level |
| `system.world` | **B** | `2` | 4_World scope logs level |
| `system.mission` | **C** | `4` | 5_Mission scope logs level |
| `admin.activity` | **D** | `8` | Some admin activity (COT/VPP/commands) |
| `player.activity` | **E** | `16` | OnFire, unconscious, restrain, swim, fall, gesture, etc |
| `player.session` | **F** | `32` | Connect, disconnect, respawn, select character |
| `player.chat` | **G** | `64` | Chat messages |
| `player.hit` | **H** | `128` | Player received damage |
| `player.kill` | **I** | `256` | Player died |
| `creature.hit` | **J** | `512` | Infected, Animal and eAI received damage |
| `creature.kill` | **K** | `1024` | Infected or Animal died |
| `transport.hit` | **L** | `2048` | Vehicle received damage |
| `transport.kill` | **M** | `4096` | Vehicle destroyed |
| `building.hit` | **N** | `8192` | Building or base object damaged |
| `building.kill` | **O** | `16384` | Building or base object destroyed |
| `entity.hit` | **P** | `32768` | Generic item damaged |
| `entity.kill` | **Q** | `65536` | Generic item destroyed |
| `action.start` | **R** | `131072` | Action started |
| `action.end` | **S** | `262144` | Action finished |
| `event.in` | **T** | `524288` | Enter dynamic event (contamination area) |
| `event.out` | **U** | `1048576` | Leave dynamic event |
| `trigger.in` | **V** | `2097152` | Enter script trigger (contamination area + other triggers) |
| `trigger.out` | **W** | `4194304` | Leave script trigger |
| `inventory.in` | **X** | `8388608` | Item taken/attached/cargo-in |
| `inventory.out` | **Y** | `16777216` | Item dropped/detached/cargo-out |
| `explosive` | **Z** | `33554432` | Explosive arming and detonation |
| `weapon.fire` | **-** | `67108864` | Weapon fired a shot |
| `inventory.failure` | **-** | `134217728` | Server rejected an inventory move |
| `code.lock` | **-** | `268435456` | Code lock guesses, unlock/lock/code changes of vanilla and mod locks (e.g. Expansion) |
| `base.building` | **-** | `536870912` | Territory, placement, part build/dismantle/destroy and raid actions of a mod, e.g. Expansion |
| `expansion.teleport` | **-** | `1073741824` | A player's position was set by Expansion_Teleport, e.g. Expansion spawn selection or a teleporter |
| `zone.in` | **-** | - | A player entered a quiet zone (config `quiet_zones`) |
| `zone.out` | **-** | - | A player left a quiet zone, or disconnected inside one |
