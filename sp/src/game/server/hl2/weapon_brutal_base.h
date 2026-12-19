#ifndef WEAPON_BRUTAL_BASE_H
#define WEAPON_BRUTAL_BASE_H

#ifdef _WIN32
#pragma once
#endif

#include "basehlcombatweapon.h"

//=============================================================================
// Project Brutality: Базовый класс оружия
//
// Расширяет CBaseHLCombatWeapon улучшенной боевой системой:
// - Акимбо-стрельба
// - Сфокусированная прицеливание
// - Альтернативные режимы стрельбы
//=============================================================================

class CWeaponBrutalBase : public CBaseHLCombatWeapon
{
	DECLARE_CLASS( CWeaponBrutalBase, CBaseHLCombatWeapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CWeaponBrutalBase();

	// Двойная стрельба (акимбо)
	virtual void DualFire( CBasePlayer *pOwner ) { /* Заглушка */ }

	// Фокусированное прицеливание
	virtual bool IsAimingDown() const { return m_bAimingDown; }
	virtual void StartAim() { m_bAimingDown = true; }
	virtual void StopAim() { m_bAimingDown = false; }

	// Альтернативные режимы
	virtual int GetAlternateFireMode() const { return m_iAltFireMode; }
	virtual void SetAlternateFireMode( int iMode ) { m_iAltFireMode = iMode; }

	// Замедление времени (FEAR эффект)
	virtual bool CanUseSlowMotion() const { return m_bCanSlowMotion; }
	virtual void ActivateSlowMotion( float flDuration, float flTimescale );

	// Специальные удары
	virtual void DoKick() { /* Заглушка */ }
	virtual void DoStockStrike() { /* Заглушка */ }
	virtual void DoEnhancedMeleeAttack() { /* Заглушка */ }

	// Специальные боевые действия
	virtual void DoSlide() { /* Заглушка */ }
	virtual void EnableFriendlyFire( bool bEnable ) { m_bFriendlyFire = bEnable; }

protected:
	bool m_bAimingDown;				// Фокусированное прицеливание
	int m_iAltFireMode;				// Режим альтернативной стрельбы
	bool m_bCanSlowMotion;			// Может использовать замедление времени
	float m_flSlowMotionEnd;		// Когда закончится замедление времени
	bool m_bFriendlyFire;			// Возможность огня по своим
};

#endif // WEAPON_BRUTAL_BASE_H
