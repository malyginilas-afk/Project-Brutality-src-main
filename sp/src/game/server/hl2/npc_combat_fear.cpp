#include "cbase.h"
#include "npc_combat_fear.h"

IMPLEMENT_SERVERCLASS_ST( CNPC_CombatFEAR, DT_NPC_CombatFEAR )
END_SEND_TABLE()

BEGIN_DATADESC( CNPC_CombatFEAR )
	DEFINE_FIELD( m_flTacticalUpdateTime, FIELD_TIME ),
	DEFINE_FIELD( m_hCurrentEnemy, FIELD_EHANDLE ),
	DEFINE_FIELD( m_iSquadSlot, FIELD_INTEGER ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_combine_fear, CNPC_CombatFEAR );

CNPC_CombatFEAR::CNPC_CombatFEAR()
{
	m_pBehavior = NULL;
	m_flTacticalUpdateTime = 0.0f;
	m_iSquadSlot = -1;
}

void CNPC_CombatFEAR::Spawn()
{
	BaseClass::Spawn();
	// TODO: Инициализация
}

void CNPC_CombatFEAR::Think()
{
	BaseClass::Think();
	// TODO: Основной цикл
}

void CNPC_CombatFEAR::RunAI()
{
	BaseClass::RunAI();
	// TODO: Выполнение ИИ
}

void CNPC_CombatFEAR::UpdateTacticalState()
{
	// TODO: Обновление тактического состояния
}

void CNPC_CombatFEAR::NotifySquadMembersOfEnemy( CBaseEntity *pEnemy )
{
	// TODO: Оповещение отряда об враге
}

void CNPC_CombatFEAR::CoordinateAttack( CBaseEntity *pEnemy )
{
	// TODO: Координация атаки с товарищами
}

float CNPC_CombatFEAR::GetThreatLevel( CBaseEntity *pEntity ) const
{
	// TODO: Вычисление уровня угрозы
	return 0.5f;
}

bool CNPC_CombatFEAR::ShouldRetreat() const
{
	// TODO: Определение, нужно ли отступать
	return false;
}
