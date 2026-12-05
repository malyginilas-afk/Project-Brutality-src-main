//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side Shotgun - Project Brutality version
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
// C_WeaponShotgun - Client-side implementation
//=============================================================================

class C_WeaponShotgun : public C_BaseHLCombatWeapon
{
	DECLARE_CLASS( C_WeaponShotgun, C_BaseHLCombatWeapon );

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_WeaponShotgun();

	virtual bool		ShouldDrawCrosshair( void );
	virtual float		GetFOVMultiplier( void );

	// PROJECT BRUTALITY: TEMPORARY - akimbo viewmodel offset
	virtual bool		IsAkimbo( void ) const { return m_bAkimbo; };

	// PROJECT BRUTALITY: TEMPORARY - akimbo ammo display
	virtual int			GetAkimboClip( void ) const { return m_iAkimboClip; };

private:
	C_WeaponShotgun( const C_WeaponShotgun & );

	bool				m_bIsAiming;
	bool				m_bAkimbo;
	int					m_iAkimboClip;
};

IMPLEMENT_CLIENTCLASS_DT( C_WeaponShotgun, DT_WeaponShotgun, CWeaponShotgun )
	RecvPropBool( RECVINFO( m_bIsAiming ) ),
	RecvPropBool( RECVINFO( m_bAkimbo ) ),
	RecvPropInt( RECVINFO( m_iAkimboClip ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( weapon_shotgun, C_WeaponShotgun );
PRECACHE_WEAPON_REGISTER( weapon_shotgun );

BEGIN_PREDICTION_DATA_NO_BASE( C_WeaponShotgun )
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_WeaponShotgun::C_WeaponShotgun()
{
	m_bIsAiming = false;
	m_bAkimbo = false;
	m_iAkimboClip = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Should we draw the crosshair?
//-----------------------------------------------------------------------------
bool C_WeaponShotgun::ShouldDrawCrosshair( void )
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
float C_WeaponShotgun::GetFOVMultiplier( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer && m_bIsAiming )
	{
		return 0.75f;
	}

	return 1.0f;
}
