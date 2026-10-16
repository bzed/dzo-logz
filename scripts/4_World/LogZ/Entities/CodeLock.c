/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Vanilla DayZ 1.30 digital code lock (WP-20): guesses, unlocks, locks, resets, battery and power loss.
    \details
        The server accepts a code guess from RPC_CODE_LOCK_REQUEST without a distance, rate or lockout
        check (the lockout is enforced in the client UI only), so every guess is judged by the analyzer.
        The PIN is never logged, only its length.
*/
modded class CodeLockComponent
{
	protected int m_LogZ_LastWrongMs = -1000000;
	protected int m_LogZ_Suppressed;

	static string LogZ_Flag(bool value)
	{
		if (value)
			return "1";

		return "0";
	}

	/**
	    \brief Write one code.lock line of a vanilla lock.
	    \param stage Stage before the change (CodeLockStage).
	    \param protectionActive Brute force protection before the change.
	    \param wrongCount Wrong guess counter before the change.
	*/
	void LogZ_Line(string msg, LogZ_Level lvl, PlayerBase player, int stage, bool protectionActive, int wrongCount, map<string, string> extra = null)
	{
		if (!m_Parent)
			return;

		ref map<string, string> fields = new map<string, string>();
		fields.Insert("lock_kind", "vanilla");
		fields.Insert("door_index", GetDoorIndex().ToString());
		fields.Insert("stage", typename.EnumToString(CodeLockStage, stage));
		fields.Insert("protection_active", LogZ_Flag(protectionActive));
		fields.Insert("wrong_count", wrongCount.ToString());

		if (extra) {
			foreach (string key, string value : extra)
				fields.Insert(key, value);
		}

		LogZ_WorldLogger.WithTargetLine(LogZ_Event.CODE_LOCK, msg, lvl, m_Parent, player, fields);
	}

	override protected void CheckCodeRequest(string pin, PlayerIdentity identity)
	{
		bool hadPin = m_HasPIN;
		bool wasLocked = m_IsLocked;
		bool protection = m_HasBruteForceProtection;
		int stage = m_Stage;
		int wrong = m_WrongCodeCount;

		super.CheckCodeRequest(pin, identity);

		if (!LogZ_Config.IsLoaded())
			return;

		PlayerBase player;
		if (identity)
			player = PlayerBase.Cast(identity.GetPlayer());

		ref map<string, string> extra = new map<string, string>();
		extra.Insert("pin_length", pin.Length().ToString());

		if (!hadPin) {
			if (m_HasPIN)
				LogZ_Line("code lock code set", LogZ_Level.INFO, player, stage, protection, wrong, extra);
			else
				LogZ_Line("code lock code rejected", LogZ_Level.WARN, player, stage, protection, wrong, extra);

			return;
		}

		if (!wasLocked) {
			LogZ_Line("code lock guess on open lock", LogZ_Level.WARN, player, stage, protection, wrong, extra);
			return;
		}

		if (!m_IsLocked) {
			extra.Insert("method", "code");
			LogZ_Line("code lock unlocked", LogZ_Level.INFO, player, stage, protection, wrong, extra);
			return;
		}

		// A brute-force client sends thousands of guesses a second: log at most one per window and
		// carry the number of dropped ones on the next line.
		int now = g_Game.GetTime();
		if (now - m_LogZ_LastWrongMs < LogZ_Config.Get().throttling.code_lock_ms) {
			m_LogZ_Suppressed++;
			return;
		}

		m_LogZ_LastWrongMs = now;
		if (m_LogZ_Suppressed > 0) {
			extra.Insert("suppressed", m_LogZ_Suppressed.ToString());
			m_LogZ_Suppressed = 0;
		}

		LogZ_Line("code lock wrong code", LogZ_Level.WARN, player, stage, protection, wrong, extra);
	}
}

modded class ActionInteractCodeLockItem
{
	override void OnExecuteServer(ActionData action_data)
	{
		DigitalCodeLock codeLock = DigitalCodeLock.Cast(action_data.m_Target.GetObject());
		InteractCodeLockActionData data = InteractCodeLockActionData.Cast(action_data);
		if (!codeLock || !data) {
			super.OnExecuteServer(action_data);
			return;
		}

		// vanilla clears the claim at the end of its handler
		bool claim = data.m_IsFacingBackside;
		bool hasPosition = data.m_CodeLockPosition != vector.Zero;
		bool wasLocked = codeLock.IsLocked();
		bool serverSide = codeLock.IsPlayerOnBackside(action_data.m_Player);
		CodeLockComponent comp = codeLock.GetCodeLockComponent();
		int stage = comp.GetStage();
		bool protection = comp.HasBruteForceProtection();
		int wrong = comp.GetWrongCodeCount();

		super.OnExecuteServer(action_data);

		if (!hasPosition || !LogZ_Config.IsLoaded())
			return;

		ref map<string, string> extra = new map<string, string>();
		if (claim && !serverSide) {
			extra.Insert("client_backside", "1");
			extra.Insert("server_backside", "0");
			comp.LogZ_Line("code lock side mismatch", LogZ_Level.WARN, action_data.m_Player, stage, protection, wrong, extra);
		} else if (wasLocked && !codeLock.IsLocked()) {
			extra.Insert("method", "backside");
			comp.LogZ_Line("code lock unlocked", LogZ_Level.INFO, action_data.m_Player, stage, protection, wrong, extra);
		} else if (!wasLocked && codeLock.IsLocked()) {
			comp.LogZ_Line("code lock locked", LogZ_Level.DEBUG, action_data.m_Player, stage, protection, wrong);
		}
	}
}

modded class ActionResetCodeOnCodeLock
{
	override void OnExecuteServer(ActionData action_data)
	{
		DigitalCodeLock codeLock = DigitalCodeLock.Cast(action_data.m_Target.GetObject());
		if (!codeLock) {
			super.OnExecuteServer(action_data);
			return;
		}

		CodeLockComponent comp = codeLock.GetCodeLockComponent();
		bool hadPin = codeLock.HasPIN();
		int stage = comp.GetStage();
		bool protection = comp.HasBruteForceProtection();
		int wrong = comp.GetWrongCodeCount();

		super.OnExecuteServer(action_data);

		if (hadPin && !codeLock.HasPIN() && LogZ_Config.IsLoaded())
			comp.LogZ_Line("code lock code reset", LogZ_Level.INFO, action_data.m_Player, stage, protection, wrong);
	}
}

modded class DigitalCodeLock
{
	protected bool m_LogZ_BatteryDetaching;
	protected int m_LogZ_SnapStage;
	protected bool m_LogZ_SnapProtection;
	protected int m_LogZ_SnapWrong;

	override void EEItemDetached(EntityAI item, string slot_name)
	{
		if (slot_name != ATTACHMENT_SLOT_BATTERY) {
			super.EEItemDetached(item, slot_name);
			return;
		}

		// super switches the lock off, which fires OnWorkStop and resets the lock: take the state first
		bool wasLocked = IsLocked();
		bool hadPin = HasPIN();
		m_LogZ_SnapStage = GetStage();
		m_LogZ_SnapProtection = HasBruteForceProtection();
		m_LogZ_SnapWrong = GetWrongCodeCount();

		m_LogZ_BatteryDetaching = true;
		super.EEItemDetached(item, slot_name);
		m_LogZ_BatteryDetaching = false;

		if (wasLocked || hadPin)
			g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(LogZ_BatteryRemoved, 0, false, item, wasLocked, hadPin);
	}

	// One frame later, so the battery is in its new place and its holder can be named.
	void LogZ_BatteryRemoved(EntityAI battery, bool wasLocked, bool hadPin)
	{
		if (!LogZ_Config.IsLoaded())
			return;

		PlayerBase player;
		if (battery)
			player = PlayerBase.Cast(battery.GetHierarchyRootPlayer());

		ref map<string, string> extra = new map<string, string>();
		extra.Insert("was_locked", CodeLockComponent.LogZ_Flag(wasLocked));
		extra.Insert("had_pin", CodeLockComponent.LogZ_Flag(hadPin));
		GetCodeLockComponent().LogZ_Line("code lock battery removed", LogZ_Level.WARN, player, m_LogZ_SnapStage, m_LogZ_SnapProtection, m_LogZ_SnapWrong, extra);
	}

	override void OnWorkStop()
	{
		bool wasLocked = IsLocked();
		bool hadPin = HasPIN();
		int stage = GetStage();
		bool protection = HasBruteForceProtection();
		int wrong = GetWrongCodeCount();
		Battery9V battery = GetBattery();

		super.OnWorkStop();

		// The battery pull is logged by EEItemDetached. Of the other stops only a battery that ran
		// empty is a power loss (detaching the lock from its door stops it too).
		if (m_LogZ_BatteryDetaching || (!wasLocked && !hadPin) || !battery || !LogZ_Config.IsLoaded())
			return;

		if (battery.GetCompEM().GetEnergy() > 0)
			return;

		ref map<string, string> extra = new map<string, string>();
		extra.Insert("was_locked", CodeLockComponent.LogZ_Flag(wasLocked));
		extra.Insert("had_pin", CodeLockComponent.LogZ_Flag(hadPin));
		GetCodeLockComponent().LogZ_Line("code lock power lost", LogZ_Level.WARN, null, stage, protection, wrong, extra);
	}
}
#endif
