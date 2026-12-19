//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crossbow - Project Brutality version with fire modes
//
// $NoKeywords: $
//=============================================================================//

#ifndef WEAPON_CROSSBOW_H
#define WEAPON_CROSSBOW_H
#ifdef _WIN32
#pragma once
#endif

#include "basehlcombatweapon.h"
#include "Sprite.h"

// Fire modes for Crossbow Brutal
enum CrossbowFireMode_t
{
	CROSSBOW_FIREMODE_NORMAL = 0,		// Normal bolt
	CROSSBOW_FIREMODE_EXPLOSIVE = 1,	// Explosive bolt
};

class CWeaponCrossbow : public CBaseHLCombatWeapon
{
public:
	DECLARE_CLASS( CWeaponCrossbow, CBaseHLCombatWeapon );

	CWeaponCrossbow( void );

	virtual void	Precache( void );
	virtual void	PrimaryAttack( void );
	virtual void	SecondaryAttack( void );
	virtual bool	Deploy( void );
	virtual void	Drop( const Vector &vecVelocity );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual bool	Reload( void );
#ifdef MAPBASE
	virtual void	Reload_NPC( bool bPlaySound = true );
#endif
	virtual void	ItemPostFrame( void );
	virtual void	ItemBusyFrame( void );
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );
#ifdef MAPBASE
	virtual void	Operator_ForceNPCFire( CBaseCombatCharacter *pOperator, bool bSecondary );
#endif
	virtual bool	SendWeaponAnim( int iActivity );
	virtual bool	IsWeaponZoomed() { return m_bInZoom; }

	bool	ShouldDisplayHUDHint() { return true; }

#ifdef MAPBASE
	int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }

	virtual int	GetMinBurst() { return 1; }
	virtual int	GetMaxBurst() { return 1; }

	virtual float	GetMinRestTime( void ) { return 3.0f; } // 1.5f
	virtual float	GetMaxRestTime( void ) { return 3.0f; } // 2.0f

	virtual float GetFireRate( void )  { return 5.0f; }

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone = VECTOR_CONE_15DEGREES;
		if (!GetOwner() || !GetOwner()->IsNPC())
			return cone;

		static Vector NPCCone = VECTOR_CONE_5DEGREES;

		return NPCCone;
	}
#endif

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
#ifdef MAPBASE
	DECLARE_ACTTABLE();
#endif

	// PROJECT BRUTALITY: Fire mode cycling
	void	CycleFireMode( void );
	int		GetCurrentFireMode( void ) const { return m_iCurrentFireMode.Get(); }

	// PROJECT BRUTALITY: Fire mode state (networked)
	CNetworkVar( int, m_iCurrentFireMode );

private:

	void	StopEffects( void );
	void	SetSkin( int skinNum );
	void	CheckZoomToggle( void );
	void	FireBolt( void );
	void	FireExplosiveBolt( void );
#ifdef MAPBASE
	void	SetBolt( int iSetting );
	void	FireNPCBolt( CAI_BaseNPC *pOwner, Vector &vecShootOrigin, Vector &vecShootDir );
#endif
	void	ToggleZoom( void );
	virtual void ToggleADS( void ) { ToggleZoom(); }

	// Various states for the crossbow's charger
	enum ChargerState_t
	{
		CHARGER_STATE_START_LOAD,
		CHARGER_STATE_START_CHARGE,
		CHARGER_STATE_READY,
		CHARGER_STATE_DISCHARGE,
		CHARGER_STATE_OFF,
	};

	void	CreateChargerEffects( void );
	void	SetChargerState( ChargerState_t state );
	void	DoLoadEffect( void );

	// Charger effects
	ChargerState_t		m_nChargeState;
	CHandle<CSprite>	m_hChargerSprite;

	bool				m_bInZoom;
	bool				m_bMustReload;
	bool				m_bReloadNoAmmo;	// PROJECT BRUTALITY: Reload without consuming ammo (mode change)
};

#endif // WEAPON_CROSSBOW_H
