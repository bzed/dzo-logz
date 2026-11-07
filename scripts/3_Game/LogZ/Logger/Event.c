/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2025 WoozyMasta
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Event types.
    \details
        Each event has a name, the `event_type` string of its log lines: the enum name in lower
        case with `_` replaced by `.` (`PLAYER_HIT` -> `player.hit`). `settings.events` enables
        events by these names (see LogZ_ConfigDTO_Settings).

        The values are plain numbers. Events 1 to 31 also have a bit in the legacy numeric
        `settings.events_mask`: event n is bit `1 << (n - 1)`, letters A..Z cover events 1 to 26.
        Keep their order and values unchanged. Events after 31 have no legacy bit and are only
        reachable by name; append new events before COUNT.
*/
enum LogZ_Event {
	NONE = 0, // Nothing

	SYSTEM_GAME = 1, // 3_Game scope logs level
	SYSTEM_WORLD = 2, // 4_World scope logs level
	SYSTEM_MISSION = 3, // 5_Mission scope logs level

	ADMIN_ACTIVITY = 4, // Some admin activity (COT/VPP/commands)

	PLAYER_ACTIVITY = 5, // OnFire, unconscious, restrain, swim, fall, gesture, etc
	PLAYER_SESSION = 6, // Connect, disconnect, respawn, select character
	PLAYER_CHAT = 7, // Chat messages

	PLAYER_HIT = 8, // Player received damage
	PLAYER_KILL = 9, // Player died

	CREATURE_HIT = 10, // Infected, Animal and eAI received damage
	CREATURE_KILL = 11, // Infected or Animal died

	TRANSPORT_HIT = 12, // Vehicle received damage
	TRANSPORT_KILL = 13, // Vehicle destroyed

	BUILDING_HIT = 14, // Building or base object damaged
	BUILDING_KILL = 15, // Building or base object destroyed

	ENTITY_HIT = 16, // Generic item damaged
	ENTITY_KILL = 17, // Generic item destroyed

	ACTION_START = 18, // Action started
	ACTION_END = 19, // Action finished

	EVENT_IN = 20, // Enter dynamic event (contamination area)
	EVENT_OUT = 21, // Leave dynamic event

	TRIGGER_IN = 22, // Enter script trigger (contamination area + other triggers)
	TRIGGER_OUT = 23, // Leave script trigger

	INVENTORY_IN = 24, // Item taken/attached/cargo-in
	INVENTORY_OUT = 25, // Item dropped/detached/cargo-out

	EXPLOSIVE = 26, // Explosive arming and detonation

	WEAPON_FIRE = 27, // Weapon fired a shot
	INVENTORY_FAILURE = 28, // Server rejected an inventory move
	CODE_LOCK = 29, // Code lock guesses, unlock/lock/code changes of vanilla and mod locks (e.g. Expansion)
	BASE_BUILDING = 30, // Territory, placement, part build/dismantle/destroy and raid actions of a mod, e.g. Expansion
	EXPANSION_TELEPORT = 31, // A player's position was set by Expansion_Teleport, e.g. Expansion spawn selection or a teleporter

	ZONE_IN = 32, // A player entered a quiet zone (config `quiet_zones`)
	ZONE_OUT = 33, // A player left a quiet zone, or disconnected inside one

	COUNT, // Number of events (not an event)
}

/**
    \brief Event tools: names, the enabled table and the legacy mask.
*/
class LogZ_Events
{
	//! Value of `settings.events_mask` that switches to `settings.events`.
	static const string NAMES_MODE = "names";

	//! Last event that has a bit in the legacy numeric mask.
	static const int LEGACY_LAST = 31;

	//! Legacy mask with all 31 bits set ("-1" and this value both mean all events).
	static const int LEGACY_ALL = 2147483647;

	/**
	    \brief Check if event type is enabled by the current config.
	*/
	static bool IsEnabled(LogZ_Event eventType)
	{
		if (eventType <= LogZ_Event.NONE || eventType >= LogZ_Event.COUNT)
			return false;

		if (!LogZ_Config.IsLoaded())
			return false;

		return LogZ_Config.Get().settings.events_enabled[eventType];
	}

	/**
	    \brief Convert event type to a lowercase "namespace.name" string.
	*/
	static string ToString(LogZ_Event eventType)
	{
		if (eventType <= LogZ_Event.NONE || eventType >= LogZ_Event.COUNT)
			return "none";

		string eventName = EnumTools.EnumToString(LogZ_Event, eventType);
		eventName.ToLower();
		eventName.Replace("_", ".");

		return eventName;
	}

	/**
	    \brief A table indexed by LogZ_Event, every entry set to `value`.
	*/
	static array<bool> NewTable(bool value)
	{
		array<bool> table = new array<bool>();
		for (int i = 0; i < LogZ_Event.COUNT; ++i)
			table.Insert(value && i != LogZ_Event.NONE);

		return table;
	}

	/**
	    \brief Enabled table from a legacy mask: letters A..Z (events 1 to 26) or a decimal bitmask.
	    \details Only events 1 to 31 have a bit; later events stay off.
	*/
	static array<bool> FromLegacyMask(string mask)
	{
		array<bool> table = NewTable(false);
		int bits = LegacyMaskToInt(mask);

		for (int e = 1; e <= LEGACY_LAST; ++e)
			table[e] = (bits & (1 << (e - 1))) != 0;

		return table;
	}

	/**
	    \brief Legacy mask string to its bitmask, LEGACY_ALL for "-1" and anything larger.
	*/
	static int LegacyMaskToInt(string mask)
	{
		mask.TrimInPlace();

		if (LogZ_Utils.HasAlpha(mask)) {
			mask.ToLower();
			int bits = 0;
			int len = mask.Length();
			for (int i = 0; i < len; ++i) {
				int c = mask.Get(i).ToAscii();
				if (c >= 97 && c <= 122) // 'a' -> event 1 ... 'z' -> event 26
					bits |= (1 << (c - 97));
			}

			return bits;
		}

		int value = mask.ToInt();
		if (value == -1 || value >= LEGACY_ALL)
			return LEGACY_ALL;
		if (value < 0)
			return 0;

		return value;
	}

	/**
	    \brief Enabled table from event names, applied in order so a later entry wins.
	    \details `*` enables all events, `player.*` all events of a namespace, `player.hit` one
	              event; a leading `-` disables instead. Names are case-insensitive and `_` counts
	              as `.`, so `PLAYER_HIT` works too. Entries that match no event are returned in
	              `unknown`.
	*/
	static array<bool> FromNames(array<string> names, out array<string> unknown)
	{
		array<bool> table = NewTable(false);
		unknown = new array<string>();
		if (!names)
			return table;

		foreach (string entry : names) {
			string pattern = entry;
			pattern.TrimInPlace();
			pattern.ToLower();
			pattern.Replace("_", ".");

			bool enable = true;
			if (pattern.IndexOf("-") == 0) {
				enable = false;
				pattern = pattern.Substring(1, pattern.Length() - 1);
			}

			if (pattern == string.Empty)
				continue;

			bool matched = false;
			for (int e = 1; e < LogZ_Event.COUNT; ++e) {
				if (Matches(ToString(e), pattern)) {
					table[e] = enable;
					matched = true;
				}
			}

			if (!matched)
				unknown.Insert(entry);
		}

		return table;
	}

	protected static bool Matches(string eventName, string pattern)
	{
		if (pattern == "*")
			return true;

		int len = pattern.Length();
		if (len > 1 && pattern.Substring(len - 1, 1) == "*")
			return eventName.IndexOf(pattern.Substring(0, len - 1)) == 0;

		return eventName == pattern;
	}

	/**
	    \brief Names of all enabled events, comma separated, or "*" when all are on.
	*/
	static string Describe(array<bool> table)
	{
		array<string> on = new array<string>();
		for (int e = 1; e < LogZ_Event.COUNT; ++e) {
			if (table[e])
				on.Insert(ToString(e));
		}

		if (on.Count() == LogZ_Event.COUNT - 1)
			return "*";

		string text;
		foreach (int i, string name : on) {
			if (i > 0)
				text += ",";
			text += name;
		}

		return text;
	}
}
#endif
