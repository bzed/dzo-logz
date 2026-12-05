/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief Health and shock of a vehicle's crew before a crash, to log what the crash did (WP-23).
    \details
        Crew crash damage changes health and shock directly and never raises EEHitBy, so a drop in a
        rider's vitals has no hit line. Since DayZ 1.30.164423 the engine applies it natively
        (Transport.ApplyCrewContactDamage) just before OnContactDamageBig: CarScript and
        MotorbikeScript Take in OnContact and Write in OnContactDamageBig.
*/
class LogZ_CrewDamage
{
	protected ref array<int> m_Seats = new array<int>();
	protected ref array<Man> m_Men = new array<Man>();
	protected ref array<float> m_Health = new array<float>();
	protected ref array<float> m_Shock = new array<float>();

	/**
	    \brief Snapshot the seated crew of a vehicle; null when nobody is seated.
	*/
	static LogZ_CrewDamage Take(Transport veh)
	{
		LogZ_CrewDamage snap = new LogZ_CrewDamage();
		int crewSize = veh.CrewSize();
		for (int i = 0; i < crewSize; ++i) {
			Man man = Man.Cast(veh.CrewMember(i));
			if (!man)
				continue;

			snap.m_Seats.Insert(i);
			snap.m_Men.Insert(man);
			snap.m_Health.Insert(man.GetHealth("", "Health"));
			snap.m_Shock.Insert(man.GetHealth("", "Shock"));
		}

		if (snap.m_Seats.Count() == 0)
			return null;

		return snap;
	}

	/**
	    \brief Write the "transport crew damage" line with the vitals before and after.
	*/
	void Write(Transport veh, float dmg)
	{
		if (!LogZ_Config.IsLoaded())
			return;

		string crew = "[";
		for (int i = 0; i < m_Seats.Count(); ++i) {
			Man man = m_Men[i];
			if (!man)
				continue;

			string steamId;
			PlayerIdentity identity = man.GetIdentity();
			if (identity)
				steamId = identity.GetPlainId();
			else
				steamId = "";

			if (crew != "[")
				crew += ",";

			crew += string.Format("{\"seat\":%1,\"steam_id\":\"%2\",\"health_before\":%3,\"health_after\":%4,\"shock_before\":%5,\"shock_after\":%6}",
			                      m_Seats[i], steamId, m_Health[i], man.GetHealth("", "Health"), m_Shock[i], man.GetHealth("", "Shock"));
		}

		crew += "]";

		ref map<string, string> extra = new map<string, string>();
		extra.Insert("dmg", dmg.ToString());
		extra.Insert("crew", crew);
		LogZ_WorldLogger.WithTargetLine(LogZ_Event.TRANSPORT_HIT, "transport crew damage", LogZ_Level.INFO, veh, null, extra);
	}
}
#endif
