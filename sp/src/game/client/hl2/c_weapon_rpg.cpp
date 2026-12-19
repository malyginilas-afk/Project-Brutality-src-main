//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side RPG - Project Brutality version
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "c_basehlcombatweapon.h"
#include "c_baseplayer.h"
#include "in_buttons.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// C_WeaponRPG - Client-side implementation
//=============================================================================

class C_WeaponRPG : public C_BaseHLCombatWeapon
{
	DECLARE_CLASS( C_WeaponRPG, C_BaseHLCombatWeapon );

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_WeaponRPG();

	virtual bool		ShouldDrawCrosshair( void );
	virtual float		GetFOVMultiplier( void );

private:
	C_WeaponRPG( const C_WeaponRPG & );

	bool				m_bIsAiming;
};

IMPLEMENT_CLIENTCLASS_DT( C_WeaponRPG, DT_WeaponRPG, CWeaponRPG )
	RecvPropBool( RECVINFO( m_bIsAiming ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( weapon_rpg, C_WeaponRPG );
PRECACHE_WEAPON_REGISTER( weapon_rpg );

BEGIN_PREDICTION_DATA_NO_BASE( C_WeaponRPG )
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_WeaponRPG::C_WeaponRPG()
{
	m_bIsAiming = false;
}

//-----------------------------------------------------------------------------
// Purpose: Should we draw the crosshair?
//-----------------------------------------------------------------------------
bool C_WeaponRPG::ShouldDrawCrosshair( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer )
	{
		return !m_bIsAiming;
	}

	return BaseClass::ShouldDrawCrosshair();
}

//-----------------------------------------------------------------------------
// Purpose: FOV adjustment for ADS
//-----------------------------------------------------------------------------
float C_WeaponRPG::GetFOVMultiplier( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer && m_bIsAiming )
	{
		return 0.75f;
	}

	return 1.0f;
}
