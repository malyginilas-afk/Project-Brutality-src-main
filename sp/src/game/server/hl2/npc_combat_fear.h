#ifndef NPC_COMBAT_FEAR_H
#define NPC_COMBAT_FEAR_H

#ifdef _WIN32
#pragma once
#endif

#include "ai_fear.h"
#include "ai_basenpc.h"

//=============================================================================
// Project Brutality: Боевой NPC с FEAR ИИ
//=============================================================================

class CNPC_CombatFEAR : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPC_CombatFEAR, CAI_BaseNPC );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNPC_CombatFEAR();

	// Инициализация и перепланирование
	virtual void Spawn();
	virtual void Think();

	// Поведение и тактика
	virtual void RunAI();
	virtual void UpdateTacticalState();

	// Коммуникация в отряде
	virtual void NotifySquadMembersOfEnemy( CBaseEntity *pEnemy );
	virtual void CoordinateAttack( CBaseEntity *pEnemy );

	// Получение информации о ситуации
	virtual float GetThreatLevel( CBaseEntity *pEntity ) const;
	virtual bool ShouldRetreat() const;

protected:
	IFACE_AIFEARBehavior *m_pBehavior;		// Поведение FEAR
	float m_flTacticalUpdateTime;			// Когда обновить тактику
	CHandle<CBaseEntity> m_hCurrentEnemy;	// Текущий враг
	int m_iSquadSlot;						// Позиция в отряде
};

#endif // NPC_COMBAT_FEAR_H
