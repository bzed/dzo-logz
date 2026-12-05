/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2025 WoozyMasta
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief LogZ Config DTO
*/
class LogZ_ConfigDTO
{
	void LogZ_ConfigDTO()
	{
		settings = new LogZ_ConfigDTO_Settings();
		file = new LogZ_ConfigDTO_File();
		filters = new LogZ_ConfigDTO_Filters();
		throttling = new LogZ_ConfigDTO_Throttling();
		thresholds = new LogZ_ConfigDTO_Thresholds();
		geo = new LogZ_ConfigDTO_Geo();
		quiet_zones = new array<ref LogZ_ConfigDTO_QuietZone>();
	}

	// Internal configuration version. **Do not modify**.
	string version = LogZ_Constants.VERSION;

	// General logging settings.
	ref LogZ_ConfigDTO_Settings settings;

	// File output and rotation settings.
	ref LogZ_ConfigDTO_File file;

	// Logic filters for specific events.
	ref LogZ_ConfigDTO_Filters filters;

	// Throttling settings to prevent log spam.
	ref LogZ_ConfigDTO_Throttling throttling;

	// Damage thresholds for hit events.
	ref LogZ_ConfigDTO_Thresholds thresholds;

	// Geographic coordinate settings.
	ref LogZ_ConfigDTO_Geo geo;

	// Spheres in which almost all event logging is switched off (endgame fights, where the volume
	// of shots, hits and explosions causes server lag). Empty by default: nothing is muted.
	// Inside a zone only player kills/deaths, connects/disconnects, chat, admin lines and the
	// `zone.in` / `zone.out` events of the zone are still written.
	ref array<ref LogZ_ConfigDTO_QuietZone> quiet_zones;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		settings.Normalize();
		file.Normalize();
		filters.Normalize();
		throttling.Normalize();
		thresholds.Normalize();
		geo.Normalize();

		if (!quiet_zones)
			quiet_zones = new array<ref LogZ_ConfigDTO_QuietZone>();

		for (int i = quiet_zones.Count() - 1; i >= 0; --i) {
			if (!quiet_zones[i])
				quiet_zones.Remove(i);
			else
				quiet_zones[i].Normalize();
		}
	}
}

class LogZ_ConfigDTO_Settings
{
	// Overrides the Instance ID. By default, this is detected automatically from serverDZ.cfg instanceID,
	// or uses gamePort/steamQueryPort if instanceID is undefined or zero.
	// Used for log file naming.
	string instance_id;

	// Overrides the Host Name. By default, attempts to obtain it automatically.
	// In some environments, reading the host name may be limited and unavailable.
	// You can use this if you want to explicitly override the host name.
	string host_name;

	// Minimum severity level for logging.
	// Values: `trace`, `debug`, `info`, `warn`, `error`, `fatal`, `off`.
	// Default is `info`.
	string level = "info";

	// Which events are logged: `names` (the default) uses the `events` list below.
	// Legacy form, kept for existing config files: letters A..Z or a decimal bitmask of the
	// first 31 events (see the reference table). A legacy value reaches no event added later.
	// `-1` (all events) is rewritten to `names` with `events: ["*"]` on load.
	string events_mask = "names";

	// Events to log when `events_mask` is `names`, by their `event_type` name.
	// Applied in order, a later entry wins: `*` all events, `player.*` a namespace,
	// `player.hit` one event, a leading `-` disables. Example: ["*", "-action.start"].
	// Empty while a legacy `events_mask` is set.
	ref array<string> events;

	[NonSerialized()]
	string instance_id_resolved;

	[NonSerialized()]
	string host_name_resolved;

	[NonSerialized()]
	LogZ_Level level_enum;

	// Enabled flag per LogZ_Event, built by Normalize().
	[NonSerialized()]
	ref array<bool> events_enabled;

	// Set by Normalize() when it rewrote a legacy all-events mask; the loader then saves the file.
	[NonSerialized()]
	bool events_migrated;

	void LogZ_ConfigDTO_Settings()
	{
		events = new array<string>();
		events.Insert("*");
	}

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		instance_id_resolved = LogZ_Helpers.GetInstanceID(instance_id);

		if (host_name != string.Empty)
			host_name_resolved = host_name;
		else {
			string host = GetMachineName();
			host.TrimInPlace();
			host.ToLower();
			host_name_resolved = host;
		}

		// Convert string level to enum
		level_enum = LogZ_Levels.FromString(level);

		NormalizeEvents();
	}

	/**
	    \brief Builds events_enabled from events_mask / events, rewriting a legacy "-1".
	*/
	protected void NormalizeEvents()
	{
		events_mask.TrimInPlace();
		string mode = events_mask.Trim();
		mode.ToLower();

		if (mode != LogZ_Events.NAMES_MODE && LogZ_Events.LegacyMaskToInt(events_mask) == LogZ_Events.LEGACY_ALL) {
			ErrorEx("LogZ: events_mask \"" + events_mask + "\" (all events) rewritten to \"names\" with events [\"*\"]", ErrorExSeverity.INFO);
			events_mask = LogZ_Events.NAMES_MODE;
			events = new array<string>();
			events.Insert("*");
			events_migrated = true;
			mode = LogZ_Events.NAMES_MODE;
		}

		if (mode == LogZ_Events.NAMES_MODE) {
			events_mask = LogZ_Events.NAMES_MODE;
			if (!events)
				events = new array<string>();

			array<string> unknown = new array<string>();
			events_enabled = LogZ_Events.FromNames(events, unknown);
			foreach (string name : unknown)
				ErrorEx("LogZ: settings.events: no event matches \"" + name + "\", ignored", ErrorExSeverity.INFO); // WARNING shows as a VM exception

			return;
		}

		// Legacy mask: the list does not apply, keep it empty in the saved file
		events = new array<string>();
		events_enabled = LogZ_Events.FromLegacyMask(events_mask);
	}
}

class LogZ_ConfigDTO_File
{
	// Log file name override (without extension).
	// Default file path `$profile:dzo/logz/logs/logz_${instance_id}.ndjson`.
	string file_name;

	// Enables append mode.
	// true  - New logs are appended to the existing file.
	// false - The log file is truncated (cleared) on server start.
	bool append;

	// Number of rotated log files to keep.
	// 0 or 1 - Disables rotation.
	// > 1    - Keeps N rotated files (e.g., .0.ndjson, .1.ndjson).
	int rotation_keep = 5;

	// Buffer size (in lines) for file writing.
	// 0 - Disable buffer, write each line immediately (Direct mode).
	// > 0 - Accumulate lines until this limit is reached.
	int buffer_size = 32;

	// Maximum time in seconds to hold lines in the buffer before flushing.
	// Prevents logs from being stuck in memory if the server is quiet.
	int flush_interval = 5;

	[NonSerialized()]
	string full_path;
	[NonSerialized()]
	string base_path;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		rotation_keep = Math.Clamp(rotation_keep, 0, 100);
	}
}

class LogZ_ConfigDTO_Filters
{
	// Log `INVENTORY_IN` events only when the item's parent is a player.
	// Reduces spam from item spawning on ground/zombies.
	bool only_player_inventory_input = true;

	// Log `INVENTORY_OUT` events only when the item's parent is a player.
	bool only_player_inventory_output;

	// Log suicide events (killer == victim) only for players.
	// Filters out zombies/animals killing themselves via glitches.
	bool only_player_suicide = true;

	// Skip AI (eAI) players in periodic snapshot events.
	// AI has no `steam_id`; the analyzer ignores it anyway, so this only saves log volume.
	bool skip_ai_snapshots = true;

	// Log where and how fast projectiles stop (DayZGame OnProjectileStopped*), for real-player shooters.
	// Off by default: the volume is unmeasured and it is not proven that the engine calls the
	// callbacks for bullets on a dedicated server. Rate limited by `throttling.projectile_ms`.
	bool projectile_events;

	// Skip AI (eAI) shooters in `WEAPON_FIRE` events.
	// Fire events are unthrottled by default and eAI fires a lot; the analyzer ignores AI shooters.
	bool skip_ai_weapon_fire = true;

	// Skip AI (eAI) swingers in `melee swing` lines (PLAYER_ACTIVITY, WP-18).
	// eAI swings a lot and the analyzer ignores AI attackers.
	bool skip_ai_melee_swing = true;

	// Trace a server-side line of sight from the attacker's head to the hit point for every
	// real-player firearm or melee hit on a player, zombie or animal, and put the result on the
	// hit line (`damage.los*`). One raycast per such hit line. Vanilla checks no line of sight,
	// so a blocked ray is the through-wall signal.
	bool hit_los = true;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize() {}
}

class LogZ_ConfigDTO_Throttling
{
	// Throttling window in milliseconds for Weapon `OnFire()` events.
	// Prevents logging every single shot for high RPM weapons.
	int weapon_fire_ms = 250;

	// Minimum interval in milliseconds between `WEAPON_FIRE` events per weapon.
	// 0 - log every shot (default), the analyzer needs the true inter-shot intervals.
	int weapon_fire_event_ms = 0;

	// Minimum interval in milliseconds between `INVENTORY_FAILURE` events
	// per player and failure reason. 0 - log every failure.
	int inventory_failure_ms = 1000;

	// Interval in seconds between periodic player movement snapshots.
	// 0 - disabled.
	int player_snapshot_s = 10;

	// Interval in seconds between periodic transport snapshots (only while a driver is present).
	// 0 - disabled.
	int transport_snapshot_s = 15;

	// Minimum interval in milliseconds between item quantity change events per item.
	// 0 - log every change.
	int quantity_change_ms = 500;

	// Minimum interval in milliseconds between projectile stop events per shooter.
	// 0 - log every projectile.
	int projectile_ms = 200;

	// Minimum interval in milliseconds between hit claim lines (`firearm claim` / `melee claim`,
	// `SYSTEM_GAME`) per shooter. 0 - log every claim (default).
	// Claims that would make the server spawn a gas zone or explosion from a source that is not a
	// launcher in the shooter's hands are always logged.
	int hit_claim_ms = 0;

	// Minimum interval in milliseconds between tree/bush lookups for firearm claims on a foliage
	// surface (`plant_m` on the claim line), per shooter. The lookup walks the map objects around
	// the claim point (1.5-12 ms in forest), so it is limited; a claim inside the window within
	// 5 m of the last lookup reuses its result when that found a plant, otherwise it carries no
	// `plant_m`. 0 - look up for every such claim.
	int plant_lookup_ms = 500;

	// Minimum interval in milliseconds between `action juncture timeout` lines per player.
	// A stuck action re-triggers OnJunctureTimedOut roughly once a second, so this bounds the volume.
	int juncture_timeout_ms = 5000;

	// Minimum interval in milliseconds between `sync juncture` lines per (player, juncture type).
	// 0 - log every occurrence (default); these are DEBUG unless upgraded to WARN (delete-item bursts).
	int sync_juncture_ms = 0;

	// Minimum interval in milliseconds between `rpc sender mismatch` lines per player.
	int rpc_audit_ms = 1000;

	// Minimum interval in milliseconds between `code lock wrong code` and
	// `code lock request rejected` lines per lock (one shared budget).
	// Dropped lines are counted in `suppressed` on the next line that is logged.
	int code_lock_ms = 250;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		weapon_fire_ms = Math.Clamp(weapon_fire_ms, 50, 5000);
		weapon_fire_event_ms = Math.Clamp(weapon_fire_event_ms, 0, 5000);
		inventory_failure_ms = Math.Clamp(inventory_failure_ms, 0, 60000);
		player_snapshot_s = Math.Clamp(player_snapshot_s, 0, 3600);
		transport_snapshot_s = Math.Clamp(transport_snapshot_s, 0, 3600);
		quantity_change_ms = Math.Clamp(quantity_change_ms, 0, 60000);
		projectile_ms = Math.Clamp(projectile_ms, 0, 60000);
		hit_claim_ms = Math.Clamp(hit_claim_ms, 0, 60000);
		plant_lookup_ms = Math.Clamp(plant_lookup_ms, 0, 60000);
		juncture_timeout_ms = Math.Clamp(juncture_timeout_ms, 0, 60000);
		sync_juncture_ms = Math.Clamp(sync_juncture_ms, 0, 60000);
		rpc_audit_ms = Math.Clamp(rpc_audit_ms, 0, 60000);
		code_lock_ms = Math.Clamp(code_lock_ms, 0, 60000);
	}
}

class LogZ_ConfigDTO_Thresholds
{
	// Minimum damage required to log hit events in `EEHitBy()`.
	// Values of -1 or less disable this threshold.
	float hit_damage = 3.0;

	// Minimum damage from vehicles required to log hit events.
	// Values of -1 or less disable this threshold.
	float hit_damage_vehicle = 15.0;

	// `SJ_DELETE_ITEM` sync junctures from one player within `throttling.sync_juncture_ms`'s window
	// (or 1000 ms if that throttle is off) at or above this count escalate the line to WARN: the
	// delete-spam-while-an-action-or-throw-is-running pattern (plan 2.13).
	int delete_item_burst = 3;

	// Radius in metres around a firearm claim on a foliage surface within which a map tree or bush
	// must stand (distance to its base, so a canopy hit can lie ~19 m from the trunk; 14 days of
	// live claims: p99 12.5 m). Written as `plant_m` on the claim line, -1 when none was found.
	// 0 - no lookup.
	float plant_radius_m = 12.0;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		hit_damage = Math.Clamp(hit_damage, -1, 1000);
		hit_damage_vehicle = Math.Clamp(hit_damage_vehicle, -1, 1000);
		delete_item_burst = Math.Clamp(delete_item_burst, 1, 1000);
		plant_radius_m = Math.Clamp(plant_radius_m, 0, 50);
	}
}

class LogZ_ConfigDTO_Geo
{
	// Overrides the effective map tile size in world units.
	// Useful if the web map size is larger than the game world size.
	// (For example, iZurvive tiles for Chernarus have a size of `15926`, although the world size is `15360`).
	float world_effective_size;

	[NonSerialized()]
	float world_effective_size_resolved;

	[NonSerialized()]
	string world_name;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		if (!g_Game)
			return;

		if (world_effective_size != 0) {
			world_effective_size = Math.Clamp(world_effective_size, 1000, 81920);
			world_effective_size_resolved = world_effective_size;
		} else {
			world_effective_size_resolved = g_Game.GetWorld().GetWorldSize();

			g_Game.GetWorldName(world_name);
			world_name.TrimInPlace();
			world_name.ToLower();
		}
	}
}

class LogZ_ConfigDTO_QuietZone
{
	// Zone name, written on the `zone.in` / `zone.out` lines.
	string name = "quiet";

	// Centre of the sphere in world coordinates. `y` is the height, so the zone is a globe,
	// not a cylinder: set it to the ground height at the centre.
	float x;
	float y;
	float z;

	// Radius in metres. 0 or less disables the zone.
	float radius = 300;

	[NonSerialized()]
	float radius_sq;

	[NonSerialized()]
	vector centre;

	/**
	    \brief Normalizes configuration values within valid ranges.
	*/
	void Normalize()
	{
		name.TrimInPlace();
		if (name == string.Empty)
			name = "quiet";

		radius = Math.Clamp(radius, 0, 100000);
		radius_sq = radius * radius;
		centre = Vector(x, y, z);
	}
}
#endif
