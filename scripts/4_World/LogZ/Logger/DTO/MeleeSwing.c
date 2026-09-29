/*
    SPDX-License-Identifier: GPL-3.0-or-later
    Copyright (c) 2026 Bernd Zeimetz <bernd@bzed.de>
    Source: https://github.com/woozymasta/logz
*/

#ifdef SERVER
/**
    \brief What the server knows about one melee swing (top-level "swing" key, WP-18).
    \details
        Written at the animation's hit frame (HandleHitEvent -> EvaluateHit), once per swing, whether
        or not the swing hits anything. The target, hit position, zone and finisher are what the
        CLIENT reported through INPUT_UDT_MELEE_TARGET (the server never runs TargetSelection,
        it is #ifndef SERVER), so they are claims. The rest is server truth.
*/
class LogZ_DTO_MeleeSwing
{
	string hit_type; // EMeleeHitType name: LIGHT, HEAVY, SPRINT, KICK, FINISHER_*, WPN_*
	int weapon_mode; // DayZPlayerImplementMeleeCombat.GetWeaponMode(): index into the item's melee modes
	bool has_target; // the client named a target entity
	vector hit_pos; // claimed world hit position, 0 0 0 when none
	int hit_zone_idx; // claimed hit component, -1 when none
	int finisher_type; // claimed finisher type, -1 when none
	int stance; // HumanMovementState m_iStanceIdx
	int movement; // HumanMovementState m_iMovement: 0 idle, 1 walk, 2 run, 3 sprint
	float speed; // horizontal speed of the swinger in m/s
	float stamina;

	void LogZ_DTO_MeleeSwing(PlayerBase player, DayZPlayerImplementMeleeCombat combat, EMeleeHitType type, bool target)
	{
		hit_type = EnumTools.EnumToString(EMeleeHitType, type);
		weapon_mode = combat.GetWeaponMode();
		has_target = target;
		hit_pos = combat.GetHitPos();
		hit_zone_idx = combat.GetHitZoneIdx();
		finisher_type = combat.GetFinisherType();

		HumanMovementState state = new HumanMovementState();
		player.GetMovementState(state);
		stance = state.m_iStanceIdx;
		movement = state.m_iMovement;

		vector velocity = GetVelocity(player);
		speed = Math.Sqrt(velocity[0] * velocity[0] + velocity[2] * velocity[2]);
		stamina = player.GetStatStamina().Get();
	}
}
#endif
