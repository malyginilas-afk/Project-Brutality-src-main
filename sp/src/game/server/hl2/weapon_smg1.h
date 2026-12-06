//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: SMG1 - Project Brutality version with fire modes
//
// $NoKeywords: $
//=============================================================================//

#ifndef WEAPON_SMG1_H
#define WEAPON_SMG1_H
#ifdef _WIN32
#pragma once
#endif

#include "basegrenade_shared.h"
#include "basehlcombatweapon.h"

// Fire modes for SMG1 Brutal
enum SMGFireMode_t
{
	SMG_FIREMODE_FULLAUTO = 0,	// Full auto
	SMG_FIREMODE_SEMI = 1,		// Semi-auto (single shot)
};

class CWeaponSMG1 : public CHLSelectFireMachineGun
{
	DECLARE_DATADESC();
public:
	DECLARE_CLASS( CWeaponSMG1, CHLSelectFireMachineGun );

	CWeaponSMG1();

	DECLARE_SERVERCLASS();
	
	// PROJECT BRUTALITY: Fire mode state (networked)
	CNetworkVar( SMGFireMode_t, m_iCurrentFireMode );
	
	void	Precache( void );
	void	AddViewKick( void );
	void	SecondaryAttack( void );
	virtual void	PrimaryAttack( void );

	// PROJECT BRUTALITY: Fire mode cycling
	void	CycleFireMode( void );
	int		GetCurrentFireMode( void ) const { return (int)m_iCurrentFireMode.Get(); }

	// PROJECT BRUTALITY: ADS (Aim Down Sights)
	bool	IsAiming( void ) const { return m_bIsAiming; }
	void	SetAiming( bool bAiming ) { m_bIsAiming = bAiming; }
	void	ToggleZoom( void );
	void	CheckZoomToggle( void );
	virtual void ToggleADS( void ) { ToggleZoom(); }
	virtual bool IsADS( void ) const;
	virtual void ForceStopADS( void );

	// PROJECT BRUTALITY: Akimbo support
	bool	IsAkimbo( void ) const { return m_bAkimbo; }
	void	SetAkimbo( bool bAiming ) { m_bAkimbo = bAiming; }
	virtual void ToggleAkimbo( void );

	// PROJECT BRUTALITY: Akimbo separate ammo pool (right weapon)
	CNetworkVar( int, m_iAkimboClip );
	int		GetAkimboClip( void ) const { return m_iAkimboClip.Get(); }
	void	SetAkimboClip( int iClip ) { m_iAkimboClip.Set( iClip ); }

	// PROJECT BRUTALITY: Start loaded when picked up (akimbo)
	virtual bool Deploy( void );

	// PROJECT BRUTALITY: Akimbo firing
	void	AKIMBO_FireLeft( void );
	void	AKIMBO_FireRight( void );

	virtual void ItemPostFrame( void );

	int		GetMinBurst() { return 2; }
	int		GetMaxBurst() { return 5; }

	virtual void Equip( CBaseCombatCharacter *pOwner );
	bool	Reload( void );

	float	GetFireRate( void ) { return 0.075f; }	// 13.3hz
	int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
	int		WeaponRangeAttack2Condition( float flDot, float flDist );
	Activity	GetPrimaryAttackActivity( void );

	virtual const Vector& GetBulletSpread( void )
	{
		// PROJECT BRUTALITY: Semi-auto is pinpoint accurate
		if ( m_iCurrentFireMode.Get() == SMG_FIREMODE_SEMI )
		{
			static Vector conePrecise = { 0.0001f, 0.0001f, 0.0001f };
			return conePrecise;
		}

		static const Vector cone = VECTOR_CONE_5DEGREES;
		return cone;
	}

	const WeaponProficiencyInfo_t *GetProficiencyValues();

	void FireNPCPrimaryAttack( CBaseCombatCharacter *pOperator, Vector &vecShootOrigin, Vector &vecShootDir );
	void Operator_ForceNPCFire( CBaseCombatCharacter  *pOperator, bool bSecondary );
	void Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );

	DECLARE_ACTTABLE();

protected:

	Vector	m_vecTossVelocity;
	float	m_flNextGrenadeCheck;

	float				m_flNextPrimaryAttackSemi;

	// PROJECT BRUTALITY: ADS state
	CNetworkVar( bool, m_bIsAiming );

	// PROJECT BRUTALITY: Akimbo state
	CNetworkVar( bool, m_bAkimbo );
	float				m_flAimFOV;
};

#endif // WEAPON_SMG1_H
