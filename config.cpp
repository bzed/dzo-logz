/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2025 WoozyMasta
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

class CfgMods
{
	class dzo_logz
	{
		type = "servermod";
		dir = "dzo_logz";
		name = "dzo_logz";
		version = "0.1.0";
		credits = "WoozyMasta";
		author = "WoozyMasta";
		authorID = "76561198037610867";
		hideName = 1;
		hidePicture = 1;
		defines[] = {"LOGZ"};
		dependencies[] = {"game", "world", "mission"};

		class defs
		{
			class gameScriptModule
			{
				files[] = {"dzo_logz/scripts/3_game"};
			};

			class worldScriptModule
			{
				files[] = { "dzo_logz/scripts/4_world" };
			};

			class missionScriptModule
			{
				files[] = { "dzo_logz/scripts/5_mission" };
			};
		};
	};
};

class CfgPatches
{
	class dzo_logz
	{
		requiredAddons[] = {
			"DZ_Data",
			"DZ_Scripts",
		};
	};
};
