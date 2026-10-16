/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Vanilla combination lock unlock with the side it came from (WP-24).
    \details
        UnlockOnServer drops the lock from its fence, so the fence is read from the argument and written
        as target_parent (the lock's own hierarchy root is the lock itself by then). isInsideLock is true
        when the player turned the dial from the inside of the gate; the dial from the outside and the
        destroy action both count as a way in.
*/
modded class CombinationLock
{
	override void UnlockOnServer(EntityAI player, EntityAI parent, bool isInsideLock = false)
	{
		bool attached = IsLockAttached();

		super.UnlockOnServer(player, parent, isInsideLock);

		if (!attached || !LogZ_Config.IsLoaded())
			return;

		ref map<string, string> extra = new map<string, string>();
		extra.Insert("lock_kind", "combination");
		if (isInsideLock)
			extra.Insert("method", "inside");
		else
			extra.Insert("method", "outside");

		string json;
		if (parent && LogZ_GameLogger.SerializeObject(parent, json))
			extra.Insert("target_parent", json);

		LogZ_WorldLogger.WithTargetLine(LogZ_Event.CODE_LOCK, "code lock unlocked", LogZ_Level.INFO, this, PlayerBase.Cast(player), extra);
	}
}
#endif
