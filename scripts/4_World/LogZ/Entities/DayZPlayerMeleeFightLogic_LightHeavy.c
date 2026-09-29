/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
modded class DayZPlayerMeleeFightLogic_LightHeavy
{
	// Server-side per-swing event (WP-18). HandleHitEvent (HandleFightLogic <-
	// DayZPlayerImplement.CommandHandler, which has no server guard) calls EvaluateHit once per
	// animation hit frame, target or not, after the target the client reported was applied and
	// before ResetTarget clears it. Logged before the damage so the swing line precedes its hit lines.
	override protected void EvaluateHit(InventoryItem weapon)
	{
		if (m_Player && m_MeleeCombat)
			LogZ_WorldLogger.WithMeleeSwing(m_Player, weapon, m_MeleeCombat.GetTargetEntity(), m_MeleeCombat, m_HitType);

		super.EvaluateHit(weapon);
	}
}
#endif
