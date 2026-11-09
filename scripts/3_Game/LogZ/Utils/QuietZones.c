/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2025 WoozyMasta
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Quiet zones: spheres (config `quiet_zones`) in which event logging is muted.
    \details
        Called at the hook sites before any serialization, so a muted event costs one distance
        check per zone. With no zones configured every call returns after reading one count.
        Never muted: player kills, session lines (connect/disconnect), chat, admin activity and
        the zone events themselves.
*/
class LogZ_QuietZones
{
	/**
	    \brief True when `pos` lies inside a configured zone and `ev` is one that zones mute.
	*/
	static bool Mutes(LogZ_Event ev, vector pos)
	{
		if (!LogZ_Config.IsLoaded())
			return false;

		array<ref LogZ_ConfigDTO_QuietZone> zones = LogZ_Config.Get().quiet_zones;
		if (zones.Count() == 0)
			return false;

		switch (ev) {
		case LogZ_Event.PLAYER_KILL:
		case LogZ_Event.PLAYER_SESSION:
		case LogZ_Event.PLAYER_CHAT:
		case LogZ_Event.ADMIN_ACTIVITY:
		case LogZ_Event.ZONE_IN:
		case LogZ_Event.ZONE_OUT:
			return false;
		}

		return Find(pos) != string.Empty;
	}

	//! Same for an object's position; null is never muted.
	static bool MutesObject(LogZ_Event ev, Object obj)
	{
		if (!obj)
			return false;

		if (!LogZ_Config.IsLoaded() || LogZ_Config.Get().quiet_zones.Count() == 0)
			return false;

		return Mutes(ev, obj.GetPosition());
	}

	/**
	    \brief Name of the first zone containing `pos`, empty when none.
	*/
	static string Find(vector pos)
	{
		if (!LogZ_Config.IsLoaded())
			return string.Empty;

		array<ref LogZ_ConfigDTO_QuietZone> zones = LogZ_Config.Get().quiet_zones;
		foreach (LogZ_ConfigDTO_QuietZone zone : zones) {
			if (zone.radius_sq > 0 && vector.DistanceSq(pos, zone.centre) <= zone.radius_sq)
				return zone.name;
		}

		return string.Empty;
	}
}
#endif
