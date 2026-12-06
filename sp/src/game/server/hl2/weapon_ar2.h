//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: AR2 Assault Rifle - Project Brutality version with fire modes and ADS
//
// $NoKeywords: $
//=============================================================================//

#ifndef	WEAPONAR2_H
#define	WEAPONAR2_H

#include "basegrenade_shared.h"
#include "basehlcombatweapon.h"

// Fire modes for AR2 Brutal
enum AR2FireMode_t
{
	AR2_FIREMODE_FULLAUTO = 0,	// Full auto
	AR2_FIREMODE_SEMI = 1,		// Semi-auto (single shot)
};

class CWeaponAR2 : public CHLMachineGun
{
public:
	DECLARE_CLASS( CWeaponAR2, CHLMachineGun );

	CWeaponAR2();

	DECLARE_SERVERCLASS();

	// === PROJECT BRUTALITY: Fire mode state (networked) ===
	CNetworkVar( AR2FireMode_t, m_iCurrentFireMode );

	void	ItemPostFrame( void );
	void	PrimaryAttack( void );
	void	Precache( void );
	
	void	SecondaryAttack( void );
	void	DelayedAttack( void );

	const char *GetTracerType( void ) { return "AR2Tracer"; }

	void	AddViewKick( void );

	void	FireNPCPrimaryAttack( CBaseCombatCharacter *pOperator, bool bUseWeaponAngles );
	void	FireNPCSecondaryAttack( CBaseCombatCharacter *pOperator, bool bUseWeaponAngles );
	void	Operator_ForceNPCFire( CBaseCombatCharacter  *pOperator, bool bSecondary );
	void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );

	int		GetMinBurst( void ) { return 2; }
	int		GetMaxBurst( void ) { return 5; }
	float	GetFireRate( void ) { return 0.1f; }

	bool	CanHolster( void );
	bool	Reload( void );

	int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }

	Activity	GetPrimaryAttackActivity( void );
	
	void	DoImpactEffect( trace_t &tr, int nDamageType );

	virtual const Vector& GetBulletSpread( void )
	{
		// PROJECT BRUTALITY: Semi-auto is pinpoint accurate
		if ( m_iCurrentFireMode.Get() == AR2_FIREMODE_SEMI )
		{
			static Vector conePrecise = { 0.0001f, 0.0001f, 0.0001f };
			return conePrecise;
		}

		static Vector cone = VECTOR_CONE_3DEGREES;
		return cone;
	}

	const WeaponProficiencyInfo_t *GetProficiencyValues();

	// === PROJECT BRUTALITY: Fire mode cycling ===
	void CycleFireMode( void );
	int GetCurrentFireMode( void ) const { return (int)m_iCurrentFireMode.Get(); }
	
	// === PROJECT BRUTALITY: ADS (Aim Down Sights) ===
	bool IsAiming( void ) const { return m_bIsAiming; }
	void SetAiming( bool bAiming ) { m_bIsAiming = bAiming; }
	void ToggleZoom( void );
	void CheckZoomToggle( void );
	virtual void ToggleADS( void ) { ToggleZoom(); }
	virtual bool IsADS( void ) const { return m_bIsAiming.Get(); }
	virtual void ForceStopADS( void );

	// PROJECT BRUTALITY: Akimbo support
	bool	IsAkimbo( void ) const { return m_bAkimbo; }
	void	SetAkimbo( bool bAiming ) { m_bAkimbo = bAiming; }
	virtual void ToggleAkimbo( void );

	// PROJECT BRUTALITY: Start loaded when picked up (akimbo)
	virtual bool Deploy( void );

	// PROJECT BRUTALITY: Akimbo firing
	void	AKIMBO_FireLeft( void );
	void	AKIMBO_FireRight( void );

protected:

	float					m_flDelayedFire;
	bool					m_bShotDelayed;
	int						m_nVentPose;
	
	// === PROJECT BRUTALITY: Fire mode state ===
	float					m_flNextPrimaryAttackSemi;
	
	// === PROJECT BRUTALITY: ADS state ===
	CNetworkVar( bool, m_bIsAiming );

	// === PROJECT BRUTALITY: Akimbo state ===
	CNetworkVar( bool, m_bAkimbo );

	// PROJECT BRUTALITY: Akimbo separate ammo pool (right weapon)
	CNetworkVar( int, m_iAkimboClip );
	int		GetAkimboClip( void ) const { return m_iAkimboClip.Get(); }
	void	SetAkimboClip( int iClip ) { m_iAkimboClip.Set( iClip ); }
	float					m_flAimFOV;

#ifdef MAPBASE // Make act table accessible outside class
public:
#endif
	DECLARE_ACTTABLE();
	DECLARE_DATADESC();
};


#endif	//WEAPONAR2_H
