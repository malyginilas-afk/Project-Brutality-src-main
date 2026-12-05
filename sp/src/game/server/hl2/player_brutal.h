#ifndef PLAYER_BRUTAL_H
#define PLAYER_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "hl2_player.h"

//=============================================================================
// Project Brutality: Расширенный класс игрока
//
// Добавляет возможности проекта Project Brutality:
// - Замедление времени
// - Специальные боевые действия
// - Расширенное управление оружием
//=============================================================================

class CPlayerBrutal : public CHL2_Player
{
	DECLARE_CLASS( CPlayerBrutal, CHL2_Player );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CPlayerBrutal();

	// Замедление времени (FEAR механика)
	virtual bool CanUseSlowMotion() const { return m_flSlowMotionRecharge > 0.0f; }
	virtual void ActivateSlowMotion( float flDuration, float flTimescale );
	virtual void UpdateSlowMotion();

	// Специальные удары
	virtual void DoKick();
	virtual void DoStockStrike();
	virtual void DoEnhancedMeleeAttack();

	// Подкаты и специальные движения
	virtual void DoSlide();
	virtual bool IsSliding() const { return m_bIsSliding; }

	// Огонь по своим
	virtual void EnableFriendlyFire( bool bEnable ) { m_bFriendlyFire = bEnable; }
	virtual bool IsFriendlyFireEnabled() const { return m_bFriendlyFire; }

	// Обновление состояния игрока
	virtual void PostThink();

protected:
	// Параметры замедления времени
	float m_flSlowMotionEnd;		// Когда закончится замедление времени
	float m_flSlowMotionRecharge;	// Текущее значение для перезарядки
	float m_flMaxSlowMotionCharge;	// Максимальный заряд

	// Боевые состояния
	bool m_bIsSliding;				// Производит ли подкат
	float m_flSlideEndTime;			// Когда закончится подкат
	bool m_bFriendlyFire;			// Огонь по своим разрешен

	// Таймеры способностей
	float m_flKickCooldown;			// Таймер перезарядки пинка
	float m_flStockStrikeCooldown;	// Таймер перезарядки удара прикладом
};

#endif // PLAYER_BRUTAL_H
