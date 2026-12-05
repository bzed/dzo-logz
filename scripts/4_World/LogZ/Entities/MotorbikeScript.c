/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2025 WoozyMasta
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
modded class MotorbikeScript
{
	protected bool m_LogZ_InitDone;
	protected bool m_LogZ_Killed;
	protected int m_LogZ_LastSnapshotTime;

	bool LogZ_ShouldLogged(bool input)
	{
		if (!LogZ_Config.IsLoaded() || !m_LogZ_InitDone)
			return false;

		if (input)
			return !LogZ_Config.Get().filters.only_player_inventory_input;

		return !LogZ_Config.Get().filters.only_player_inventory_input;
	}

	bool LogZ_IsAlreadyKilled()
	{
		return m_LogZ_Killed;
	}

	// * --- telemetry snapshot ---
	// Server-side: MotorbikeScript.EOnPostSimulate itself branches on g_Game.IsServer(). Only bikes
	// with a driver are sampled; a driver without identity (an eAI convoy) is skipped when
	// filters.skip_ai_snapshots is set.
	override void EOnPostSimulate(IEntity other, float timeSlice)
	{
		super.EOnPostSimulate(other, timeSlice);
		LogZ_Snapshot();
	}

	protected void LogZ_Snapshot()
	{
		if (!LogZ_Config.IsLoaded() || !g_Game.IsServer())
			return;

		int intervalMs = LogZ_Config.Get().throttling.transport_snapshot_s * 1000;
		if (intervalMs <= 0)
			return;

		int time = g_Game.GetTime();
		if ((time - m_LogZ_LastSnapshotTime) < intervalMs)
			return;

		Man driver = Man.Cast(CrewMember(DayZPlayerConstants.VEHICLESEAT_DRIVER));
		if (!driver)
			return;

		if (LogZ_Config.Get().filters.skip_ai_snapshots && !driver.GetIdentity())
			return;

		m_LogZ_LastSnapshotTime = time;
		LogZ_WorldLogger.WithTransportSnapshot(this);
	}

	// * --- create ---
	override void EEOnCECreate()
	{
		super.EEOnCECreate();

		m_LogZ_InitDone = true;
		LogZ_GameLogger.WithObject(
		    this, "motorbike created from CE",
		    LogZ_Level.DEBUG, LogZ_Event.SYSTEM_WORLD);
	}

	// * --- load ---
	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;

		m_LogZ_InitDone = true;
		LogZ_GameLogger.WithObject(
		    this, "motorbike loaded from DB",
		    LogZ_Level.DEBUG, LogZ_Event.SYSTEM_WORLD);

		return true;
	}

	// * --- kill ---
	override void EEKilled(Object killer)
	{
		if (!LogZ_IsAlreadyKilled())
			LogZ_WorldLogger.WithKiller(this, killer, LogZ_Level.INFO);
		m_LogZ_Killed = true;

		super.EEKilled(killer);
	}

	// * --- hit ---
	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		// EEHitBy runs before OnDamageDestroyed/EEKilled, so the lethal hit is still logged;
		// only hits after the kill was logged (corpses, ruins) are skipped.
		if (!LogZ_IsAlreadyKilled())
			LogZ_WorldLogger.WithHit(this, source, damageResult, damageType, component, dmgZone, ammo, modelPos, speedCoef, LogZ_Level.INFO);

		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}

	// * --- cargo in ---
	override void EECargoIn(EntityAI item)
	{
		super.EECargoIn(item);

		LogZ_EECargoIn(item);
	}

	private void LogZ_EECargoIn(EntityAI item)
	{
		if (LogZ_ShouldLogged(true))
			LogZ_GameLogger.WithObjectAndOwner(
			    item, this, "added item to motorbike",
			    LogZ_Level.INFO, LogZ_Event.INVENTORY_IN);
	}

	// * --- cargo out ---
	override void EECargoOut(EntityAI item)
	{
		super.EECargoOut(item);

		LogZ_EECargoOut(item);
	}

	private void LogZ_EECargoOut(EntityAI item)
	{
		if (LogZ_ShouldLogged(false))
			LogZ_GameLogger.WithObjectAndOwner(
			    item, this, "removed item from motorbike",
			    LogZ_Level.INFO, LogZ_Event.INVENTORY_OUT);
	}

	// * --- attach ---
	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);

		LogZ_EEItemAttached(item, slot_name);
	}

	private void LogZ_EEItemAttached(EntityAI item, string slot_name)
	{
		if (LogZ_ShouldLogged(true))
			LogZ_GameLogger.WithObjectAndOwner(
			    item, this, "attached item to motorbike",
			    LogZ_Level.INFO, LogZ_Event.INVENTORY_IN, slot_name);
	}

	// * --- detach ---
	override void EEItemDetached(EntityAI item, string slot_name)
	{
		super.EEItemDetached(item, slot_name);

		LogZ_EEItemDetached(item, slot_name);
	}

	private void LogZ_EEItemDetached(EntityAI item, string slot_name)
	{
		if (LogZ_ShouldLogged(false))
			LogZ_GameLogger.WithObjectAndOwner(
			    item, this, "detached item from motorbike",
			    LogZ_Level.INFO, LogZ_Event.INVENTORY_OUT, slot_name);
	}

	// * --- crash damage to the crew ---
	// Since 1.30.164423 the engine applies crew crash damage natively (ApplyCrewContactDamage) right
	// before it calls OnContactDamageBig, and changes health and shock directly, so a rider's drop has no
	// hit line of its own. OnContact runs for every contact before the damage is processed: the crew's
	// vitals are taken there and written once the big tier hook fires.
	protected ref LogZ_CrewDamage m_LogZ_CrewBefore;
	protected int m_LogZ_CrewBeforeTime = -1;

	override void OnContact(string zoneName, vector localPos, IEntity other, Contact data)
	{
		super.OnContact(zoneName, localPos, other, data);

		if (!LogZ_Config.IsLoaded() || !g_Game.IsServer() || !HasCrew())
			return;

		// several zones can touch in one step, one snapshot per step is enough
		int time = g_Game.GetTime();
		if (m_LogZ_CrewBefore && time == m_LogZ_CrewBeforeTime)
			return;

		m_LogZ_CrewBefore = LogZ_CrewDamage.Take(this);
		m_LogZ_CrewBeforeTime = time;
	}

	override protected void OnContactDamageBig(float crewDmgBase)
	{
		super.OnContactDamageBig(crewDmgBase);

		LogZ_CrewDamage before = m_LogZ_CrewBefore;
		m_LogZ_CrewBefore = null;
		if (!before)
			before = LogZ_CrewDamage.Take(this);

		if (before)
			before.Write(this, crewDmgBase);
	}
}
#endif
