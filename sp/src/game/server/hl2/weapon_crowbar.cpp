//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:		Crowbar - an old favorite
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "basehlcombatweapon.h"
#include "player.h"
#include "gamerules.h"
#include "ammodef.h"
#include "mathlib/mathlib.h"
#include "in_buttons.h"
#include "soundent.h"
#include "basebludgeonweapon.h"
#include "vstdlib/random.h"
#include "npcevent.h"
#include "ai_basenpc.h"
#include "weapon_crowbar.h"
#include "soundent.h"
#include "eventlist.h"
#include "IEffects.h"
#include "decals.h"
#include "te.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar    sk_plr_dmg_crowbar		( "sk_plr_dmg_crowbar","0");
ConVar    sk_npc_dmg_crowbar		( "sk_npc_dmg_crowbar","0");
ConVar    sk_crowbar_heavy_charge_time( "sk_crowbar_heavy_charge_time", "0.8", FCVAR_NONE, "Time to fully charge crowbar heavy attack" );
ConVar    sk_crowbar_heavy_cooldown( "sk_crowbar_heavy_cooldown", "1.0", FCVAR_NONE, "Cooldown between heavy attacks" );
ConVar    sk_crowbar_heavy_damage_min( "sk_crowbar_heavy_damage_min", "30", FCVAR_NONE, "Min damage for uncharged heavy" );
ConVar    sk_crowbar_heavy_damage_max( "sk_crowbar_heavy_damage_max", "80", FCVAR_NONE, "Max damage for fully charged heavy" );

//-----------------------------------------------------------------------------
// CWeaponCrowbar
//-----------------------------------------------------------------------------

IMPLEMENT_SERVERCLASS_ST(CWeaponCrowbar, DT_WeaponCrowbar)
END_SEND_TABLE()

#ifndef HL2MP
LINK_ENTITY_TO_CLASS( weapon_crowbar, CWeaponCrowbar );
PRECACHE_WEAPON_REGISTER( weapon_crowbar );
#endif

acttable_t CWeaponCrowbar::m_acttable[] = 
{
	{ ACT_MELEE_ATTACK1,	ACT_MELEE_ATTACK_SWING, true },
	{ ACT_IDLE,				ACT_IDLE_ANGRY_MELEE,	false },
	{ ACT_IDLE_ANGRY,		ACT_IDLE_ANGRY_MELEE,	false },
#if EXPANDED_HL2_WEAPON_ACTIVITIES
	{ ACT_RUN,				ACT_RUN_MELEE,			false },
	{ ACT_WALK,				ACT_WALK_MELEE,			false },

	{ ACT_ARM,				ACT_ARM_MELEE,			false },
	{ ACT_DISARM,			ACT_DISARM_MELEE,		false },
#endif

#ifdef MAPBASE
	// HL2:DM activities (for third-person animations in SP)
	{ ACT_RANGE_ATTACK1,                ACT_RANGE_ATTACK_SLAM, true },
	{ ACT_HL2MP_IDLE,                    ACT_HL2MP_IDLE_MELEE,                    false },
	{ ACT_HL2MP_RUN,                    ACT_HL2MP_RUN_MELEE,                    false },
	{ ACT_HL2MP_IDLE_CROUCH,            ACT_HL2MP_IDLE_CROUCH_MELEE,            false },
	{ ACT_HL2MP_WALK_CROUCH,            ACT_HL2MP_WALK_CROUCH_MELEE,            false },
	{ ACT_HL2MP_GESTURE_RANGE_ATTACK,    ACT_HL2MP_GESTURE_RANGE_ATTACK_MELEE,    false },
	{ ACT_HL2MP_GESTURE_RELOAD,            ACT_HL2MP_GESTURE_RELOAD_MELEE,            false },
	{ ACT_HL2MP_JUMP,                    ACT_HL2MP_JUMP_MELEE,                    false },
#if EXPANDED_HL2DM_ACTIVITIES
	{ ACT_HL2MP_GESTURE_RANGE_ATTACK2,	ACT_HL2MP_GESTURE_RANGE_ATTACK2_MELEE,		false },
	{ ACT_HL2MP_WALK,					ACT_HL2MP_WALK_MELEE,						false },
#endif
#endif
};

IMPLEMENT_ACTTABLE(CWeaponCrowbar);

BEGIN_DATADESC(CWeaponCrowbar)
	DEFINE_FIELD( m_bCharging, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flChargeStartTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextHeavyAttack, FIELD_TIME ),
END_DATADESC()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CWeaponCrowbar::CWeaponCrowbar( void )
{
	m_bCharging = false;
	m_flChargeStartTime = 0.0f;
	m_flNextHeavyAttack = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Get the damage amount for the animation we're doing
// Input  : hitActivity - currently played activity
// Output : Damage amount
//-----------------------------------------------------------------------------
float CWeaponCrowbar::GetDamageForActivity( Activity hitActivity )
{
	if ( ( GetOwner() != NULL ) && ( GetOwner()->IsPlayer() ) )
		return sk_plr_dmg_crowbar.GetFloat();

	return sk_npc_dmg_crowbar.GetFloat();
}

//-----------------------------------------------------------------------------
// Purpose: Add in a view kick for this weapon
//-----------------------------------------------------------------------------
void CWeaponCrowbar::AddViewKick( void )
{
	CBasePlayer *pPlayer  = ToBasePlayer( GetOwner() );
	
	if ( pPlayer == NULL )
		return;

	QAngle punchAng;

	punchAng.x = random->RandomFloat( 1.0f, 2.0f );
	punchAng.y = random->RandomFloat( -2.0f, -1.0f );
	punchAng.z = 0.0f;
	
	pPlayer->ViewPunch( punchAng ); 
}


//-----------------------------------------------------------------------------
// Attempt to lead the target (needed because citizens can't hit manhacks with the crowbar!)
//-----------------------------------------------------------------------------
ConVar sk_crowbar_lead_time( "sk_crowbar_lead_time", "0.9" );

int CWeaponCrowbar::WeaponMeleeAttack1Condition( float flDot, float flDist )
{
	// Attempt to lead the target (needed because citizens can't hit manhacks with the crowbar!)
	CAI_BaseNPC *pNPC	= GetOwner()->MyNPCPointer();
	CBaseEntity *pEnemy = pNPC->GetEnemy();
	if (!pEnemy)
		return COND_NONE;

	Vector vecVelocity;
	vecVelocity = pEnemy->GetSmoothedVelocity( );

	// Project where the enemy will be in a little while
	float dt = sk_crowbar_lead_time.GetFloat();
	dt += random->RandomFloat( -0.3f, 0.2f );
	if ( dt < 0.0f )
		dt = 0.0f;

	Vector vecExtrapolatedPos;
	VectorMA( pEnemy->WorldSpaceCenter(), dt, vecVelocity, vecExtrapolatedPos );

	Vector vecDelta;
	VectorSubtract( vecExtrapolatedPos, pNPC->WorldSpaceCenter(), vecDelta );

	if ( fabs( vecDelta.z ) > 70 )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	Vector vecForward = pNPC->BodyDirection2D( );
	vecDelta.z = 0.0f;
	float flExtrapolatedDist = Vector2DNormalize( vecDelta.AsVector2D() );
	if ((flDist > 64) && (flExtrapolatedDist > 64))
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	float flExtrapolatedDot = DotProduct2D( vecDelta.AsVector2D(), vecForward.AsVector2D() );
	if ((flDot < 0.7) && (flExtrapolatedDot < 0.7))
	{
		return COND_NOT_FACING_ATTACK;
	}

	return COND_CAN_MELEE_ATTACK1;
}


//-----------------------------------------------------------------------------
// Animation event handlers
//-----------------------------------------------------------------------------
void CWeaponCrowbar::HandleAnimEventMeleeHit( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{
	// Trace up or down based on where the enemy is...
	// But only if we're basically facing that direction
	Vector vecDirection;
	AngleVectors( GetAbsAngles(), &vecDirection );

	CBaseEntity *pEnemy = pOperator->MyNPCPointer() ? pOperator->MyNPCPointer()->GetEnemy() : NULL;
	if ( pEnemy )
	{
		Vector vecDelta;
		VectorSubtract( pEnemy->WorldSpaceCenter(), pOperator->Weapon_ShootPosition(), vecDelta );
		VectorNormalize( vecDelta );
		
		Vector2D vecDelta2D = vecDelta.AsVector2D();
		Vector2DNormalize( vecDelta2D );
		if ( DotProduct2D( vecDelta2D, vecDirection.AsVector2D() ) > 0.8f )
		{
			vecDirection = vecDelta;
		}
	}

	Vector vecEnd;
	VectorMA( pOperator->Weapon_ShootPosition(), 50, vecDirection, vecEnd );
	CBaseEntity *pHurt = pOperator->CheckTraceHullAttack( pOperator->Weapon_ShootPosition(), vecEnd, 
		Vector(-16,-16,-16), Vector(36,36,36), sk_npc_dmg_crowbar.GetFloat(), DMG_CLUB, 0.75 );
	
	// did I hit someone?
	if ( pHurt )
	{
		// play sound
		WeaponSound( MELEE_HIT );

		// Fake a trace impact, so the effects work out like a player's crowbaw
		trace_t traceHit;
		UTIL_TraceLine( pOperator->Weapon_ShootPosition(), pHurt->GetAbsOrigin(), MASK_SHOT_HULL, pOperator, COLLISION_GROUP_NONE, &traceHit );
		ImpactEffect( traceHit );
	}
	else
	{
		WeaponSound( MELEE_MISS );
	}
}


//-----------------------------------------------------------------------------
// Animation event
//-----------------------------------------------------------------------------
void CWeaponCrowbar::Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{
	switch( pEvent->event )
	{
	case EVENT_WEAPON_MELEE_HIT:
		HandleAnimEventMeleeHit( pEvent, pOperator );
		break;

	default:
		BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
		break;
	}
}

//-----------------------------------------------------------------------------
// PROJECT BRUTALITY: Heavy attack - charged crowbar swing
//-----------------------------------------------------------------------------
void CWeaponCrowbar::ItemPostFrame( void )
{
	CBasePlayer *pOwner = ToBasePlayer( GetOwner() );
	
	if ( pOwner == NULL )
		return;

	// Check if player is charging the heavy attack
	if ( m_bCharging )
	{
		// If button released, fire attack with current charge level
		if ( !(pOwner->m_nButtons & IN_ATTACK2) )
		{
			float chargeTime = gpGlobals->curtime - m_flChargeStartTime;
			bool bFullCharge = chargeTime >= sk_crowbar_heavy_charge_time.GetFloat();
			HeavyAttack( bFullCharge );
			return;
		}
		// Player is still holding - keep charging (no auto-fire)
	}
	else
	{
		// Check for secondary attack button press to start charging
		if ( (pOwner->m_afButtonPressed & IN_ATTACK2) && (gpGlobals->curtime >= m_flNextHeavyAttack) )
		{
			m_bCharging = true;
			m_flChargeStartTime = gpGlobals->curtime;
			m_flNextSecondaryAttack = gpGlobals->curtime + 0.1f;
			// Play charge sound/animation here if available
			return;
		}
		
		// Normal primary attack
		if ( (pOwner->m_nButtons & IN_ATTACK) && (m_flNextPrimaryAttack <= gpGlobals->curtime) )
		{
			PrimaryAttack();
		}
		else
		{
			WeaponIdle();
		}
	}
}

//-----------------------------------------------------------------------------
// PROJECT BRUTALITY: Heavy attack implementation
//-----------------------------------------------------------------------------
void CWeaponCrowbar::HeavyAttack( bool bFullyCharged )
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( !pPlayer )
		return;

	// Calculate damage based on charge time
	float chargeTime = sk_crowbar_heavy_charge_time.GetFloat();
	float minDmg = sk_crowbar_heavy_damage_min.GetFloat();
	float maxDmg = sk_crowbar_heavy_damage_max.GetFloat();
	
	float chargeProgress = 1.0f;
	if ( !bFullyCharged )
	{
		chargeProgress = (gpGlobals->curtime - m_flChargeStartTime) / chargeTime;
		if ( chargeProgress < 0.0f ) chargeProgress = 0.0f;
		if ( chargeProgress > 1.0f ) chargeProgress = 1.0f;
	}
	
	// Damage scales from min to max based on charge
	float damage = minDmg + (maxDmg - minDmg) * chargeProgress;
	
	// Play animation
	Activity chargeAttackActivity = bFullyCharged ? ACT_VM_HITCENTER : ACT_VM_HITCENTER;
	SendWeaponAnim( chargeAttackActivity );
	
	// Set timing
	m_flNextPrimaryAttack = gpGlobals->curtime + SequenceDuration();
	m_flNextSecondaryAttack = gpGlobals->curtime + SequenceDuration() + 0.3f;
	m_flNextHeavyAttack = gpGlobals->curtime + SequenceDuration() + sk_crowbar_heavy_cooldown.GetFloat();
	
	// View kick - stronger for charged attack
	QAngle punchAng;
	punchAng.x = random->RandomFloat( 3.0f, 6.0f ) * chargeProgress;
	punchAng.y = random->RandomFloat( -4.0f, -2.0f ) * chargeProgress;
	punchAng.z = 0.0f;
	pPlayer->ViewPunch( punchAng ); 
	
	// Get direction
	Vector vecDir;
	AngleVectors( pPlayer->EyeAngles(), &vecDir );
	
	// Trace for hit
	Vector vecSrc = pPlayer->Weapon_ShootPosition();
	Vector vecEnd = vecSrc + vecDir * GetRange();
	
	trace_t tr;
	UTIL_TraceLine( vecSrc, vecEnd, MASK_SHOT_HULL, pPlayer, COLLISION_GROUP_NONE, &tr );
	
	// If we hit something, apply damage
	if ( tr.fraction < 1.0f && tr.m_pEnt )
	{
		CTakeDamageInfo info( GetOwner(), GetOwner(), damage, DMG_CLUB );
		
		// Stronger knockback for charged attack
		Vector vecForce = vecDir * (500.0f + 1500.0f * chargeProgress);
		CalculateMeleeDamageForce( &info, vecDir, tr.endpos );
		info.ScaleDamageForce( 2.0f * chargeProgress );
		
		if ( pPlayer && tr.m_pEnt->IsNPC() )
		{
			info.AdjustPlayerDamageInflictedForSkillLevel();
		}
		
		tr.m_pEnt->DispatchTraceAttack( info, vecDir, &tr );
		ApplyMultiDamage();
		
		// Play impact sound
		WeaponSound( MELEE_HIT );
		
		// Visual effect
		ImpactEffect( tr );
		
		// Camera shake for heavy hit (only on fully charged)
		if ( bFullyCharged )
		{
			UTIL_ScreenShake( tr.endpos, 10.0f, 150.0f, 0.5f, 128.0f, SHAKE_START, false );
		}
	}
	else
	{
		// Miss - play swing sound
		WeaponSound( MELEE_MISS );
	}
	
	m_bCharging = false;
}

//-----------------------------------------------------------------------------
// PROJECT BRUTALITY: Secondary attack override for charging
//-----------------------------------------------------------------------------
void CWeaponCrowbar::SecondaryAttack( void )
{
	// Handled in ItemPostFrame for charge logic
}
