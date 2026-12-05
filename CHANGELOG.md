# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog][],
and this project adheres to [Semantic Versioning][].

<!--
## Unreleased

### Added
### Changed
### Removed
-->

## Unreleased

### Added

* Quiet zones: config `quiet_zones` (name, x, y, z, radius; a sphere, empty by default) mutes shots, hits,
  claims, explosives, actions, inventory, triggers and snapshots inside it. Player kills, connects, disconnects,
  chat and admin lines stay, and the new events `zone.in` / `zone.out` mark a player entering or leaving
* Vanilla code locks (`code.lock`): guesses and outcomes (`CodeLockComponent.CheckCodeRequest`, the interact
  and reset actions, digital code lock battery and power events; WP-20, throttled) and combination lock
  unlocks with the side, inside or outside (WP-24)
* Construction part outcomes on bases and houses (`base.building`, source vanilla; WP-21)
* Motorbikes are logged as transports like cars (hit, kill, cargo, attach, snapshot; WP-22), and the transport
  snapshot gains `fallen`
* `transport crew damage` line (`transport.hit`) with the vitals of each seated crew member before and
  after a crash (WP-23)
* Every melee swing, hit or miss (WP-18), and `plant_m` on foliage claims, the map tree or bush nearest the
  claim point
* Health states. A player modifier (vanilla `ModifiersManager`, server only: diseases, poisoning, contamination and
  area exposure, the four heat stroke stages, bleeding, burning, drowning, and drugs such as morphine and
  epinephrine; the list is `LogZ_PlayerStates`) writes `player state started` / `player state ended`
  (`PLAYER_ACTIVITY`) with the top-level `state` (eModifiers name without `MDF_`), `state_id`, `thermal_bias`
  and `restored` when a persistent state came back at login. The periodic player snapshot gains `thermal_bias` and
  `states` (the active ones) in `movement`. Many states change health, shock, water or energy by `AddHealth`,
  which writes no hit line: before this a drop like that had no visible cause (nasdara 2026-10-15).
* Hit line of sight and damage anatomy (WP-17, contract batch 3), on `LogZ_DTO_Damage` of every hit
  line: `damage_blood`, `damage_shock` (the other damage types of the hit; vanilla feeds the blood
  value to the bleeding roll) and `bleeding_added` (bleeding sources the hit opened, player victims
  only; the player's hit line is now written after vanilla's `EEHitBy` body to measure it, still
  inside the same call and before any kill line). For real-player `FIRE_ARM`/`CLOSE_COMBAT` hits on a
  player, zombie or animal a server-side ray from the attacker's head to the hit point:
  `los` (`clear`/`blocked`/`skipped`, empty when not captured), `los_contact`, `los_object`,
  `los_from`. Vanilla checks no line of sight, so a blocked ray is the through-wall signal. The ray
  intersects fire geometry and steps over the attacker's own gear and other creatures. New option
  `filters.hit_los` (default true, one raycast per such hit line)
* `EXPANSION_TELEPORT` event (`expansion.teleport`, numeric mask only) for DayZ
  Expansion Core: every relocation of a player's own character through
  `Expansion_Teleport` (the spawn-selection menu and the standalone Teleporter
  module both call it), with `from_pos` and the destination on the object's own
  `pos`. `Expansion_Teleport` itself only sets the position with no logging of
  its own, so this is the only way to tell a legitimate Expansion-driven jump
  apart from a real position exploit (WP-15). Compiled only when Expansion
  Core is loaded (`EXPANSIONMODCORE`), in the same `dzo_logz_expansion.pbo`
* `CODE_LOCK` event (`code.lock`, numeric mask only) for DayZ Expansion
  BaseBuilding code locks: wrong code, unlocked, code set, code changed (with
  `was_locked`, `known_user`), locked; codes are never logged. Shipped as a
  second addon `dzo_logz_expansion.pbo` that is inert without Expansion
* `BASE_BUILDING` event (`base.building`, numeric mask only) for DayZ Expansion
  BaseBuilding: territory create/delete/invite/join/kick/promote/demote/leave,
  object placement (with the distance to the player), base part
  built/dismantled/destroyed, admin hammer builds, raid damage and tool cycles,
  flag dismantle, C4 detonation. Every line carries the territory of the
  object and whether the player is a member of it. Code lock lines now carry
  the lock's territory as well
* extra fields whose key ends in `_uid` are always written as strings (Steam
  ids exceed 2^53 and were emitted as JSON numbers)
* hit claim lines (`firearm claim` / `melee claim`, `system.game`): every hit
  claim the server processes (`DayZGame.FirearmEffects` /
  `CloseCombatEffects`) with its full payload, including hits on foliage,
  ground and loot that never reach `EEHitBy`. A 40mm gas or explosive claim
  whose source is not a launcher in the shooter's hands is WARN and never
  throttled. New `throttling.hit_claim_ms` (0 = every claim)
* `contaminated area` line (`system.world`) when the server creates a gas zone,
  with the claim (`via_claim`, `claim_launcher`, shooter) that caused it
* `LogZ_Json.Token`: attacker-supplied strings (surface, ammo type) are reduced
  to `[A-Za-z0-9_.-]`, cut at 64 characters and kept quoted, so a forged claim
  cannot break a line or inject JSON
* `action juncture timeout` line (`admin.activity`) when an action's reserved
  inventory locations are not confirmed in time (`ActionData.OnJunctureTimedOut`);
  new `throttling.juncture_timeout_ms` (default 5000)
* `sync juncture` line (`player.activity`) for the six client-initiated
  `DayZPlayerSyncJunctures` (delete item, quickbar shortcut, gesture, kuru,
  injury, player states); a burst of `SJ_DELETE_ITEM` (new
  `thresholds.delete_item_burst`, default 3) escalates to WARN and bypasses
  the throttle. New `throttling.sync_juncture_ms` (default 0 = every occurrence)
* `rpc sender mismatch` line (`admin.activity`, WARN) when an RPC's sender does
  not own the target player entity — probe traffic from a mod's `OnRPC`
  handler acting on wire parameters without validating the sender, or a
  hostile client; carries a per-player running mismatch count. New
  `throttling.rpc_audit_ms` (default 1000)

### Changed

* DayZ 1.30 Update 4 (1.30.164423): the engine now applies crew crash damage natively and no longer calls
  `DamageCrew`, so the `transport crew damage` line is written from `OnContactDamageBig`, with the crew's vitals
  taken in `OnContact` (same line shape; `dmg` is the crew damage base)
* DayZ 1.30 Update 4: code lock requests the server refuses before comparing the PIN (sender down, restrained,
  farther than 5 m, behind the lock, no power, lockout active, non-digit or bunker PIN) are logged as
  `code lock request rejected` with a `reason` instead of `code lock wrong code` / `code lock code rejected`;
  they share the `throttling.code_lock_ms` budget
* DayZ Expansion 1.9.87 no longer calls `ItemBase.RaidLog`, so `raid damage` had gone silent: the Expansion addon now
  hooks its callers instead, `ItemBase.EEHitBy` for base parts and safes and
  `ExpansionActionDestroyBase.OnFinishProgressServer` for tool cycles (same line shape)
* `yaw` of every object is a float (it was rounded to a whole degree). A shooter's yaw is the aim direction, and a degree is
  a metre at 60 m. Old lines still carry integers.
* The fork is renamed `dzo_logz`: mod, addon prefix, PBOs, `@dzo_logz` and signing key. Configuration and logs
  live in `$profile:dzo/logz/` (an existing `$profile:logz/config.json` is copied once). The `LOGZ` define and
  the `LogZ` script classes are unchanged
* Player-controlled strings can no longer forge log lines: extra values whose key ends in `_name` are always
  quoted text (control characters replaced, 128 characters at most), as `_uid` values already were
* The counters `logz_processing_seconds`, `logz_disk_flushes` and `logz_disk_written_bytes` no longer carry `_total`
  in their own name, which MetricZ appends: they were exported as `..._total_total`, now `dayz_metricz_logz_processing_seconds_total`,
  `..._disk_flushes_total` and `..._disk_written_bytes_total`. Update dashboards and alerts
* `steam_id` on disconnect lines is a string (17-digit ids exceed 2^53)
* Events are selected by name. `settings.events_mask: "names"` (the new default) uses the new
  `settings.events` list of `event_type` names, applied in order: `"*"`, `"player.*"`, `"player.hit"`,
  and `"-action.start"` to disable. Letter and numeric masks keep working for existing configs but reach
  only the first 31 events; events added later need `"names"`. A config with `"-1"` (all events) is
  rewritten on load to `"names"` with `["*"]`, which keeps its meaning. Do not downgrade logz after that
  rewrite: an older build reads `"names"` as the letters N, A, M, E, S. The `event_type` strings in the
  log lines are unchanged.
* refactor string concatenation and loops increment to improve performance

### Removed

* Telemetry: `SendTelemetry` and the `disable_telemetry` option are gone; the mod makes no outbound request

## [0.2.0][] - 2025-12-17

### Added

* buffered file writing system; logs are now accumulated in memory and
  flushed to disk based on size or time interval to reduce disk I/O overhead
* `buffer_size` and `flush_interval` options to control the buffering behavior
* metric **`dayz_metricz_logz_disk_flushes_total`** (`COUNTER`) —
  Total number of buffer flushes to disk
* metric **`dayz_metricz_logz_disk_written_bytes_total`** (`COUNTER`) —
  Total size of logs written to disk in bytes
* new options `settings.instance_id` and `settings.host_name` for overriding
  autodetected values

### Changed

* migrate configuration to `$profile:logz/config.json` file
* migrate logs storage path to `$profile:logz/logs/`
* log filenames now include `instance_id` by default (e.g., `logz_1.ndjson`)

[0.2.0]: https://github.com/WoozyMasta/logz/compare/0.1.0...0.2.0

## [0.1.0][] - 2025-11-23

### Added

* First public release

[0.1.0]: https://github.com/WoozyMasta/logz/tree/0.1.0

<!--links-->
[Keep a Changelog]: https://keepachangelog.com/en/1.1.0/
[Semantic Versioning]: https://semver.org/spec/v2.0.0.html
