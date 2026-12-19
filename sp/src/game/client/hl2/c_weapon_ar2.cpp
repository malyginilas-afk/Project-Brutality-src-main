//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side AR2 Assault Rifle - Project Brutality version
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "c_basehlcombatweapon.h"
#include "c_baseplayer.h"
#include "in_buttons.h"
#include "model_types.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// C_WeaponAR2 - Client-side implementation
//=============================================================================

class C_WeaponAR2 : public C_BaseHLCombatWeapon
{
	DECLARE_CLASS( C_WeaponAR2, C_BaseHLCombatWeapon );

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_WeaponAR2();

	virtual void		OnDataChanged( DataUpdateType_t updateType );
	virtual void		ClientThink( void );
	virtual void		DrawCrosshair( void );

	virtual bool		ShouldDrawCrosshair( void );

	virtual float		GetFOVMultiplier( void );

	// === PROJECT BRUTALITY: Fire mode display ===
	virtual void		GetViewModel( void );

	// PROJECT BRUTALITY: TEMPORARY - akimbo viewmodel offset
	virtual bool		IsAkimbo( void ) const { return m_bAkimbo; };

	// PROJECT BRUTALITY: TEMPORARY - akimbo ammo display
	virtual int			GetAkimboClip( void ) const { return m_iAkimboClip; };

	// PROJECT BRUTALITY: fire mode accessors
	virtual int				GetCurrentFireMode( void ) const { return m_iCurrentFireMode; }
	bool					GetIsAiming( void ) const { return m_bIsAiming; }

private:
	C_WeaponAR2( const C_WeaponAR2 & );

	// PROJECT BRUTALITY: ADS state (synced from server via RecvTable)
	bool				m_bPrevAiming;
	float				m_flAimFOV;
	int					m_iCurrentFireMode;
	bool				m_bIsAiming;
	bool				m_bAkimbo;
	int					m_iAkimboClip;
};

IMPLEMENT_CLIENTCLASS_DT( C_WeaponAR2, DT_WeaponAR2, CWeaponAR2 )
	RecvPropInt( RECVINFO( m_iCurrentFireMode ) ),
	RecvPropBool( RECVINFO( m_bIsAiming ) ),
	RecvPropBool( RECVINFO( m_bAkimbo ) ),
	RecvPropInt( RECVINFO( m_iAkimboClip ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( weapon_ar2, C_WeaponAR2 );
PRECACHE_WEAPON_REGISTER( weapon_ar2 );

BEGIN_PREDICTION_DATA_NO_BASE( C_WeaponAR2 )
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_WeaponAR2::C_WeaponAR2()
{
	m_bPrevAiming = false;
	m_flAimFOV = 0.0f;
	m_iCurrentFireMode = 0; // AR2_FIREMODE_FULLAUTO
	m_bIsAiming = false;
	m_bAkimbo = false;
	m_iAkimboClip = 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_WeaponAR2::OnDataChanged( DataUpdateType_t updateType )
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
void C_WeaponAR2::ClientThink( void )
{
	BaseClass::ClientThink();

	// Detect ADS state changes
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer )
	{
		bool bAiming = ( pPlayer->m_nButtons & IN_ATTACK2 ) != 0;
		if ( bAiming != m_bPrevAiming )
		{
			m_bIsAiming = bAiming;
			m_bPrevAiming = bAiming;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Custom crosshair handling
//-----------------------------------------------------------------------------
void C_WeaponAR2::DrawCrosshair( void )
{
	// Draw standard HL2 crosshair
	BaseClass::DrawCrosshair();
}

//-----------------------------------------------------------------------------
// Purpose: Should we draw the crosshair?
//-----------------------------------------------------------------------------
bool C_WeaponAR2::ShouldDrawCrosshair( void )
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
// Purpose: FOV adjustment for ADS
//-----------------------------------------------------------------------------
float C_WeaponAR2::GetFOVMultiplier( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer && m_bIsAiming )
	{
		// Zoom to 75% FOV (25% zoom)
		return 0.75f;
	}

	return 1.0f; // Normal FOV
}

//-----------------------------------------------------------------------------
// Purpose: Get view model for third-person or other visibility
//-----------------------------------------------------------------------------
void C_WeaponAR2::GetViewModel( void )
{
	BaseClass::GetViewModel();
}
