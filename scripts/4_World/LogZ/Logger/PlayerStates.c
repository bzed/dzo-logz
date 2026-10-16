/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Which player modifiers logz reports as health states.
    \details
        A player modifier (vanilla ModifiersManager, server only) is a disease, an exposure, a drug or a
        heat stroke stage. Many of them change health, shock, water or energy by AddHealth/SetHealth, which
        produces no hit line: without the state a health drop has no visible cause. Modifiers that are
        active on every player all the time (temperature, hunger, thirst, stamina, ...) are left out, and so is
        MDF_UNCONSCIOUSNESS: every faint would add a start/end pair next to "player start/stop unconscious".
*/
class LogZ_PlayerStates
{
	protected static ref map<int, bool> s_Tracked;

	protected static void Init()
	{
		s_Tracked = new map<int, bool>();

		array<int> ids = {
			eModifiers.MDF_BURNING, eModifiers.MDF_FEVER, eModifiers.MDF_COMMON_COLD, eModifiers.MDF_INFLUENZA,
			eModifiers.MDF_PNEUMONIA, eModifiers.MDF_CHOLERA, eModifiers.MDF_SALMONELLA, eModifiers.MDF_POISONING,
			eModifiers.MDF_HEMOLYTIC_REACTION, eModifiers.MDF_BRAIN, eModifiers.MDF_HEART_ATTACK, eModifiers.MDF_STUFFED,
			eModifiers.MDF_VOMITSTUFFED, eModifiers.MDF_BROKEN_LEGS, eModifiers.MDF_BROKEN_ARMS, eModifiers.MDF_BLEEDING,
			eModifiers.MDF_BLINDED, eModifiers.MDF_TREMOR, eModifiers.MDF_SHOCK_DAMAGE, eModifiers.MDF_TOXICITY,
			eModifiers.MDF_WOUND_INFECTION, eModifiers.MDF_WOUND_INFECTION1, eModifiers.MDF_WOUND_INFECTION2,
			eModifiers.MDF_CONTAMINATION1, eModifiers.MDF_CONTAMINATION2, eModifiers.MDF_CONTAMINATION3,
			eModifiers.MDF_AREAEXPOSURE, eModifiers.MDF_DROWNING, eModifiers.MDF_HEAVYMETAL1, eModifiers.MDF_HEAVYMETAL2,
			eModifiers.MDF_HEAVYMETAL3, eModifiers.MDF_SANDSTORM_EXPOSURE_STATIC, eModifiers.MDF_SANDSTORM_EXPOSURE_DYNAMIC,
			eModifiers.MDF_PARTICLES_BREATH, eModifiers.MDF_PARTICLES_EYES, eModifiers.MDF_HEAT_STROKE1,
			eModifiers.MDF_HEAT_STROKE2, eModifiers.MDF_HEAT_STROKE3, eModifiers.MDF_HEAT_STROKE4,
			eModifiers.MDF_MORPHINE, eModifiers.MDF_PAINKILLERS, eModifiers.MDF_EPINEPHRINE, eModifiers.MDF_ANTIBIOTICS,
			eModifiers.MDF_CHARCOAL, eModifiers.MDF_CHELATION, eModifiers.MDF_SALINE, eModifiers.MDF_IMMUNITYBOOST,
			eModifiers.MDF_DISINFECTION
		};

		foreach (int id : ids)
			s_Tracked.Insert(id, true);
	}

	/**
	    \brief True for a modifier id that is reported as a health state.
	*/
	static bool IsTracked(int id)
	{
		if (!s_Tracked)
			Init();

		return s_Tracked.Contains(id);
	}

	/**
	    \brief State name of a modifier id: the eModifiers name without "MDF_" (HEAT_STROKE2, POISONING, ...).
	*/
	static string Name(int id)
	{
		string name = EnumTools.EnumToString(eModifiers, id);
		if (name.Length() > 4 && name.Substring(0, 4) == "MDF_")
			name = name.Substring(4, name.Length() - 4);

		return name;
	}

	/**
	    \brief Append the names of the player's active tracked states to names.
	*/
	static void Collect(PlayerBase player, array<string> names)
	{
		if (!player || !names)
			return;

		ModifiersManager manager = player.GetModifiersManager();
		if (!manager)
			return;

		foreach (ModifierBase modifier : manager.m_ModifierListArray) {
			if (modifier && modifier.IsActive() && IsTracked(modifier.GetModifierID()))
				names.Insert(Name(modifier.GetModifierID()));
		}
	}
}
#endif
