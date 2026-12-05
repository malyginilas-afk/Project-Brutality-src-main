//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side SMG1 Assault Rifle - Project Brutality version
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
// C_WeaponSMG1 - Client-side implementation
//=============================================================================

class C_WeaponSMG1 : public C_BaseHLCombatWeapon
{
	DECLARE_CLASS( C_WeaponSMG1, C_BaseHLCombatWeapon );

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_WeaponSMG1();

	virtual void		OnDataChanged( DataUpdateType_t updateType );
	virtual void		ClientThink( void );
	virtual void		DrawCrosshair( void );

	virtual bool		ShouldDrawCrosshair( void );
	virtual float		GetFOVMultiplier( void );

	// PROJECT BRUTALITY: fire mode accessors
	virtual void		PrimaryAttack( void );
	virtual void		SecondaryAttack( void );
	virtual void		CycleFireMode( void );

	// PROJECT BRUTALITY: fire mode accessors
	virtual int					GetCurrentFireMode( void ) const;
	bool					GetIsAiming( void ) const;

	// PROJECT BRUTALITY: TEMPORARY - akimbo viewmodel offset
	virtual bool		IsAkimbo( void ) const { return m_bAkimbo; };

	// PROJECT BRUTALITY: TEMPORARY - akimbo ammo display
	virtual int			GetAkimboClip( void ) const { return m_iAkimboClip; };

private:
	// PROJECT BRUTALITY: fire mode + ADS state (synced from server via RecvTable)
	int					m_iCurrentFireMode;
	bool				m_bIsAiming;
	bool				m_bAkimbo;
	int					m_iAkimboClip;

	C_WeaponSMG1( const C_WeaponSMG1 & );
};

IMPLEMENT_CLIENTCLASS_DT( C_WeaponSMG1, DT_WeaponSMG1, CWeaponSMG1 )
	RecvPropInt( RECVINFO( m_iCurrentFireMode ) ),
	RecvPropBool( RECVINFO( m_bIsAiming ) ),
	RecvPropBool( RECVINFO( m_bAkimbo ) ),
	RecvPropInt( RECVINFO( m_iAkimboClip ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( weapon_smg1, C_WeaponSMG1 );
PRECACHE_WEAPON_REGISTER( weapon_smg1 );

BEGIN_PREDICTION_DATA_NO_BASE( C_WeaponSMG1 )
END_PREDICTION_DATA()

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_WeaponSMG1::C_WeaponSMG1()
{
	m_iCurrentFireMode = 0; // SMG_FIREMODE_FULLAUTO
	m_bIsAiming = false;
	m_bAkimbo = false;
	m_iAkimboClip = 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_WeaponSMG1::OnDataChanged( DataUpdateType_t updateType )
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
void C_WeaponSMG1::ClientThink( void )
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
void C_WeaponSMG1::DrawCrosshair( void )
{
	// Draw standard HL2 crosshair
	BaseClass::DrawCrosshair();
}

//-----------------------------------------------------------------------------
// Purpose: Should we draw the crosshair?
//-----------------------------------------------------------------------------
bool C_WeaponSMG1::ShouldDrawCrosshair( void )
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

// PROJECT BRUTALITY: Primary attack with fire mode dispatch (Full Auto / Semi)
void C_WeaponSMG1::PrimaryAttack( void )
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( !pPlayer )
		return;

	BaseClass::PrimaryAttack();
}

// PROJECT BRUTALITY: Secondary attack for SMG1 - retain grenade throw
void C_WeaponSMG1::SecondaryAttack( void )
{
	// Check if we have a grenade to throw
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( !pPlayer || !pPlayer->GetAmmoCount( m_iSecondaryAmmoType ) )
	{
		return;
	}

	// If we're in semi-auto fire mode, throw a grenade
	if ( m_iCurrentFireMode == 1 ) // SMG_FIREMODE_SEMI
	{
		// Throw the grenade using BaseClass::SecondaryAttack
		BaseClass::SecondaryAttack();
	}
	else
	{
		// Change fire mode in full auto
		CycleFireMode();
	}
}

// PROJECT BRUTALITY: Cycle fire mode (Full Auto <-> Semi-Auto)
void C_WeaponSMG1::CycleFireMode( void )
{
	m_iCurrentFireMode = ( m_iCurrentFireMode + 1 ) % 2;

	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( pPlayer )
	{
		const char *pszModeNames[] = { "Full Auto", "Semi-Auto" };
		char szBuf[128];
		Q_snprintf( szBuf, sizeof( szBuf ), "SMG1 Mode: %s\n", pszModeNames[m_iCurrentFireMode] );
		ClientPrint( pPlayer, HUD_PRINTNOTIFY, szBuf );
		WeaponSound( SPECIAL1 );
	}
}

// PROJECT BRUTALITY: Get fire mode
int C_WeaponSMG1::GetCurrentFireMode() const
{
	return m_iCurrentFireMode;
}

// PROJECT BRUTALITY: Check if player is aiming
bool C_WeaponSMG1::GetIsAiming() const
{
	return m_bIsAiming;
}

float C_WeaponSMG1::GetFOVMultiplier( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && GetOwner() == pPlayer && m_bIsAiming )
	{
		return 0.75f;
	}
	return 1.0f;
}