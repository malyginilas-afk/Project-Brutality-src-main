//=============================================================================
// AR2 Brutal - Улучшенная версия с режимами стрельбы
//=============================================================================

#ifndef WEAPON_AR2_BRUTAL_H
#define WEAPON_AR2_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "weapon_brutal_base.h"
#include "basehlcombatweapon.h"

// Режимы стрельбы для AR2 Brutal
enum AR2BrutalFireMode
{
	AR2_FIREMODE_FULLAUTO = 0,		// Полный автомат (по умолчанию)
	AR2_FIREMODE_BURST = 1,			// Очередями (3 выстрела)
	AR2_FIREMODE_SEMI = 2,			// Одиночные выстрелы
};

class CWeaponAR2Brutal : public CHLMachineGun
{
	DECLARE_CLASS( CWeaponAR2Brutal, CHLMachineGun );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CWeaponAR2Brutal();

	virtual void PrimaryAttack();
	virtual void SecondaryAttack();
	virtual void ItemPostFrame();

	// Переключение режимов стрельбы
	void CycleFireMode();
	int GetCurrentFireMode() const { return m_iCurrentFireMode; }
	
	// Для машинной стрельбы
	virtual float GetFireRate() { return 0.1f; }
	virtual int GetMinBurst() { return 2; }
	virtual int GetMaxBurst() { return 5; }
	
	virtual const Vector& GetBulletSpread()
	{
		static Vector cone = VECTOR_CONE_3DEGREES;
		return cone;
	}

protected:
	// Различные режимы стрельбы
	void FireFullAuto( CBasePlayer *pPlayer );
	void FireBurst( CBasePlayer *pPlayer );
	void FireSemi( CBasePlayer *pPlayer );

	int m_iCurrentFireMode;			// Текущий режим стрельбы
	int m_iShotsInBurst;			// Выстрелов в текущей очереди (для режима BURST)
	float m_flLastFireTime;			// Время последнего выстрела (для SEMI режима)
};

#endif // WEAPON_AR2_BRUTAL_H
