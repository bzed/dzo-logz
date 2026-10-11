/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

// LogZ hooks for DayZ Expansion (BaseBuilding code locks, Core teleport telemetry), a separate
// addon so that its scripts compile after Expansion's: a modded class can only override methods
// that an earlier addon defined, and CfgPatches requiredAddons is what orders addons. LogZ itself
// never depends on Expansion; each part's scripts are also wrapped in their own
// #ifdef (EXPANSIONMODBASEBUILDING, EXPANSIONMODCORE), so a server missing one Expansion module
// still boots the other part cleanly (a missing requiredAddon is only a warning in DayZ).

class CfgMods
{
	class dzo_logz_Expansion
	{
		type = "servermod";
		dir = "dzo_logz_expansion";
		name = "dzo_logz - DayZ Expansion hooks";
		credits = "WoozyMasta";
		author = "WoozyMasta";
		hideName = 1;
		hidePicture = 1;
		dependencies[] = {"world"};

		class defs
		{
			class worldScriptModule
			{
				files[] = { "dzo_logz_expansion/scripts/4_world" };
			};
		};
	};
};

class CfgPatches
{
	class dzo_logz_Expansion_BaseBuilding
	{
		requiredAddons[] = {
			"dzo_logz",
			"DayZExpansion_BaseBuilding_Scripts",
		};
	};
	class dzo_logz_Expansion_Core
	{
		requiredAddons[] = {
			"dzo_logz",
			"DayZExpansion_Core_Scripts",
		};
	};
};
