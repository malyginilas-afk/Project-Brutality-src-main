//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: F.E.A.R.-inspired tactical AI behaviors.
//          Goal-based autonomous decision making, dynamic replanning,
//          cover usage, flanking, retreating, grenade use, squad communication.
//=============================================================================//

#ifndef AI_BEHAVIOR_TACTIC_H
#define AI_BEHAVIOR_TACTIC_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"
#include "ai_hint.h"
#include "ai_tacticalservices.h"
#include "ai_memory.h"
#include "ai_squad.h"
#include "simtimer.h"
#include "networkvar.h"

extern ConVar ai_tactic_debug;

// Behavior ID for tactic behavior
#define BEHAVIOR_TACTIC "TACTIC"

//-----------------------------------------------------------------------------
// Grenade reaction actions
//-----------------------------------------------------------------------------
enum EGrenadeAction
{
	GRENADE_ACTION_NONE = 0,
	GRENADE_ACTION_DEFLECT,  // melee hit to send back (fresh grenade)
	GRENADE_ACTION_DODGE,    // run away (grenade about to explode)
};

//-----------------------------------------------------------------------------
// Tactical goals (autonomous decision making)
//-----------------------------------------------------------------------------
enum ETacticGoal
{
	TACTIC_GOAL_NONE = 0,
	TACTIC_GOAL_PATROL,          // patrol a route/area
	TACTIC_GOAL_KILL_PLAYER,     // hunt and kill the player
	TACTIC_GOAL_TAKE_COVER,      // move to cover
	TACTIC_GOAL_FLANK,           // flank the player
	TACTIC_GOAL_RETREAT,         // retreat to safety
	TACTIC_GOAL_SUPPRESS,        // suppress player with fire
	TACTIC_GOAL_GRENADE,         // throw grenade at player
	TACTIC_GOAL_CALL_REINFORCE,  // last survivor calls for backup
	TACTIC_GOAL_DEFLECT_GRENADE, // dodge/deflect incoming grenade
	TACTIC_GOAL_SELF_DESTRUCT,   // detonate self when critically low
};

//-----------------------------------------------------------------------------
// Task types for autonomous action chains
//-----------------------------------------------------------------------------
enum ETacticTask
{
	TASK_NONE = 0,
	TASK_PATROL,           // Move along NavMesh, maintain watch
	TASK_HUNT,             // Find and chase player
	TASK_SUPPRESS,         // Pin player down with fire
	TASK_FLANK,            // Move to flanking position
	TASK_RETREAT,          // Fall back to cover
	TASK_WAIT_FOR_SIGNAL,  // Hold position, wait for squad signal
	TASK_REPOSITION,       // Move between covers
	TASK_GRENADE,          // Throw grenade to flush player
	TASK_MAX
};

//-----------------------------------------------------------------------------
// Squad ranks (for commander system)
//-----------------------------------------------------------------------------
enum ESquadRank
{
	RANK_GRUNT = 0,
	RANK_SERGEANT = 1,
	RANK_COMMANDER = 2,
};

//-----------------------------------------------------------------------------
// Squad orders (commander to squad communication)
//-----------------------------------------------------------------------------
enum ESquadOrder
{
	ORDER_NONE = 0,
	ORDER_SUPPRESS = 1,     // Suppress enemy position
	ORDER_FLANK_LEFT = 2,   // Flank from left
	ORDER_FLANK_RIGHT = 3,  // Flank from right
	ORDER_ADVANCE = 4,      // Advance on enemy
	ORDER_RETREAT = 5,      // Fall back to safe position
};

//-----------------------------------------------------------------------------
// Sound reaction types
//-----------------------------------------------------------------------------
enum ESoundReaction
{
	SOUND_REACT_NONE = 0,
	SOUND_REACT_EXPLOSION = 1,
	SOUND_REACT_GUNFIRE_NEAR = 2,
	SOUND_REACT_GUNFIRE_FAR = 3,
	SOUND_REACT_ALLY_SCREAM = 4,
	SOUND_REACT_FOOTSTEPS = 5,
};

//-----------------------------------------------------------------------------
// Ammo level status
//-----------------------------------------------------------------------------
enum EAmmoLevel
{
	AMMO_CRITICAL = 0,  // < 25%
	AMMO_LOW = 1,       // 25-50%
	AMMO_MEDIUM = 2,    // 50-75%
	AMMO_PLENTY = 3,    // > 75%
};

//-----------------------------------------------------------------------------
// Squad coordination roles
//-----------------------------------------------------------------------------
enum ESquadRole
{
	ROLE_SOLO = 0,
	ROLE_SUPPRESSOR,       // Provides covering fire
	ROLE_FLANKER,          // Moves to side/rear
	ROLE_RESERVE,          // Holds position, waits for opening
	ROLE_RETREATING,       // Falls back
	ROLE_MEDIC,            // Helps injured allies
	ROLE_SNIPER,           // Long-range fire
	ROLE_EXPLOSIVES,       // Grenade specialist
};

//-----------------------------------------------------------------------------
// Emotional states (npc_metropolice only)
//-----------------------------------------------------------------------------
enum EEmotionalState
{
	EMOTION_NEUTRAL = 0,      // Normal behavior
	EMOTION_FEAR,             // Scared, cautious, defensive
	EMOTION_CONFIDENCE,       // Brave, aggressive, risk-taking
};

//-----------------------------------------------------------------------------
// Suppression data
//-----------------------------------------------------------------------------
struct SuppressionData
{
	bool bIsSuppressing;
	float flSuppressionStartTime;
	float flSuppressionDuration;
	Vector vecSuppressionTarget;
};

//-----------------------------------------------------------------------------
// Flank position data
//-----------------------------------------------------------------------------
struct FlankPosition
{
	Vector vecPos;
	float flDistance;
	float flAngleFromEnemy;
	bool bOccupied;
};

//-----------------------------------------------------------------------------
// Ammo status tracking
//-----------------------------------------------------------------------------
struct AmmoStatus
{
	int iCurrentAmmo;
	int iMaxAmmo;
	float flReloadTime;
	bool bNeedsReload;
};

//-----------------------------------------------------------------------------
// Predictive fire data
//-----------------------------------------------------------------------------
struct PredictiveFireData
{
	Vector vecLastPlayerPos;
	Vector vecPlayerVelocity;
	float flPredictionTime;
	int iPredictiveAccuracy;
};

//-----------------------------------------------------------------------------
// Retreat route waypoints
//-----------------------------------------------------------------------------
struct RetreatRoute
{
	CUtlVector<Vector> waypoints;
	int iCurrentWaypoint;
	float flRouteQuality;
};

//-----------------------------------------------------------------------------
// Task node for action chain
//-----------------------------------------------------------------------------
struct TacticTaskNode
{
	ETacticTask task;
	float startTime;
	float duration;
	Vector targetPos;
	bool completed;
};

//-----------------------------------------------------------------------------
// Tactical state tracked per NPC
//-----------------------------------------------------------------------------
struct AI_TacticState_t
{
	DECLARE_DATADESC();
	ETacticGoal		m_eCurrentGoal;		// current active goal
	ETacticGoal		m_ePreviousGoal;		// last goal (for change detection)
	float			m_flGoalSetTime;		// when current goal was set
	float			m_flReplanTime;			// next time we're allowed to replan
	float			m_flLastPlayerSeenTime;	// last time we saw the player
	Vector			m_vecLastPlayerPos;		// last known player position
	bool			m_bPlayerSeen;			// do we currently see the player
	float			m_flHealthRatio;		// current health / max health
	int				m_iSquadMembersAlive;	// number of alive squadmates
	bool			m_bIsLastSurvivor;		// am I the last alive in my squad
	CHandle<CBaseEntity> m_hIncomingGrenade;	// incoming grenade to deflect
	float			m_flGrenadeDetectTime;	// last time we detected a grenade
	float			m_flGrenadeExplosionTime; // predicted explosion time
	int				m_eGrenadeAction;		// DEFLECT_ACTION_* enum value
	float			m_flLastDeflectTime;	// when we last deflected a grenade (cooldown)
	Vector			m_vecPlayerCoverPos;	// last known cover position where player was hiding
	float			m_flPlayerCoverTime;	// when we last saw player in cover
	float			m_flLastCombatTime;		// when we last had an active enemy
	bool			m_bInCombat;			// are we currently in combat
	bool			m_bCombatExited;		// have we already exited combat (to prevent spam)

	AI_TacticState_t()
	{
		Reset();
	}

	void Reset()
	{
		m_eCurrentGoal = TACTIC_GOAL_NONE;
		m_ePreviousGoal = TACTIC_GOAL_NONE;
		m_flGoalSetTime = 0;
		m_flReplanTime = 0;
		m_flLastPlayerSeenTime = 0;
		m_vecLastPlayerPos = vec3_origin;
		m_bPlayerSeen = false;
		m_flHealthRatio = 1.0f;
		m_iSquadMembersAlive = 1;
		m_bIsLastSurvivor = false;
		m_hIncomingGrenade = NULL;
		m_flGrenadeDetectTime = 0;
		m_flLastDeflectTime = 0;
		m_vecPlayerCoverPos = vec3_origin;
		m_flPlayerCoverTime = 0;
		m_flLastCombatTime = 0;
		m_bInCombat = false;
		m_bCombatExited = false;
	}
};

//-----------------------------------------------------------------------------
// Base class for F.E.A.R.-inspired tactical behaviors.
// Provides goal selection, dynamic replanning, and squad communication.
//-----------------------------------------------------------------------------
class CAI_TacticBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_TacticBehavior, CAI_SimpleBehavior );

public:
	CAI_TacticBehavior( CAI_BaseNPC *pOuter = NULL );

	virtual const char *GetName() { return "Tactic"; }

	// Goal-based autonomous decision making
	virtual ETacticGoal SelectGoal( void );						// pick the best goal right now
	virtual bool CanSelectSchedule() OVERRIDE;					// behavior can take over if it has a goal
	virtual void GatherConditions() OVERRIDE;					// update tactical state
	virtual void BeginScheduleSelection() OVERRIDE;
	virtual void EndScheduleSelection() OVERRIDE;
	virtual int SelectSchedule() OVERRIDE;						// map goal -> schedule
	virtual int TranslateSchedule( int scheduleType ) OVERRIDE;
	virtual void BuildScheduleTestBits() OVERRIDE;

	// Dynamic replanning: called when current plan becomes invalid
	virtual bool ShouldReplan( void );							// path blocked, goal invalid, etc.
	virtual void Replan( void );								// pick a new goal

	// Tactical queries
	bool IsInCover( void );
	bool IsPlayerInCover( void );		// is the player in cover from us?
	bool HasLineOfFireToPlayer( void );
	float DistanceToPlayer( void );

	// Low health override - subclasses can override for class-specific behavior
	virtual ETacticGoal GetLowHealthGoalOverride( void ) { return TACTIC_GOAL_NONE; }

	// Event hooks (called by BehaviorHost bridge)
	virtual void GatherConditionsNotActive() OVERRIDE;		// keep updating state when not active

	// Grenade tactics
	bool CanThrowGrenade( void );

	// Incoming grenade detection and deflection
	void DetectIncomingGrenade( void );						// scan for player grenades nearby
	EGrenadeAction DetermineGrenadeAction( void );			// decide: deflect or dodge based on time
	bool ShouldDeflectGrenade( void );						// decide to dodge/deflect
	Vector FindDeflectPosition( void );						// find safe spot away from grenade
	void PerformGrenadeDeflect( void );						// hit grenade back at player

	// Adaptation to player style
	void AdaptToPlayerStyle( void );							// stealth/aggressive/etc.

	// Low health management
	void ApplyLowHealthBehaviors( void );					// reduce speed, increase fire rate

	ETacticGoal GetCurrentGoal() const { return m_tacticState.m_eCurrentGoal; }
	AI_TacticState_t &GetTacticState() { return m_tacticState; }

	// Accessors for role management
	ESquadRole GetCurrentRole() const { return m_currentRole; }
	void SetCurrentRole( ESquadRole role ) { m_currentRole = role; }

	// Emotional state accessors
	EEmotionalState GetEmotionalState() const { return m_eEmotionalState; }
	void SetEmotionalState( EEmotionalState eState ) { m_eEmotionalState = eState; }
	float GetFearLevel() const { return m_flFearLevel; }
	void UpdateEmotionalState( bool bAllyDied, bool bPlayerNear, float flHealthRatio );
	void ApplyEmotionalInfluence();  // Apply emotional state to tactical parameters
	
	float GetAltFireChance() const { return m_flAltFireChance; }
	void SetAltFireChance( float flChance ) { m_flAltFireChance = flChance; }

	int GetAssignedRole() const { return m_iAssignedRole; }
	void SetAssignedRole( int iRole ) { m_iAssignedRole = iRole; }

	// ===== PROJECT BRUTALITY: VSCRIPT BINDINGS =====
#ifdef MAPBASE_VSCRIPT
	// Goal control
	void ScriptSetGoal( int goalType );
	int ScriptGetCurrentGoal();
	void ScriptForceReplan();
	
	// Aggression/behavior control
	void ScriptSetAggressionLevel( float level );  // 0-1: passive to hyper-aggressive
	void ScriptSetFlankChance( float chance );     // 0-1: probability to flank
	void ScriptSetCoverDesirability( float value ); // 0-1: how much AI wants cover
	void ScriptSetRetreatThreshold( float health ); // 0-1: health % to retreat
	
	// State queries
	bool ScriptIsInCombat();
	bool ScriptIsInCover();
	float ScriptGetHealthRatio();
	int ScriptGetSquadMembersAlive();
	
	// Role management
	void ScriptSetRole( int role );  // ESquadRole enum
	int ScriptGetRole();
	
	// Commander system
	void ScriptIssueSquadOrder( int order );  // ESquadOrder enum
	
	// Emotion system (metro cops)
	void ScriptSetEmotionalState( int emotion );  // EEmotionalState enum
	int ScriptGetEmotionalState();
	void ScriptSetFearLevel( float level );  // 0-1
	float ScriptGetFearLevel();
	
	// Tactical queries
	float ScriptDistanceToPlayer();
	bool ScriptHasLineOfFireToPlayer();
	bool ScriptIsPlayerInCover();
	
	// Advanced control
	void ScriptEnableSuppression( bool enable );
	void ScriptSetHighGroundPreference( bool prefer );
	void ScriptSetPredictiveAccuracy( int accuracy );  // 0-100
#endif

protected:
	// Schedule selection per goal
	virtual int SelectSchedule_TakeCover();
	virtual int SelectSchedule_Flank();
	virtual int SelectSchedule_Retreat();
	virtual int SelectSchedule_Suppress();
	virtual int SelectSchedule_Grenade();
	virtual int SelectSchedule_DeflectGrenade();
	virtual int SelectSchedule_SelfDestruct();

	// Helper: find flank position around player
	bool FindFlankPosition( Vector *pResult );

	// Helper: find retreat position away from player
	bool FindRetreatPosition( Vector *pResult );

private:
	// Extended state for F.E.A.R. AI
	AI_TacticState_t m_tacticState;
	CUtlVector<TacticTaskNode> m_taskList;
	int m_currentTaskIdx;
	float m_nextTaskSwitchTime;
	ESquadRole m_currentRole;

	// ===== EMOTIONAL STATES (npc_metropolice only) =====
	EEmotionalState m_eEmotionalState;
	float m_flEmotionChangeTime;    // Last time emotion changed
	float m_flFearLevel;             // 0-1: how scared (increases with damage/allies dying)
	float m_flConfidenceLevel;       // 0-1: how brave (increases with kills/health)
	float m_flEmotionDecayRate;      // How fast emotion fades to neutral
	ESquadRank m_eSquadRank;
	float m_roleAssignTime;
	float m_lastCommunicationTime;
	float m_lastDamageTime;
	float m_lastPositionReportTime;
	float m_playerLastSeenPos_z;  // Track player Z for elevation detection
	float m_playerCoverDuration;
	bool m_playerUsesGrenades;
	Vector m_playerLastSeenPos;   // Player position for adaptation
	float m_flAltFireChance;         // Probability to use alt-fire launcher (metro_cop)
	int m_iAssignedRole;         // Squad role (SUPPRESSOR, FLANKER, etc)
	
	// Task management
	void BuildTaskList();
	void ExecuteCurrentTask();
	bool IsTaskComplete();
	void SwitchToNextTask();
	
	// Squad coordination
	void CoordinateWithSquad();
	void CoordinateSynchronizedAttack();
	
	// Communication
	void CommunicatePosition();
	void CommunicateDamage();
	
	// Adaptive tactics
	void AnalyzePlayerBehavior();

	// ===== NEW MECHANICS =====
	
	// 1. SUPPRESSION
	SuppressionData m_suppressionData;
	void StartSuppression(Vector vecTarget, float flDuration);
	void ContinueSuppression();
	void StopSuppression();
	
	// 2. HIGH GROUND
	bool m_bPreferHighGround;
	float m_flHeightAdvantage;
	bool FindHighGroundPosition(Vector *pResultPos);
	bool IsHighGround(Vector vecPos);
	
	// 3. FLANK POSITIONS
	CUtlVector<FlankPosition> m_flankPositions;
	void CalculateFlankPositions();
	bool GetAvailableFlankPosition(Vector *pResultPos);
	
	// 4. AMMO COORDINATION
	AmmoStatus m_ammoStatus;
	void CheckAmmoStatus();
	bool ShouldReload();
	void CoordinateReloading();
	
	// 5. PREDICTIVE FIRE
	PredictiveFireData m_predictiveFire;
	Vector PredictPlayerPosition(float flTimeAhead);
	void AdjustFireTrajectory();
	
	// 6. AMMO MANAGEMENT
	EAmmoLevel m_eAmmoLevel;
	void UpdateAmmoLevel();
	void ManageAmmoUsage();
	
	// 7. SOUND REACTIONS
	ESoundReaction m_eLastHeardSound;
	float m_flLastSoundTime;
	Vector m_vecLastSoundPos;
	void OnHeardSound(int iSoundType, Vector vecSoundPos);
	void ReactToSound();
	
	// 8. MEDIC ROLE
	CAI_BaseNPC *m_pInjuredAlly;
	bool m_bHelpingAlly;
	float m_flHelpStartTime;
	void CheckForInjuredAllies();
	void MoveTowardInjuredAlly();
	bool CanHelpAlly();
	
	// 9. RETREAT ROUTES
	RetreatRoute m_retreatRoute;
	void CalculateRetreatRoute();
	Vector GetNextRetreatWaypoint();
	
	// 10. CHOKEPOINT CONTROL
	CBaseEntity *m_pBlockedDoor;
	Vector m_vecChokepointPos;
	bool m_bBlockingChokepoint;
	bool FindChokepoint(Vector *pResultPos);
	bool IsChokepointSafe();
	void HoldChokepoint();
	
	// Frag grenade tactics
	int m_iFragGrenadeCount;
	float m_flLastFragThrowTime;
	void ThrowFragGrenadeAtCover();
	bool CanThrowFragGrenade();
	
	// Alt-fire squad coordination
	bool IsAltFireSpecialist();  // Only one per squad
	void CoordinateAltFireRole();
	float CalculateAltFireChance();  // Dynamic SMG1 grenade chance
	float m_flLastAltFireTime;  // Cooldown between alt-fire shots
	
	// Commander system
	ESquadOrder m_eCurrentOrder;
	float m_flOrderTime;
	void CommanderIssueOrder();
	void EmitSquadOrder(ESquadOrder eOrder);
	void ReceiveSquadOrder(ESquadOrder eOrder);
	
	// Learning/adaptation
	void AdaptToPlayerBehavior();
	float m_flGrenadeDeflectChanceBase;
	float m_flGrenadeChance;

	float m_flFlankChance;  // Adaptive flank probability
	float m_flCoverDesirability;  // Adaptive cover desire
	float m_flRetreatThreshold;  // Adaptive retreat health threshold

	CSimpleSimTimer			m_flNextBroadcastTime;		// throttle squad chatter
	CSimpleSimTimer			m_flNextGrenadeTime;			// grenade cooldown
	CSimpleSimTimer			m_flNextReplanTime;			// replan throttle
	
	float m_flSyncAttackTime;		// When to perform synchronized attack
	float m_flNextSyncAttackTime;	// Cooldown before next sync signal
	
	// Squad death tracking for emotions
	int						m_iLastSquadSize;			// track when squad members die
	
	// Combat memory configuration - change these to tune behavior
	float					m_flCombatMemoryTimeout;		// seconds until forgetting combat (0 = never, until squad dies)
	float					m_flCoverMemoryDuration;		// seconds to remember player cover position
	float					m_flLastHealth;				// for damage-based adaptation

	DECLARE_DATADESC();
};

#endif // AI_BEHAVIOR_TACTIC_H
