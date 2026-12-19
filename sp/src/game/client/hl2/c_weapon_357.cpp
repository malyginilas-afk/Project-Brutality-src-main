//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side 357 - Project Brutality version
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
// C_Weapon357 - Client-side implementation
//=============================================================================

class C_Weapon357 : public C_BaseHLCombatWeapon
{
	DECLARE_CLASS( C_Weapon357, C_BaseHLCombatWeapon );

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_Weapon357();

	virtual bool		ShouldDrawCrosshair( void );
	virtual float		GetFOVMultiplier( void );

	// PROJECT BRUTALITY: TEMPORARY - akimbo viewmodel offset
	virtual bool		IsAkimbo( void ) const { return m_bAkimbo; };

	// PROJECT BRUTALITY: TEMPORARY - akimbo ammo display
	virtual int			GetAkimboClip( void ) const { return m_iAkimboClip; };

private:
	C_Weapon357( const C_Weapon357 & );

	bool				m_bIsAiming;
	bool				m_bAkimbo;
	int					m_iAkimboClip;
};

IMPLEMENT_CLIENTCLASS_DT( C_Weapon357, DT_Weapon357, CWeapon357 )
	RecvPropBool( RECVINFO( m_bIsAiming ) ),
	RecvPropBool( RECVINFO( m_bAkimbo ) ),
	RecvPropInt( RECVINFO( m_iAkimboClip ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( weapon_357, C_Weapon357 );
PRECACHE_WEAPON_REGISTER( weapon_357 );

BEGIN_PREDICTION_DATA_NO_BASE( C_Weapon357 )
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_Weapon357::C_Weapon357()
{
	m_bIsAiming = false;
	m_bAkimbo = false;
	m_iAkimboClip = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Should we draw the crosshair?
//-----------------------------------------------------------------------------
bool C_Weapon357::ShouldDrawCrosshair( void )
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
float C_Weapon357::GetFOVMultiplier( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer && m_bIsAiming )
	{
		return 0.75f;
	}

	return 1.0f;
}
