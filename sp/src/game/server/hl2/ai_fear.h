#ifndef AI_FEAR_H
#define AI_FEAR_H

#ifdef _WIN32
#pragma once
#endif

//=============================================================================
// Project Brutality: FEAR-подобный ИИ
//
// Структуры и интерфейсы для расширенного поведения врагов
//=============================================================================

class CAI_FEARBehavior;

// Типы тактического поведения
enum FEARTacticalState_t
{
	FEAR_STATE_IDLE = 0,			// Ожидание
	FEAR_STATE_ENGAGE,				// Атака противника
	FEAR_STATE_SUPPRESS_FIRE,		// Подавляющий огонь
	FEAR_STATE_FLANK,				// Обход врага
	FEAR_STATE_RETREAT,				// Отступление
	FEAR_STATE_INVESTIGATE,			// Исследование
	FEAR_STATE_REGROUP,				// Сбор группы
};

// Информация о уровне угрозы
struct FEARThreatInfo_t
{
	CBaseEntity *pThreat;			// Цель угрозы
	float flThreatLevel;			// Уровень угрозы (0.0 - 1.0)
	float flDistance;				// Расстояние до угрозы
	bool bCanSee;					// Видим ли мы угрозу
	bool bRecentlyHurt;				// Недавно получили урон от этой угрозы
	float flLastHurtTime;			// Время последнего урона
};

// Информация о укрытии
struct FEARCoverInfo_t
{
	Vector vecPos;					// Позиция укрытия
	float flCoverValue;				// Оценка укрытия (0.0 - 1.0)
	float flDistFromEnemy;			// Расстояние от врага
	bool bOccupied;					// Занято ли укрытие
	CBaseEntity *pEntity;			// Указатель на объект укрытия
};

//=============================================================================
// Интерфейс поведения FEAR
//=============================================================================

class IFACE_AIFEARBehavior
{
public:
	virtual ~IFACE_AIFEARBehavior() {}

	// Основное обновление поведения
	virtual void Update( float flDeltaTime ) = 0;

	// Текущее тактическое состояние
	virtual FEARTacticalState_t GetCurrentState() const = 0;
	virtual void SetTacticalState( FEARTacticalState_t newState ) = 0;

	// Управление угрозами
	virtual void RegisterThreat( CBaseEntity *pEntity, float flThreatLevel ) = 0;
	virtual FEARThreatInfo_t GetPrimaryThreat() const = 0;

	// Поиск укрытия
	virtual bool FindCover( FEARCoverInfo_t &coverInfo, const Vector &vecSearchCenter, float flMaxDistance ) = 0;
	virtual Vector GetBestCoverPosition() const = 0;

	// Навмеш и перемещение
	virtual bool UpdatePath( const Vector &vecGoal ) = 0;
	virtual Vector GetNextWaypoint() const = 0;

	// Командная коммуникация
	virtual void AlertAllies( const Vector &vecThreatPos, float flRadius ) = 0;
	virtual void RequestSupport( float flUrgency ) = 0;

	// Когнитивные функции
	virtual bool EvaluateSituation() = 0;
	virtual bool ShouldRetreat() const = 0;
	virtual bool CanFlank( const Vector &vecEnemyPos ) const = 0;
};

#endif // AI_FEAR_H
