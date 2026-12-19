//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side Crossbow - Project Brutality version
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "c_basehlcombatweapon.h"
#include "c_baseplayer.h"
#include "in_buttons.h"
#include "model_types.h"
#include "tier1/strtools.h" // for UTIL_VarArgs

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// C_WeaponCrossbow - Client-side implementation
//=============================================================================

class C_WeaponCrossbow : public C_BaseHLCombatWeapon
{
	DECLARE_CLASS( C_WeaponCrossbow, C_BaseHLCombatWeapon );

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_WeaponCrossbow();

	virtual void		OnDataChanged( DataUpdateType_t updateType );
	virtual void		ClientThink( void );
	virtual void		DrawCrosshair( void );

	virtual bool		ShouldDrawCrosshair( void );

	virtual float		GetFOVMultiplier( void );

	// PROJECT BRUTALITY: fire mode accessors
	virtual void		CycleFireMode( void );

	virtual int					GetCurrentFireMode( void ) const { return m_iCurrentFireMode; }
	bool					GetIsAiming( void ) const { return m_bIsAiming; }

private:
	C_WeaponCrossbow( const C_WeaponCrossbow & );

	// PROJECT BRUTALITY: fire mode state
	int					m_iCurrentFireMode;
	bool				m_bIsAiming;
};

IMPLEMENT_CLIENTCLASS_DT( C_WeaponCrossbow, DT_WeaponCrossbow, CWeaponCrossbow )
	RecvPropInt( RECVINFO( m_iCurrentFireMode ) ),
	RecvPropBool( RECVINFO( m_bIsAiming ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( weapon_crossbow, C_WeaponCrossbow );
PRECACHE_WEAPON_REGISTER( weapon_crossbow );

BEGIN_PREDICTION_DATA_NO_BASE( C_WeaponCrossbow )
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_WeaponCrossbow::C_WeaponCrossbow()
{
	m_iCurrentFireMode = 0; // CROSSBOW_FIREMODE_NORMAL
	m_bIsAiming = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_WeaponCrossbow::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		// Start our think function
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Client-side think for interpolation and effects
//-----------------------------------------------------------------------------
void C_WeaponCrossbow::ClientThink( void )
{
	BaseClass::ClientThink();

	// Detect ADS state changes
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer )
	{
		bool bAiming = ( pPlayer->m_nButtons & IN_ATTACK2 ) != 0;
		if ( bAiming != m_bIsAiming )
		{
			m_bIsAiming = bAiming;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Custom crosshair handling
//-----------------------------------------------------------------------------
void C_WeaponCrossbow::DrawCrosshair( void )
{
	// Draw standard HL2 crosshair
	BaseClass::DrawCrosshair();
}

//-----------------------------------------------------------------------------
// Purpose: Should we draw the crosshair?
//-----------------------------------------------------------------------------
bool C_WeaponCrossbow::ShouldDrawCrosshair( void )
{
	// Check if player is aiming down sights
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer )
	{
		// If aiming, don't draw standard crosshair (ADS reticle will be drawn instead)
		return !m_bIsAiming;
	}

	return BaseClass::ShouldDrawCrosshair();
}

//-----------------------------------------------------------------------------
// Purpose: FOV adjustment for ADS (crossbow uses suit zoom)
//-----------------------------------------------------------------------------
float C_WeaponCrossbow::GetFOVMultiplier( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer && m_bIsAiming )
	{
		// Crossbow zooms via suit zoom, but still apply a small multiplier
		return 0.75f;
	}

	return 1.0f; // Normal FOV
}

// PROJECT BRUTALITY: Cycle fire mode (Normal <-> Explosive)
void C_WeaponCrossbow::CycleFireMode( void )
{
	m_iCurrentFireMode = ( m_iCurrentFireMode + 1 ) % 2;

	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( pPlayer )
	{
		const char *pszModeNames[] = { "Normal", "Explosive" };
		char szBuf[128];
		Q_snprintf( szBuf, sizeof( szBuf ), "Crossbow Mode: %s\n", pszModeNames[m_iCurrentFireMode] );
		ClientPrint( pPlayer, HUD_PRINTNOTIFY, szBuf );
		WeaponSound( SPECIAL1 );
	}
}
