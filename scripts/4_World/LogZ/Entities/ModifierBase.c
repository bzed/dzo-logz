/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Report when a player modifier (disease, poisoning, heat stroke stage, drug, ...) starts and ends.
    \details
        Modifiers exist on the server only: PlayerBase creates its ModifiersManager under
        g_Game.IsServer() (PlayerBase.c). Activate() and Deactivate() are plain methods of
        ModifierBase that the manager's tick calls (ModifierBase.Tick); a persistent modifier that is
        restored when the player logs in goes through Activate() too (TRIGGER_EVENT_ON_CONNECT).
*/
modded class ModifierBase
{
	override void Activate()
	{
		super.Activate();

		LogZ_WorldLogger.WithPlayerState(m_Player, GetModifierID(), true, m_ActivationType == EActivationType.TRIGGER_EVENT_ON_CONNECT);
	}

	override void Deactivate(bool trigger = true)
	{
		bool wasActive = m_IsActive;

		super.Deactivate(trigger);

		if (wasActive)
			LogZ_WorldLogger.WithPlayerState(m_Player, GetModifierID(), false, false);
	}
}
#endif
