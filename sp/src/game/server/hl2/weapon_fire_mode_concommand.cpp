//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Console command for cycling weapon fire modes
//			Project Brutality
//
//=============================================================================//

#include "cbase.h"
#include "player.h"
#include "basecombatweapon.h"
#include "convar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// Cycle Fire Mode Command
//=============================================================================

void CC_CycleFireMode( void )
{
	CBasePlayer *pPlayer = ToBasePlayer( UTIL_GetCommandClient() );
	if ( !pPlayer )
		return;

	CBaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
	if ( !pWeapon )
		return;

	// PROJECT BRUTALITY: virtual call to CycleFireMode on any weapon
	pWeapon->CycleFireMode();
}

static ConCommand cc_cyclefire( "cyclefire", CC_CycleFireMode, "Cycle weapon fire mode" );
