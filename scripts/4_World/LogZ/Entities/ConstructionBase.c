/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Vanilla DayZ 1.30 construction part outcomes (WP-21): fences, watchtowers and rebuildable houses.
    \details
        ConstructionBase is the common parent of Construction (base building) and Rebuilding (houses), and
        both call super from their Build/Dismantle/Destroy overrides. The player can be null: a part
        destroyed by damage or taken down with a connected part has none. The messages differ from the
        Expansion addon's "base part ..." lines on purpose, so a part on an Expansion server is not counted twice.
*/
modded class ConstructionBase
{
	protected void LogZ_Part(string msg, LogZ_Level lvl, Man player, string partName, int actionId, string connected = "")
	{
		if (!LogZ_Config.IsLoaded() || !m_EntityParent)
			return;

		PlayerBase pb = PlayerBase.Cast(player);

		ref map<string, string> extra = new map<string, string>();
		extra.Insert("source", "vanilla");
		extra.Insert("part", partName);
		extra.Insert("action_id", actionId.ToString());

		if (connected != "")
			extra.Insert("by_connected_part", connected);

		if (pb)
			extra.Insert("player_inside", LogZ_Utils.Flag(m_EntityParent.IsPlayerInsideEx(pb, partName)));

		LogZ_WorldLogger.WithTargetLine(LogZ_Event.BASE_BUILDING, msg, lvl, m_EntityParent, pb, extra);
	}

	override void BuildPartServerEx(Man player, string part_name, int action_id)
	{
		super.BuildPartServerEx(player, part_name, action_id);

		LogZ_Part("construction part built", LogZ_Level.INFO, player, part_name, action_id);
	}

	override void DismantlePartServerEx(Man player, string part_name, int action_id)
	{
		super.DismantlePartServerEx(player, part_name, action_id);

		LogZ_Part("construction part dismantled", LogZ_Level.INFO, player, part_name, action_id);
	}

	override void DestroyPartServer(Man player, string part_name, int action_id, bool destroyed_by_connected_part = false)
	{
		super.DestroyPartServer(player, part_name, action_id, destroyed_by_connected_part);

		LogZ_Part("construction part destroyed", LogZ_Level.WARN, player, part_name, action_id, LogZ_Utils.Flag(destroyed_by_connected_part));
	}
}
#endif
