//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: F.E.A.R.-inspired tactical AI behaviors (implementation).
//          Goal-based autonomous decision making, dynamic replanning.
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_tactic.h"
#include "ai_basenpc.h"
#include "ai_hint.h"
#include "ai_navigator.h"
#include "hl2_gamerules.h"
#include "entitylist.h"
#include "ai_squad.h"
#include "soundent.h"
#include "hl2/npc_metropolice.h"
#include "hl2/npc_combine.h"
#include "grenade_ar2.h"
#include "ai_behavior.h"
#include "basegrenade_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Debug ConVar
ConVar ai_tactic_debug( "ai_tactic_debug", "0", FCVAR_CHEAT, "Enable tactical AI debug output" );

BEGIN_DATADESC_NO_BASE( AI_TacticState_t )
	DEFINE_FIELD( m_eCurrentGoal, FIELD_INTEGER ),
	DEFINE_FIELD( m_ePreviousGoal, FIELD_INTEGER ),
	DEFINE_FIELD( m_flGoalSetTime, FIELD_TIME ),
	DEFINE_FIELD( m_flReplanTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastPlayerSeenTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecLastPlayerPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_bPlayerSeen, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flHealthRatio, FIELD_FLOAT ),
	DEFINE_FIELD( m_iSquadMembersAlive, FIELD_INTEGER ),
	DEFINE_FIELD( m_bIsLastSurvivor, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hIncomingGrenade, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flGrenadeDetectTime, FIELD_TIME ),
END_DATADESC();

//-----------------------------------------------------------------------------
// CAI_TacticBehavior
//-----------------------------------------------------------------------------

CAI_TacticBehavior::CAI_TacticBehavior( CAI_BaseNPC *pOuter ) : BaseClass( pOuter )
{
	// Initialize combat memory settings
	m_flCombatMemoryTimeout = 0.0f;
	m_flCoverMemoryDuration = 60.0f;
	
	// ===== INITIALIZE NEW MECHANICS =====
	
	// 1. SUPPRESSION
	m_suppressionData.bIsSuppressing = false;
	m_suppressionData.flSuppressionStartTime = 0;
	m_suppressionData.flSuppressionDuration = 0;
	m_suppressionData.vecSuppressionTarget = vec3_origin;
	
	// 2. HIGH GROUND
	m_bPreferHighGround = false;
	m_flHeightAdvantage = 0;
	
	// 3. FLANK POSITIONS
	m_flankPositions.Purge();
	
	// 4. AMMO COORDINATION
	m_ammoStatus.iCurrentAmmo = 0;
	m_ammoStatus.iMaxAmmo = 0;
	m_ammoStatus.flReloadTime = 0;
	m_ammoStatus.bNeedsReload = false;
	
	// 5. PREDICTIVE FIRE
	m_predictiveFire.vecLastPlayerPos = vec3_origin;
	m_predictiveFire.vecPlayerVelocity = vec3_origin;
	m_predictiveFire.flPredictionTime = 0.5f;
	m_predictiveFire.iPredictiveAccuracy = 0;
	
	// 6. AMMO MANAGEMENT
	m_eAmmoLevel = AMMO_PLENTY;
	
	// 7. SOUND REACTIONS
	m_eLastHeardSound = SOUND_REACT_NONE;
	m_flLastSoundTime = 0;
	m_vecLastSoundPos = vec3_origin;
	
	// 8. MEDIC ROLE
	m_pInjuredAlly = NULL;
	m_bHelpingAlly = false;
	m_flHelpStartTime = 0;
	
	// 9. RETREAT ROUTES
	m_retreatRoute.waypoints.Purge();
	m_retreatRoute.iCurrentWaypoint = 0;
	m_retreatRoute.flRouteQuality = 0;
	
	// 10. CHOKEPOINT CONTROL
	m_pBlockedDoor = NULL;
	m_vecChokepointPos = vec3_origin;
	m_bBlockingChokepoint = false;
	
	// Frag grenades
	m_iFragGrenadeCount = 0;
	m_flLastFragThrowTime = 0;
	
	// Alt-fire cooldown
	m_flLastAltFireTime = 0;
	
	// COMMANDER SYSTEM
	m_eSquadRank = RANK_GRUNT;
	m_eCurrentOrder = ORDER_NONE;
	m_flOrderTime = 0;
	
	// EMOTIONAL STATES (metropolice only)
	m_eEmotionalState = EMOTION_NEUTRAL;
	m_flEmotionChangeTime = 0.0f;
	m_flFearLevel = 0.0f;
	m_flConfidenceLevel = 0.5f;  // Start with neutral confidence
	m_flEmotionDecayRate = 0.1f;  // Emotion fades slowly
	m_flAltFireChance = 20.0f;       // Base alt-fire usage
	
	// LEARNING/ADAPTATION
	m_flGrenadeDeflectChanceBase = 20.0f;  // Higher base deflect chance
	m_flGrenadeChance = 0.80f;  // 80% for fast-moving player
	
	// ADAPTIVE BEHAVIOR
	m_flFlankChance = 85.0f;  // More aggressive flanking
	m_flCoverDesirability = 50.0f;  // Less defensive, more aggressive
	m_flRetreatThreshold = 0.25f;  // Retreat only when really low on health
	
	// SYNCHRONIZED ATTACK COORDINATION
	m_flSyncAttackTime = 0.0f;
	m_flNextSyncAttackTime = 0.0f;
	
	// Squad tracking
	m_iLastSquadSize = 0;
}

// Purpose: Update tactical state every frame
void CAI_TacticBehavior::GatherConditions()
{
	BaseClass::GatherConditions();

	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( pPlayer )
	{
		m_tacticState.m_flLastPlayerSeenTime = gpGlobals->curtime;
		m_tacticState.m_flLastCombatTime = gpGlobals->curtime;
		m_tacticState.m_bInCombat = true;
		m_tacticState.m_bCombatExited = false;  // Reset exit flag when enemy acquired
		m_tacticState.m_vecLastPlayerPos = pPlayer->GetAbsOrigin();
		m_tacticState.m_bPlayerSeen = GetOuter()->FVisible( pPlayer );
		
		// Remember cover positions
		if ( m_tacticState.m_bPlayerSeen && IsPlayerInCover() )
		{
			m_tacticState.m_vecPlayerCoverPos = pPlayer->GetAbsOrigin();
			m_tacticState.m_flPlayerCoverTime = gpGlobals->curtime;
			
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "[COVER] Remembered player cover pos: %.0f %.0f %.0f\n", 
					m_tacticState.m_vecPlayerCoverPos.x, 
					m_tacticState.m_vecPlayerCoverPos.y, 
					m_tacticState.m_vecPlayerCoverPos.z );
		}
		// Update cover position even if player not in cover but recently was
		else if ( m_tacticState.m_bPlayerSeen && (gpGlobals->curtime - m_tacticState.m_flPlayerCoverTime < 60.0f) )
		{
			// Keep refreshing the cover position if player is nearby
			if ( DistanceToPlayer() < 1000 )
			{
				m_tacticState.m_vecPlayerCoverPos = pPlayer->GetAbsOrigin();
			}
		}
	}
	else
	{
		// Check if we still see the player (hearing counts too)
		if ( m_tacticState.m_bPlayerSeen )
		{
			// Still in combat if we see player
			m_tacticState.m_flLastCombatTime = gpGlobals->curtime;
			m_tacticState.m_bInCombat = true;
		}
		
		// Squad coordination: emit position sound for squad awareness
		if ( m_tacticState.m_bPlayerSeen )
		{
			// Emit periodic "enemy here" sound for squad tactics
			static float flLastSquadAlert = 0;
			if ( gpGlobals->curtime - flLastSquadAlert > 2.0f )
			{
				CSoundEnt::InsertSound( SOUND_COMBAT, m_tacticState.m_vecLastPlayerPos, 1500, 0.1f );
				flLastSquadAlert = gpGlobals->curtime;
			}
		}
		
		else
		{
			// No active enemy - stay in combat mode as long as squad is alive
			// Only exit combat if entire squad is dead or we're the last one
			CAI_Squad *pSquad = GetOuter()->GetSquad();
			bool bSquadAlive = false;
			
			if ( pSquad )
			{
				AISquadIter_t iter;
				CAI_BaseNPC *pMember = pSquad->GetFirstMember( &iter );
				while ( pMember )
				{
					if ( pMember->IsAlive() && pMember != GetOuter() )
					{
						bSquadAlive = true;
						break;
					}
					pMember = pSquad->GetNextMember( &iter );
				}
			}
			
			// Check if we should exit combat
			bool bExitCombat = false;
			if ( m_flCombatMemoryTimeout > 0 )
			{
				// Using timer mode (for stealth scenarios)
				if ( gpGlobals->curtime - m_tacticState.m_flLastCombatTime > m_flCombatMemoryTimeout )
					bExitCombat = true;
			}
			else
			{
				// Using squad mode (default) - exit only if squad is completely dead
				if ( !bSquadAlive )
					bExitCombat = true;
			}
			
			// Exit combat only once
			if ( bExitCombat && !m_tacticState.m_bCombatExited )
			{
				m_tacticState.m_bInCombat = false;
				m_tacticState.m_bCombatExited = true;
				
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "[COMBAT] NPC %s exited combat\n", GetOuter()->GetDebugName() );
			}
		}
	}

	// Update health ratio
	float flHealth = GetOuter()->GetHealth();
	float flMaxHealth = GetOuter()->GetMaxHealth();
	if ( flMaxHealth > 0 )
	{
		m_tacticState.m_flHealthRatio = flHealth / flMaxHealth;
	}

	// Update squad member count
	CAI_Squad *pSquad = GetOuter()->GetSquad();
	if ( pSquad )
	{
		m_tacticState.m_iSquadMembersAlive = pSquad->NumMembers();
		m_tacticState.m_bIsLastSurvivor = ( m_tacticState.m_iSquadMembersAlive == 1 );

		// Designate first squad member as grenadier
		CNPC_MetroPolice *pMetroCop = dynamic_cast<CNPC_MetroPolice*>(GetOuter());
		if ( pMetroCop )
		{
			AISquadIter_t iter;
			CAI_BaseNPC *pFirstMember = pSquad->GetFirstMember( &iter );
			pMetroCop->SetIsSquadGrenadier( pFirstMember == GetOuter() );
		}
	}
	else
	{
		m_tacticState.m_iSquadMembersAlive = 1;
		m_tacticState.m_bIsLastSurvivor = true;
	}

	// Detect incoming grenades
	DetectIncomingGrenade();
	
	// Update emotional state (npc_metropolice)
	if ( GetOuter() && strstr( GetOuter()->GetClassname(), "metropolice" ) )
	{
		// Check if squad members died
		bool bAllyDied = false;
		CAI_BaseNPC *pNPC = GetOuter();
		CAI_Squad *pSquad = pNPC->GetSquad();
		if ( pSquad )
		{
			int iCurrentSquadSize = pSquad->NumMembers();
			if ( m_iLastSquadSize > 0 && iCurrentSquadSize < m_iLastSquadSize )
			{
				bAllyDied = true;
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "[EMOTION] NPC %s: Ally died! Squad size: %d -> %d\n", 
						pNPC->GetDebugName(), m_iLastSquadSize, iCurrentSquadSize );
			}
			m_iLastSquadSize = iCurrentSquadSize;
		}
		
		bool bPlayerNear = GetOuter()->GetEnemy() && GetOuter()->GetEnemy()->IsAlive() && 
			GetOuter()->GetAbsOrigin().DistTo( GetOuter()->GetEnemy()->GetAbsOrigin() ) < 500.0f;
		float flHealthRatio = m_tacticState.m_flHealthRatio;
		UpdateEmotionalState( bAllyDied, bPlayerNear, flHealthRatio );
		
		// Apply emotional influence (npc_metropolice) - always apply
		ApplyEmotionalInfluence();
	}

	// Continue suppression if active
	if ( m_suppressionData.bIsSuppressing )
	{
		ContinueSuppression();
	}
	
	// Adjust fire trajectory for prediction
	AdjustFireTrajectory();
}

// Purpose: Decide if this behavior should take over scheduling
bool CAI_TacticBehavior::CanSelectSchedule()
{
	// ALWAYS allow if grenade incoming - highest priority
	if ( m_tacticState.m_hIncomingGrenade && m_tacticState.m_hIncomingGrenade->IsAlive() )
		return true;

	// Allow tactic behavior whenever we have an enemy or recently saw one
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
	{
		// Still allow patrolling/searching for a short time after losing contact
		if ( gpGlobals->curtime - m_tacticState.m_flLastPlayerSeenTime > 15.0f )
			return false;
	}

	// Throttle to avoid constant replanning
	if ( !m_flNextReplanTime.Expired() )
		return false;

	return true;
}

// Purpose: End schedule selection phase
void CAI_TacticBehavior::EndScheduleSelection()
{
	BaseClass::EndScheduleSelection();
}

// Purpose: Begin schedule selection phase
void CAI_TacticBehavior::BeginScheduleSelection()
{
	BaseClass::BeginScheduleSelection();

	if ( ai_tactic_debug.GetBool() && m_tacticState.m_hIncomingGrenade )
		DevMsg( "[DEFLECT] BeginScheduleSelection called, grenade present\n" );

	// Update current health tracking
	m_flLastHealth = GetOuter()->GetHealth();
}

//-----------------------------------------------------------------------------
// Task Management
//-----------------------------------------------------------------------------
void CAI_TacticBehavior::BuildTaskList()
{
	if ( !GetOuter()->GetEnemy() )
	{
		m_taskList.Purge();
		return;
	}
	
	// Rebuild every 0.5 seconds (faster replanning for aggression)
	if ( m_taskList.Count() == 0 || 
		 (gpGlobals->curtime - m_nextTaskSwitchTime > 0.5f) )
	{
		m_taskList.Purge();
		m_currentTaskIdx = 0;
		
		float flHealth = m_tacticState.m_flHealthRatio;
		float flDist = DistanceToPlayer();
		CBaseEntity *pPlayer = GetOuter()->GetEnemy();
		bool bIsMetroPolice = FClassnameIs( GetOuter(), "npc_metropolice" );
		
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[BUILD_TASKLIST] NPC %s rebuilding (health: %.0f%%, dist: %.0f)\n", 
				GetOuter()->GetDebugName(), flHealth * 100, flDist );
		
		// ===== NEW MECHANICS: UPDATE STATE =====
		UpdateAmmoLevel();
		ManageAmmoUsage();
		CoordinateReloading();
		
		// ===== NEW: SQUAD COORDINATION & PLAYER ADAPTATION =====
		CoordinateWithSquad();
		AdaptToPlayerBehavior();
		AdaptToPlayerStyle();
		
		if (CanHelpAlly())
		{
			CheckForInjuredAllies();
		}
		
		FindHighGroundPosition(NULL);
		CalculateFlankPositions();
		
		if (flHealth < 0.5f && m_retreatRoute.waypoints.Count() == 0)
		{
			CalculateRetreatRoute();
		}
		
		// ===== EXISTING LOGIC =====
		
		// Critical health -> retreat
		if ( flHealth < 0.25f )
		{
			TacticTaskNode task = {0};
			task.task = TASK_RETREAT;
			task.startTime = gpGlobals->curtime;
			task.duration = 5.0f;
			m_taskList.AddToTail( task );
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "  -> Task: RETREAT (5.0s)\n" );
			return;
		}
		
		// Last survivor behavior - defensive with ranged support request
		if ( m_tacticState.m_bIsLastSurvivor )
		{
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "[LAST_SURVIVOR] NPC %s: last squad member alive\n", GetOuter()->GetDebugName() );

			// Low health when alone = call for help
			if ( flHealth < 0.5f )
			{
				TacticTaskNode task = {0};
				task.task = TASK_RETREAT;
				task.startTime = gpGlobals->curtime;
				task.duration = 3.0f;
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: RETREAT (call help) (3.0s)\n" );
			}
			
			// Throw grenades aggressively (80% chance instead of 60%)
			if ( m_tacticState.m_bPlayerSeen && CanThrowGrenade() && RandomInt(0, 4) < 4 )
			{
				TacticTaskNode task = {0};
				task.task = TASK_GRENADE;
				task.startTime = gpGlobals->curtime;
				task.duration = 1.0f;  // Shorter duration for rapid fire
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: GRENADE (aggressive, last survivor) (1.0s)\n" );
			}
			
			return;  // Skip normal task generation, only do last survivor tasks
		}
		
		// Low health -> reposition
		if ( flHealth < 0.5f && flDist < 500 )
		{
			TacticTaskNode task = {0};
			task.task = TASK_REPOSITION;
			task.startTime = gpGlobals->curtime;
			task.duration = 2.0f;
			m_taskList.AddToTail( task );
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "  -> Task: REPOSITION (2.0s)\n" );
		}
		
		// ===== NEW: HELP INJURED ALLY =====
		if (CanHelpAlly() && m_pInjuredAlly && m_pInjuredAlly->IsAlive())
		{
			float flInjuredHealth = (float)m_pInjuredAlly->GetHealth() / m_pInjuredAlly->GetMaxHealth();
			if (flInjuredHealth < 0.4f)
			{
				TacticTaskNode task = {0};
				task.task = TASK_REPOSITION;
				task.startTime = gpGlobals->curtime;
				task.duration = 3.0f;
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: HELP_ALLY (health: %.0f%%) (3.0s)\n", flInjuredHealth * 100 );
			}
		}
		
		// ===== NEW: HOLD CHOKEPOINT =====
		if (IsChokepointSafe())
		{
			Vector vecChoke;
			if (FindChokepoint(&vecChoke))
			{
				TacticTaskNode task = {0};
				task.task = TASK_REPOSITION;
				task.startTime = gpGlobals->curtime;
				task.duration = 3.0f;
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: HOLD_CHOKEPOINT (3.0s)\n" );
			}
		}
		
		// Frequently take cover to avoid getting pinned down
		if ( flHealth < 0.5f || (flDist < 200 && RandomInt(0, 10) < 2) )
		{
			TacticTaskNode task = {0};
			task.task = TASK_REPOSITION;
			task.startTime = gpGlobals->curtime;
			task.duration = 1.5f;
			m_taskList.AddToTail( task );
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "  -> Task: TAKE_COVER (1.5s)\n" );
		}
		
		// Player visible -> aggressive chain
		if ( m_tacticState.m_bPlayerSeen )
		{
			// Aggressive grenade usage (higher base chance)
			float flGrenadeChance = m_flGrenadeChance * 1.5f;  // 50% boost
			if ( bIsMetroPolice && flHealth < 0.3f )
				flGrenadeChance *= 2.0f;  // Panic boost for metro at low health
			
			if ( CanThrowGrenade() && RandomFloat(0, 1.0f) < flGrenadeChance )
			{
				TacticTaskNode task = {0};
				task.task = TASK_GRENADE;
				task.startTime = gpGlobals->curtime;
				task.duration = 1.0f;  // Shorter duration, more frequent
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: GRENADE (aggressive, chance: %.0f%%) (1.0s)\n", flGrenadeChance * 100 );
			}
			
			// Frag grenade at cover more aggressively
			if ( CanThrowFragGrenade() && RandomFloat(0, 1.0f) < 0.4f )
			{
				ThrowFragGrenadeAtCover();
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Action: threw FRAG at cover\n" );
			}
			
			// Role-based tactics - more aggressive
			if ( m_currentRole == ROLE_SUPPRESSOR )
			{
				TacticTaskNode task = {0};
				task.task = TASK_SUPPRESS;
				task.startTime = gpGlobals->curtime;
				task.duration = 2.0f;  // Shorter suppression, faster adapt
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: SUPPRESS (3.0s)\n" );
			}
			else if ( m_currentRole == ROLE_FLANKER )
			{
				TacticTaskNode task = {0};
				task.task = TASK_FLANK;
				task.startTime = gpGlobals->curtime;
				task.duration = 4.0f;
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: FLANK (4.0s)\n" );
			}
			else if ( m_currentRole == ROLE_RESERVE )
			{
				TacticTaskNode task = {0};
				task.task = TASK_REPOSITION;
				task.startTime = gpGlobals->curtime;
				task.duration = 2.0f;
				m_taskList.AddToTail( task );
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "  -> Task: POSITION (support) (2.0s)\n" );
			}
			
			// Always add aggressive hunt task to push forward
			TacticTaskNode huntTask = {0};
			huntTask.task = TASK_HUNT;
			huntTask.startTime = gpGlobals->curtime;
			huntTask.duration = 3.0f;
			m_taskList.AddToTail( huntTask );
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "  -> Task: HUNT (advance) (3.0s)\n" );
		}
		else
		{
			// Player not seen -> hunt to find
			TacticTaskNode task = {0};
			task.task = TASK_HUNT;
			task.startTime = gpGlobals->curtime;
			task.duration = 5.0f;
			m_taskList.AddToTail( task );
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "  -> Task: HUNT (search) (5.0s)\n" );
		}
	}
}

bool CAI_TacticBehavior::IsTaskComplete()
{
	if ( m_taskList.Count() == 0 )
		return true;
	
	TacticTaskNode &task = m_taskList[m_currentTaskIdx];
	bool bComplete = (gpGlobals->curtime - task.startTime) > task.duration;
	
	// Dynamic role switching: if SUPPRESSOR fails to suppress, switch to FLANKER
	if ( bComplete && m_currentRole == ROLE_SUPPRESSOR )
	{
		if ( m_suppressionData.bIsSuppressing && !HasLineOfFireToPlayer() )
		{
			// Can't suppress anymore - switch to flanking
			m_currentRole = ROLE_FLANKER;
			if ( ai_tactic_debug.GetBool() )
				DevMsg( "[ADAPT] NPC %s: suppression failed, switching to FLANKER\n", GetOuter()->GetDebugName() );
		}
	}
	
	return bComplete;
}

void CAI_TacticBehavior::SwitchToNextTask()
{
	if ( m_taskList.Count() == 0 )
		return;
	
	m_currentTaskIdx++;
	if ( m_currentTaskIdx >= m_taskList.Count() )
	{
		m_currentTaskIdx = 0;
		m_nextTaskSwitchTime = gpGlobals->curtime;
	}
}

void CAI_TacticBehavior::ExecuteCurrentTask()
{
	if ( m_taskList.Count() == 0 )
		return;
	
	// Task execution is handled by SelectGoal() -> goal conversion
}

//-----------------------------------------------------------------------------
// Squad Coordination
//-----------------------------------------------------------------------------
void CAI_TacticBehavior::CoordinateWithSquad()
{
	CAI_BaseNPC *pNPC = GetOuter();
	if ( !pNPC || !pNPC->GetSquad() )
		return;
	
	CAI_Squad *pSquad = pNPC->GetSquad();
	AISquadIter_t iter;
	int aliveCount = 0;
	
	// Count alive members
	for ( CAI_BaseNPC *pMember = pSquad->GetFirstMember( &iter ); pMember; pMember = pSquad->GetNextMember( &iter ) )
	{
		if ( pMember && pMember->IsAlive() )
			aliveCount++;
	}
	
	// First member = COMMANDER
	CAI_BaseNPC *pFirstMember = pSquad->GetFirstMember( &iter );
	if ( pFirstMember == pNPC )
	{
		m_eSquadRank = RANK_COMMANDER;
		// Commander assigns all roles globally
		pSquad->AssignSquadRoles();
		
		// Coordinate synchronized attack if we have multiple alive members
		if ( aliveCount > 1 && pNPC->GetEnemy() )
		{
			CoordinateSynchronizedAttack();
		}
	}
	else
	{
		m_eSquadRank = RANK_GRUNT;
	}
	
	// Get this NPC's assigned role from squad
	int iAssignedRole = pSquad->GetMemberRole( pNPC );
	if ( iAssignedRole >= ROLE_SOLO && iAssignedRole <= ROLE_EXPLOSIVES )
	{
		m_currentRole = (ESquadRole)iAssignedRole;
	}
	else
	{
		m_currentRole = ROLE_RESERVE;
	}
	
	// Debug output
	if ( ai_tactic_debug.GetBool() )
	{
		const char *roleNames[] = { "SOLO", "SUPPRESSOR", "FLANKER", "RESERVE", "RETREATING", "MEDIC", "SNIPER", "EXPLOSIVES" };
		const char *rankNames[] = { "GRUNT", "SERGEANT", "COMMANDER" };
		DevMsg( "[SQUAD_COORD] NPC %s rank: %s role: %s (alive: %d)\n",
			pNPC->GetDebugName(), rankNames[m_eSquadRank], roleNames[m_currentRole], aliveCount );
	}
}

//-----------------------------------------------------------------------------
// Communication
//-----------------------------------------------------------------------------
void CAI_TacticBehavior::CommunicatePosition()
{
	if ( gpGlobals->curtime - m_lastPositionReportTime < 1.5f )  // More frequent: 1.5 sec
		return;
	
	m_lastPositionReportTime = gpGlobals->curtime;
	
	CAI_BaseNPC *pNPC = GetOuter();
	Vector playerPos = m_tacticState.m_vecLastPlayerPos;
	
	// Higher priority and larger radius for coordination
	CSoundEnt::InsertSound( SOUND_TACTICAL_ALERT, playerPos, 750, 1.5f, pNPC, SOUND_PRIORITY_HIGH );
	
	if ( ai_tactic_debug.GetBool() )
	{
		DevMsg( "[COMMS_POS] NPC %s broadcasting player at (%.0f %.0f %.0f)\\n",
			pNPC->GetDebugName(), playerPos.x, playerPos.y, playerPos.z );
	}
}

void CAI_TacticBehavior::CommunicateDamage()
{
	CAI_BaseNPC *pNPC = GetOuter();
	float healthRatio = pNPC->GetHealth() / (float)pNPC->GetMaxHealth();
	
	// More aggressive damage reporting: 40% health (was 30%)
	if ( healthRatio < 0.4f )
	{
		// Higher priority sound with larger radius
		CSoundEnt::InsertSound( SOUND_DANGER, pNPC->GetAbsOrigin(), 500, 1.0f, pNPC, SOUND_PRIORITY_HIGH );
		
		if ( ai_tactic_debug.GetBool() )
		{
			DevMsg( "[COMMS_DMG] NPC %s health critical: %.0f%% - MAYDAY\\n",
				pNPC->GetDebugName(), healthRatio * 100 );
		}
	}
}

//-----------------------------------------------------------------------------
// Synchronized Attack Coordination
//-----------------------------------------------------------------------------
void CAI_TacticBehavior::CoordinateSynchronizedAttack()
{
	CAI_BaseNPC *pNPC = GetOuter();
	if ( !pNPC || !pNPC->GetSquad() || m_eSquadRank != RANK_COMMANDER )
		return;

	CAI_Squad *pSquad = pNPC->GetSquad();
	AISquadIter_t iter;

	// Check if attack sync timer expired - time to signal attack (more frequent: 2 sec cooldown)
	if ( m_flNextSyncAttackTime > gpGlobals->curtime )
		return;

	// Find ready members (can see enemy, in combat)
	int readyCount = 0;
	CAI_BaseNPC *pMember = pSquad->GetFirstMember( &iter );
	while ( pMember )
	{
		if ( pMember && pMember->IsAlive() && pMember->GetEnemy() )
		{
			if ( pMember->HasCondition( COND_CAN_RANGE_ATTACK1 ) || pMember->HasCondition( COND_CAN_RANGE_ATTACK2 ) )
			{
				readyCount++;
			}
		}
		pMember = pSquad->GetNextMember( &iter );
	}

	// If we have enough members ready, signal coordinated attack
	if ( readyCount >= 2 )
	{
		// Broadcast sound signal for synchronized attack
		CSoundEnt::InsertSound( SOUND_TACTICAL_ALERT, pNPC->GetAbsOrigin(), 500, 0.5f, pNPC, SOUND_PRIORITY_HIGH );
		
		// Set synchronized attack time window (all members attack within next 1 second)
		m_flSyncAttackTime = gpGlobals->curtime + 0.3f;
		m_flNextSyncAttackTime = gpGlobals->curtime + 2.0f;  // Shorter cooldown: 2 sec (was 3)

		if ( ai_tactic_debug.GetBool() )
		{
			DevMsg( "[SYNC_ATTACK] Commander %s signaling synchronized attack (%d members ready)\n",
				pNPC->GetDebugName(), readyCount );
		}

		// Tell all members to sync their attack
		pMember = pSquad->GetFirstMember( &iter );
		while ( pMember )
		{
			if ( pMember && pMember != pNPC && pMember->IsAlive() )
			{
				CAI_TacticBehavior *pTactic = NULL;
				if ( pMember->GetBehavior( &pTactic ) && pTactic )
				{
					pTactic->m_flSyncAttackTime = m_flSyncAttackTime;
				}
			}
			pMember = pSquad->GetNextMember( &iter );
		}
	}
}

void CAI_TacticBehavior::AnalyzePlayerBehavior()
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return;
	
	Vector playerPos = pPlayer->GetAbsOrigin();
	Vector playerVel = pPlayer->GetAbsVelocity();
	float flPlayerSpeed = playerVel.Length();
	
	// Track elevation usage
	if ( playerPos.z > m_playerLastSeenPos_z + 50 )
	{
		m_playerUsesGrenades = true;
		// Counter: use more grenades ourselves + flank from low ground
		m_flGrenadeChance = MIN(0.65f, m_flGrenadeChance + 0.05f);
	}
	
	// Track aggressive movement (running)
	if ( flPlayerSpeed > 300.0f )
	{
		// Player is mobile - use more flanks, predict movement
		m_flFlankChance = MIN(0.85f, m_flFlankChance + 0.03f);
	}
	
	// Track stationary behavior (camping)
	if ( flPlayerSpeed < 50.0f && m_tacticState.m_bPlayerSeen )
	{
		// Player camping - increase grenade/frag attacks
		m_flGrenadeChance = MIN(0.70f, m_flGrenadeChance + 0.08f);
	}
	
	// Track if player uses cover heavily (positions change)
	if ( (playerPos - m_playerLastSeenPos).Length() < 100.0f && m_tacticState.m_bPlayerSeen )
	{
		// Player doesn't move much - they're in cover
		// Counter: aggressive flank + suppress
		m_flCoverDesirability = MAX(0.4f, m_flCoverDesirability - 0.05f);
	}
	
	m_playerLastSeenPos_z = playerPos.z;
	
	if ( ai_tactic_debug.GetBool() && RandomInt(0, 60) == 0 )
	{
		DevMsg( "[ANALYZE] NPC %s: speed=%.0f grenadeChance=%.0f%% flankChance=%.0f%% camper=%s\\n",
			GetOuter()->GetDebugName(),
			flPlayerSpeed,
			m_flGrenadeChance * 100,
			m_flFlankChance * 100,
			m_playerUsesGrenades ? "HIGH" : "MOBILE" );
	}
}

//-----------------------------------------------------------------------------
// Low Health Behavior Application
//-----------------------------------------------------------------------------
void CAI_TacticBehavior::ApplyLowHealthBehaviors( void )
{
	CAI_BaseNPC *pNPC = GetOuter();
	if ( !pNPC )
		return;

	float flHealthRatio = m_tacticState.m_flHealthRatio;

	// At 25-30% health: reduce speed, increase fire rate, add spread
	if ( flHealthRatio >= 0.25f && flHealthRatio <= 0.30f )
	{
		// Store low health state for NPC-specific handling
		m_tacticState.m_bInCombat = true;  // Mark as urgent combat state

		// Mark low health for NPC-specific fire rate handling
		m_tacticState.m_flHealthRatio = flHealthRatio;

		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[LOW_HEALTH] NPC %s: speed reduced, fire rate increased (health: %.0f%%)\n",
				pNPC->GetDebugName(), flHealthRatio * 100 );
	}
	else if ( flHealthRatio < 0.25f )
	{
		// Store low health state for NPC-specific handling
		m_tacticState.m_bInCombat = true;  // Mark as urgent combat state

		// Mark low health for NPC-specific fire rate handling
		m_tacticState.m_flHealthRatio = flHealthRatio;

		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[CRITICAL_HEALTH] NPC %s: speed critical, fire rate critical (health: %.0f%%)\n",
				pNPC->GetDebugName(), flHealthRatio * 100 );
	}
}

// Purpose: Select which tactical goal to pursue
ETacticGoal CAI_TacticBehavior::SelectGoal( void )
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return TACTIC_GOAL_NONE;

	// ===== PRIORITY: DEFLECT INCOMING GRENADE =====
	if (m_tacticState.m_hIncomingGrenade && m_tacticState.m_hIncomingGrenade->IsAlive())
	{
		if (ShouldDeflectGrenade())
		{
			if (ai_tactic_debug.GetBool())
				DevMsg("[SELECT_GOAL] NPC %s: DEFLECT grenade priority\n", GetOuter()->GetDebugName());
			return TACTIC_GOAL_DEFLECT_GRENADE;
		}
	}

	// ===== NEW: COMMANDER SYSTEM =====
	// If we're commander, issue orders to squad
	if (m_eSquadRank == RANK_COMMANDER)
	{
		CommanderIssueOrder();
	}

	// If we have order from commander, follow it (5 sec duration)
	if (m_eCurrentOrder != ORDER_NONE)
	{
		float flOrderAge = gpGlobals->curtime - m_flOrderTime;
		
		if (flOrderAge < 5.0f)
		{
			switch (m_eCurrentOrder)
			{
			case ORDER_SUPPRESS:
				if (ai_tactic_debug.GetBool())
					DevMsg("[ORDER] NPC %s: following SUPPRESS order\n", GetOuter()->GetDebugName());
				return TACTIC_GOAL_SUPPRESS;
			
			case ORDER_FLANK_LEFT:
			case ORDER_FLANK_RIGHT:
				if (ai_tactic_debug.GetBool())
					DevMsg("[ORDER] NPC %s: following FLANK order\n", GetOuter()->GetDebugName());
				return TACTIC_GOAL_FLANK;
			
			case ORDER_ADVANCE:
				if (ai_tactic_debug.GetBool())
					DevMsg("[ORDER] NPC %s: following ADVANCE order\n", GetOuter()->GetDebugName());
				return TACTIC_GOAL_KILL_PLAYER;
			
			case ORDER_RETREAT:
				if (ai_tactic_debug.GetBool())
					DevMsg("[ORDER] NPC %s: following RETREAT order\n", GetOuter()->GetDebugName());
				return TACTIC_GOAL_RETREAT;
			}
		}
		else
		{
			m_eCurrentOrder = ORDER_NONE;
		}
	}

	// Build/rebuild task list
	BuildTaskList();

	// Apply low health behaviors
	ApplyLowHealthBehaviors();

	// If critically wounded, prefer retreat
	if ( m_tacticState.m_flHealthRatio < 0.25f )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[SELECT_GOAL] NPC %s: critical health, retreating\n",
				GetOuter()->GetDebugName() );
		return TACTIC_GOAL_RETREAT;
	}

	// NEW: Fear-based retreat for npc_metropolice
	CAI_BaseNPC *pNPC = GetOuter();
	bool bIsMetroPolice = FClassnameIs( pNPC, "npc_metropolice" );
	if ( bIsMetroPolice && m_flFearLevel > 0.6f )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[SELECT_GOAL] NPC %s: high fear (%.2f), retreating\n",
				GetOuter()->GetDebugName(), m_flFearLevel );
		return TACTIC_GOAL_RETREAT;
	}

	// Execute current task from task list
	if ( m_taskList.Count() > 0 )
	{
		// Check if current task is complete
		if ( IsTaskComplete() )
		{
			SwitchToNextTask();
		}

		TacticTaskNode &currentTask = m_taskList[m_currentTaskIdx];
		ETacticGoal eTaskGoal = TACTIC_GOAL_NONE;
		
		// Add decision randomness: 20% chance to pick suboptimal tactic (avoid robot feel)
		bool bSkipOptimal = (RandomFloat(0, 1.0f) < 0.20f);
		if ( bSkipOptimal && RandomInt(0, 1) )
		{
			// Pick random alternative tactic
			switch ( RandomInt(0, 3) )
			{
			case 0:
				eTaskGoal = TACTIC_GOAL_FLANK;
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "[RANDOMNESS] NPC %s: chose suboptimal FLANK\\n", GetOuter()->GetDebugName() );
				break;
			case 1:
				eTaskGoal = TACTIC_GOAL_SUPPRESS;
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "[RANDOMNESS] NPC %s: chose suboptimal SUPPRESS\\n", GetOuter()->GetDebugName() );
				break;
			case 2:
				eTaskGoal = TACTIC_GOAL_TAKE_COVER;
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "[RANDOMNESS] NPC %s: chose suboptimal COVER\\n", GetOuter()->GetDebugName() );
				break;
			}
			
			if ( eTaskGoal != TACTIC_GOAL_NONE )
				return eTaskGoal;
		}

		switch ( currentTask.task )
		{
		case TASK_PATROL:
			eTaskGoal = TACTIC_GOAL_PATROL;
			break;
		case TASK_HUNT:
			eTaskGoal = TACTIC_GOAL_KILL_PLAYER;
			break;
		case TASK_SUPPRESS:
			eTaskGoal = TACTIC_GOAL_SUPPRESS;
			break;
		case TASK_FLANK:
			eTaskGoal = TACTIC_GOAL_FLANK;
			break;
		case TASK_RETREAT:
			eTaskGoal = TACTIC_GOAL_RETREAT;
			break;
		case TASK_GRENADE:
			eTaskGoal = TACTIC_GOAL_GRENADE;
			break;
		case TASK_REPOSITION:
			eTaskGoal = TACTIC_GOAL_TAKE_COVER;
			break;
		default:
			eTaskGoal = TACTIC_GOAL_KILL_PLAYER;
		}

		if ( ai_tactic_debug.GetBool() )
		{
			const char *taskNames[] = { "NONE", "PATROL", "HUNT", "SUPPRESS", "FLANK", "RETREAT", "WAIT", "REPOSITION", "GRENADE" };
			const char *goalNames[] = { "NONE", "PATROL", "KILL_PLAYER", "TAKE_COVER", "FLANK", "RETREAT", "SUPPRESS", "GRENADE", "CALL_REINFORCE", "DEFLECT", "SELF_DESTRUCT" };
			DevMsg( "[TASK_EXEC] NPC %s: task=%s goal=%s (%.1f/%.1fs)\n",
				GetOuter()->GetDebugName(),
				taskNames[currentTask.task],
				goalNames[eTaskGoal],
				gpGlobals->curtime - currentTask.startTime,
				currentTask.duration );
		}

		return eTaskGoal;
	}

	// Fallback if no task list (should not happen)
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[SELECT_GOAL] NPC %s: no task list, default to HUNT\n",
			GetOuter()->GetDebugName() );

	return TACTIC_GOAL_KILL_PLAYER;
}

// Purpose: Dynamic replanning: called when current plan becomes invalid
bool CAI_TacticBehavior::ShouldReplan( void )
{
	return m_flNextReplanTime.Expired();
}

void CAI_TacticBehavior::Replan( void )
{
	m_flNextReplanTime.Force();
}

// Purpose: Main schedule selection for this behavior
int CAI_TacticBehavior::SelectSchedule()
{
	ETacticGoal eGoal = SelectGoal();
	m_tacticState.m_ePreviousGoal = m_tacticState.m_eCurrentGoal;
	m_tacticState.m_eCurrentGoal = eGoal;
	m_tacticState.m_flGoalSetTime = gpGlobals->curtime;

	if ( ai_tactic_debug.GetBool() && eGoal == TACTIC_GOAL_DEFLECT_GRENADE )
		DevMsg( "[DEFLECT] SelectSchedule called for NPC %s, returning DEFLECT schedule\n", GetOuter()->GetDebugName() );

	// Throttle replanning
	m_flNextReplanTime.Set( 0.3f );

	switch ( eGoal )
	{
	case TACTIC_GOAL_PATROL:
		return SCHED_IDLE_WANDER;
	case TACTIC_GOAL_KILL_PLAYER:
		return SCHED_CHASE_ENEMY;
	case TACTIC_GOAL_TAKE_COVER:
		return SelectSchedule_TakeCover();
	case TACTIC_GOAL_FLANK:
		return SelectSchedule_Flank();
	case TACTIC_GOAL_RETREAT:
		return SelectSchedule_Retreat();
	case TACTIC_GOAL_SUPPRESS:
		return SelectSchedule_Suppress();
	case TACTIC_GOAL_GRENADE:
		return SelectSchedule_Grenade();
	case TACTIC_GOAL_CALL_REINFORCE:
		return SCHED_IDLE_STAND;  // Stay in place, wait for backup
	case TACTIC_GOAL_DEFLECT_GRENADE:
		return SelectSchedule_DeflectGrenade();
	case TACTIC_GOAL_SELF_DESTRUCT:
		return SelectSchedule_SelfDestruct();
	default:
		return BaseClass::SelectSchedule();
	}
}

//-----------------------------------------------------------------------------
// Goal -> Schedule mappings
//-----------------------------------------------------------------------------

int CAI_TacticBehavior::SelectSchedule_TakeCover()
{
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[TAKE_COVER] NPC %s taking defensive cover\n", GetOuter()->GetDebugName() );
	
	return SCHED_TAKE_COVER_FROM_ENEMY;
}

int CAI_TacticBehavior::SelectSchedule_Flank()
{
	Vector vecFlankPos;
	if ( FindFlankPosition( &vecFlankPos ) )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[FLANK] NPC %s moving to flank (%.0f %.0f)\n", 
				GetOuter()->GetDebugName(), vecFlankPos.x, vecFlankPos.y );
		
		GetOuter()->GetNavigator()->SetGoal( vecFlankPos );
		return SCHED_TAKE_COVER_FROM_ENEMY;
	}
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[FLANK] NPC %s: no flank position\n", GetOuter()->GetDebugName() );
	
	return SCHED_RANGE_ATTACK1;
}

int CAI_TacticBehavior::SelectSchedule_Retreat()
{
	Vector vecRetreatPos;
	if ( FindRetreatPosition( &vecRetreatPos ) )
	{
		AI_NavGoal_t goal( vecRetreatPos );
		goal.tolerance = 64.0f;
		goal.activity = ACT_RUN;
		if ( GetOuter()->GetNavigator()->SetGoal( goal ) )
			return SCHED_RUN_FROM_ENEMY;
	}
	return SCHED_RUN_FROM_ENEMY;
}

int CAI_TacticBehavior::SelectSchedule_Suppress()
{
	float flDistToPlayer = DistanceToPlayer();
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[SUPPRESS_ENTRY] NPC %s dist=%.0f hasLOS=%d\n", GetOuter()->GetDebugName(), flDistToPlayer, HasLineOfFireToPlayer() ? 1 : 0 );
	
	// Check if synchronized attack is active - hold fire until sync time
	if ( m_flSyncAttackTime > gpGlobals->curtime )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[SUPPRESS] NPC %s waiting for sync attack signal (%.1f sec)\n", 
				GetOuter()->GetDebugName(), m_flSyncAttackTime - gpGlobals->curtime );
		
		// Take cover and wait for sync
		return SCHED_TAKE_COVER_FROM_ENEMY;
	}

	if ( flDistToPlayer > 300 && HasLineOfFireToPlayer() )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[SUPPRESS] NPC %s advancing while suppressing (dist: %.0f)\n", 
				GetOuter()->GetDebugName(), flDistToPlayer );
		
		return SCHED_CHASE_ENEMY;
	}
	
	// Check emotion-based alt-fire for metro cops
	CAI_BaseNPC *pNPC = GetOuter();
	if ( pNPC && pNPC->GetActiveWeapon() )
	{
		int iClip2 = pNPC->GetActiveWeapon()->Clip2();
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[SUPPRESS_ALTFIRE_CHECK] NPC %s weapon=%s clip2=%d\n", 
				pNPC->GetDebugName(), 
				pNPC->GetActiveWeapon()->GetClassname(), 
				iClip2 );
		
		if ( iClip2 >= 1 )
		{
			// Safety check: don't launch grenades if allies are too close
			bool bAlliesNearby = false;
			if ( pNPC->IsInSquad() )
			{
				AISquadIter_t iter;
				CAI_Squad *pSquad = pNPC->GetSquad();
				if ( pSquad )
				{
					for ( CAI_BaseNPC *pMember = pSquad->GetFirstMember( &iter ); pMember; pMember = pSquad->GetNextMember( &iter ) )
					{
						if ( pMember && pMember != pNPC && pMember->IsAlive() )
						{
							float flDist = pNPC->GetAbsOrigin().DistTo( pMember->GetAbsOrigin() );
							if ( flDist < 150.0f )
							{
								bAlliesNearby = true;
								break;
							}
						}
					}
				}
			}
			
			if ( !bAlliesNearby && flDistToPlayer >= 300.0f )
			{
				float flAltFireChance = GetAltFireChance();
				float flRoll = RandomFloat(0, 100.0f);
				
				if ( ai_tactic_debug.GetBool() )
					DevMsg( "[SUPPRESS_ROLL] NPC %s chance=%.1f%% roll=%.1f\n", pNPC->GetDebugName(), flAltFireChance, flRoll );
				
				if ( flRoll < flAltFireChance )
				{
					if ( pNPC->OccupyStrategySlot( SQUAD_SLOT_SPECIAL_ATTACK ) )
					{
						if ( ai_tactic_debug.GetBool() )
							DevMsg( "[ALT_FIRE_EMOTION] NPC %s using launcher (chance: %.1f%%)\n", 
								pNPC->GetDebugName(), flAltFireChance );
						return SCHED_RANGE_ATTACK2;
					}
				}
			}
		}
	}
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[SUPPRESS] NPC %s crouching and suppressing\n", GetOuter()->GetDebugName() );
	
	return SCHED_RANGE_ATTACK1;
}

int CAI_TacticBehavior::SelectSchedule_Grenade()
{
	CAI_BaseNPC *pNPC = GetOuter();
	if ( !pNPC )
		return SCHED_RANGE_ATTACK1;

	CBaseEntity *pEnemy = pNPC->GetEnemy();
	if ( !pEnemy )
		return SCHED_RANGE_ATTACK1;

	// Check grenade cooldown - 5 second cooldown between throws
	if ( !m_flNextGrenadeTime.Expired() )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[GRENADE] NPC %s: on cooldown\n", 
				pNPC->GetDebugName() );
		return SCHED_RANGE_ATTACK1;
	}

	// Check distance - only throw if player is far enough away (safe from blast radius)
	float flDistToEnemy = (pEnemy->GetAbsOrigin() - pNPC->GetAbsOrigin()).Length();
	if ( flDistToEnemy < 500.0f )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[GRENADE] NPC %s: enemy too close (%.0f), skipping grenade\n", 
				pNPC->GetDebugName(), flDistToEnemy );
		return SCHED_RANGE_ATTACK1;
	}
	
	// NEW: Don't throw if enemies too close - too risky
	if ( flDistToEnemy < 300.0f )
		return SCHED_RANGE_ATTACK1;

	// Calculate grenade throw position
	Vector vecStart = pNPC->GetAbsOrigin() + Vector(0, 0, 60);
	Vector vecToEnemy = pEnemy->GetAbsOrigin() - vecStart;
	VectorNormalize( vecToEnemy );
	
	// Throw velocity with arc
	Vector vecThrow = vecToEnemy * 800.0f;
	vecThrow.z = 300.0f;
	
	Vector vecSpin;
	vecSpin.x = random->RandomFloat( -1000.0, 1000.0 );
	vecSpin.y = random->RandomFloat( -1000.0, 1000.0 );
	vecSpin.z = random->RandomFloat( -1000.0, 1000.0 );

	// Check emotion-based probability of throwing grenade
	bool bIsMetroPolice = FClassnameIs( pNPC, "npc_metropolice" );
	
	float flGrenadeChance = GetAltFireChance();
	float flRoll = RandomFloat(0, 100.0f);
	
	// For combine: flat 30% base chance (no emotions)
	if ( !bIsMetroPolice )
		flGrenadeChance = 30.0f;
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[GRENADE] NPC %s (%s): emotion chance=%.1f%% roll=%.1f distance=%.0f\n", 
			pNPC->GetDebugName(), bIsMetroPolice ? "METRO" : "COMBINE", flGrenadeChance, flRoll, flDistToEnemy );
	
	// Only throw if emotion check passes (metro) or base chance (combine)
	if ( flRoll >= flGrenadeChance )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[GRENADE] NPC %s: emotion rejected grenade, using suppression instead\n", 
				pNPC->GetDebugName() );
		return SCHED_RANGE_ATTACK1;
	}

	// Check for allies in blast radius
	bool bHasAllyInBlastRadius = false;
	const float GRENADE_BLAST_RADIUS = 300.0f;
	
	if ( pNPC->IsInSquad() )
	{
		AISquadIter_t iter;
		CAI_Squad *pSquad = pNPC->GetSquad();
		if ( pSquad )
		{
			for ( CAI_BaseNPC *pMember = pSquad->GetFirstMember( &iter ); pMember; pMember = pSquad->GetNextMember( &iter ) )
			{
				if ( pMember && pMember != pNPC && pMember->IsAlive() )
				{
					float flDist = vecStart.DistTo( pMember->GetAbsOrigin() );
					if ( flDist < GRENADE_BLAST_RADIUS )
					{
						bHasAllyInBlastRadius = true;
						if ( ai_tactic_debug.GetBool() )
							DevMsg( "[GRENADE_SAFETY] NPC %s skipped throw - ally %s in blast radius\n", 
								pNPC->GetDebugName(), pMember->GetDebugName() );
						break;
					}
				}
			}
		}
	}
	
	if ( bHasAllyInBlastRadius )
		return SCHED_RANGE_ATTACK1;

	// Create weapon_frag grenade
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[GRENADE_CREATE] NPC %s throwing weapon_frag grenade at distance %.0f\n", 
			pNPC->GetDebugName(), flDistToEnemy );

	CBaseEntity *pGrenadeEnt = Fraggrenade_Create( vecStart, vec3_angle, vecThrow, vecSpin, pNPC, COMBINE_GRENADE_TIMER, true );
	CBaseGrenade *pGrenade = dynamic_cast<CBaseGrenade*>(pGrenadeEnt);
	if ( pGrenade )
	{
		pGrenade->SetThrower( pNPC );
	}

	// Set cooldown for next grenade throw
	m_flNextGrenadeTime.Set( 5.0f );

	// Return suppress schedule to continue combat
	return SCHED_RANGE_ATTACK1;
}

//-----------------------------------------------------------------------------
// Schedule translation
//-----------------------------------------------------------------------------

int CAI_TacticBehavior::TranslateSchedule( int scheduleType )
{
	return BaseClass::TranslateSchedule( scheduleType );
}

void CAI_TacticBehavior::BuildScheduleTestBits()
{
	// Set up interrupt conditions
	GetOuter()->SetCustomInterruptCondition( COND_SEE_ENEMY );
	GetOuter()->SetCustomInterruptCondition( COND_HEAR_COMBAT );
	GetOuter()->SetCustomInterruptCondition( COND_ENEMY_WENT_NULL );
	BaseClass::BuildScheduleTestBits();
}

//-----------------------------------------------------------------------------
// Helper functions
//-----------------------------------------------------------------------------

bool CAI_TacticBehavior::IsInCover()
{
	CHintCriteria criteria;
	criteria.SetHintType( HINT_TACTICAL_COVER_MED );
	CAI_Hint *pHint = CAI_HintManager::FindHint( GetOuter(), criteria );
	return ( pHint != NULL );
}

bool CAI_TacticBehavior::IsPlayerInCover()
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return false;

	// Method 1: Check for hint-based cover
	CHintCriteria criteria;
	criteria.SetHintType( HINT_TACTICAL_COVER_MED );
	CAI_Hint *pHint = CAI_HintManager::FindHint( pPlayer->GetAbsOrigin(), criteria );
	if ( pHint != NULL )
		return true;

	// Method 2: Trace from NPC to player - if blocked = player in cover
	trace_t tr;
	Vector vecNPCPos = GetOuter()->GetAbsOrigin() + Vector( 0, 0, 36 ); // eye level
	Vector vecPlayerPos = pPlayer->GetAbsOrigin() + Vector( 0, 0, 36 ); // eye level
	
	UTIL_TraceLine( vecNPCPos, vecPlayerPos, MASK_SOLID_BRUSHONLY, GetOuter(), COLLISION_GROUP_NONE, &tr );
	
	// If trace hit something before reaching player = player has cover
	if ( tr.DidHit() && tr.m_pEnt != pPlayer )
		return true;

	return false;
}

bool CAI_TacticBehavior::HasLineOfFireToPlayer()
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return false;

	return GetOuter()->FVisible( pPlayer, 0.1f );
}

float CAI_TacticBehavior::DistanceToPlayer()
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return FLT_MAX;

	return GetOuter()->GetAbsOrigin().DistTo( pPlayer->GetAbsOrigin() );
}





void CAI_TacticBehavior::GatherConditionsNotActive()
{
	// Keep tactical state fresh even when this behavior isn't the active scheduler,
	// so goal selection can react instantly when it takes over.
	GatherConditions();
}



bool CAI_TacticBehavior::CanThrowGrenade()
{
	if ( !GetOuter()->IsAlive() )
		return false;

	// Allow grenade throwing - grenades created directly via Fraggrenade_Create()
	// Don't need weapon in inventory
	return true;
}

void CAI_TacticBehavior::AdaptToPlayerStyle()
{
	static float flLastPlayerSeenTime = 0;
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	
	if (!pPlayer)
		return;
	
	// Track how often player is seen
	if (GetOuter()->FInViewCone(pPlayer))
	{
		flLastPlayerSeenTime = gpGlobals->curtime;
	}
	
	// If player not seen for a while, he's stealthy - increase patrol/caution
	float flTimeSinceLastSeen = gpGlobals->curtime - flLastPlayerSeenTime;
	if (flTimeSinceLastSeen > 10.0f)
	{
		// Player is stealthy - reduce cover usage, increase flanking
		m_flFlankChance += 10.0f;
		m_flFlankChance = MIN(80.0f, m_flFlankChance);
	}
	else if (flTimeSinceLastSeen < 2.0f)
	{
		// Player is aggressive/visible - increase cover usage
		m_flCoverDesirability += 5.0f;
		m_flCoverDesirability = MIN(90.0f, m_flCoverDesirability);
	}
	
	// Check player distance to determine aggression level
	float flDist = (pPlayer->GetAbsOrigin() - GetOuter()->GetAbsOrigin()).Length();
	if (flDist < 300.0f)
	{
		// Player is close and aggressive
		m_flRetreatThreshold -= 2.0f;  // Retreat sooner
		m_flRetreatThreshold = MAX(0.1f, m_flRetreatThreshold);
	}
}





bool CAI_TacticBehavior::FindFlankPosition( Vector *pResult )
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return false;

	Vector vecToPlayer = pPlayer->GetAbsOrigin() - GetOuter()->GetAbsOrigin();
	VectorNormalize( vecToPlayer );
	
	// Pick random side (left or right)
	Vector vecFlankDir = Vector( -vecToPlayer.y, vecToPlayer.x, 0 );
	if ( RandomInt( 0, 1 ) )
		vecFlankDir = vecFlankDir * -1;
	
	// Flank position: beside player, not behind
	Vector vecFlankPos = pPlayer->GetAbsOrigin() + vecFlankDir * 300 + vecToPlayer * 100;
	
	*pResult = vecFlankPos;
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[FLANK] Flank pos computed: %.0f %.0f %.0f\n", vecFlankPos.x, vecFlankPos.y, vecFlankPos.z );
	
	return true; // Just return position, don't set goal yet
}

bool CAI_TacticBehavior::FindRetreatPosition( Vector *pResult )
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if ( !pPlayer )
		return false;

	Vector vecAway = ( GetOuter()->GetAbsOrigin() - pPlayer->GetAbsOrigin() );
	VectorNormalize( vecAway );
	*pResult = GetOuter()->GetAbsOrigin() + vecAway * 256;
	return GetOuter()->GetNavigator()->SetGoal( AI_NavGoal_t( *pResult ) );
}

void CAI_TacticBehavior::DetectIncomingGrenade()
{
	Vector vecOrigin = GetOuter()->GetAbsOrigin();
	const float DETECT_RADIUS = 1200.0f;  // Increased for fast-moving player

	// Check cooldown - don't deflect same grenade twice
	if ( gpGlobals->curtime - m_tacticState.m_flLastDeflectTime < 2.0f )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[DEFLECT] NPC %s: in cooldown (%.2f sec remain)\n", GetOuter()->GetDebugName(), 
				2.0f - (gpGlobals->curtime - m_tacticState.m_flLastDeflectTime) );
		return;
	}

	// Look for frag grenades
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = gEntList.FindEntityByClassname( pEntity, "npc_contactgrenade" ) ) != NULL )
	{
		Vector vecDist = pEntity->GetAbsOrigin() - vecOrigin;
		float flDist = vecDist.Length();

		if ( flDist > DETECT_RADIUS )
			continue;

		IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
		if ( pPhysics )
		{
			Vector vecVel;
			pPhysics->GetVelocity( &vecVel, NULL );
			
			if ( vecVel.Length() > 50 )
			{
				Vector vecNormDist = vecDist;
				VectorNormalize( vecNormDist );
				Vector vecNormVel = vecVel;
				VectorNormalize( vecNormVel );

				float flDot = DotProduct( vecNormDist, vecNormVel );
				if ( flDot < -0.3f )
				{
					// Skip if grenade thrown by ally
					CBaseGrenade *pGrenade = dynamic_cast<CBaseGrenade*>(pEntity);
					if (pGrenade)
					{
						CBaseEntity *pThrower = pGrenade->GetThrower();
						if (pThrower && GetOuter()->IRelationType(pThrower) == D_LI)
							continue;  // Skip ally grenades
					}

					m_tacticState.m_hIncomingGrenade = pEntity;
					m_tacticState.m_flGrenadeDetectTime = gpGlobals->curtime;
					return;
				}
			}
		}
	}

	// Also check weapon_frag_grenade (thrown grenades)
	pEntity = NULL;
	while ( ( pEntity = gEntList.FindEntityByClassname( pEntity, "weapon_frag_grenade" ) ) != NULL )
	{
		Vector vecDist = pEntity->GetAbsOrigin() - vecOrigin;
		float flDist = vecDist.Length();

		if ( flDist > DETECT_RADIUS )
			continue;

		IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
		if ( pPhysics )
		{
			Vector vecVel;
			pPhysics->GetVelocity( &vecVel, NULL );
			
			if ( vecVel.Length() > 50 )
			{
				Vector vecNormDist = vecDist;
				VectorNormalize( vecNormDist );
				Vector vecNormVel = vecVel;
				VectorNormalize( vecNormVel );

				float flDot = DotProduct( vecNormDist, vecNormVel );
				if ( flDot < -0.3f )
				{
					// Skip if grenade thrown by ally
					CBaseGrenade *pGrenade = dynamic_cast<CBaseGrenade*>(pEntity);
					if (pGrenade)
					{
						CBaseEntity *pThrower = pGrenade->GetThrower();
						if (pThrower && GetOuter()->IRelationType(pThrower) == D_LI)
							continue;  // Skip ally grenades
					}

					m_tacticState.m_hIncomingGrenade = pEntity;
					m_tacticState.m_flGrenadeDetectTime = gpGlobals->curtime;
					if ( ai_tactic_debug.GetBool() )
						DevMsg( "[DEFLECT] Detected grenade at dist %.0f\n", flDist );
					if ( ai_tactic_debug.GetBool() )
						DevMsg( "[DEFLECT] Detected weapon_frag at dist %.0f, velocity %.0f\n", flDist, vecVel.Length() );
					return;
				}
			}
		}
	}

	// Check for any entity with grenade in classname (catch-all)
	pEntity = NULL;
	while ( ( pEntity = gEntList.FindEntityByClassname( pEntity, "*grenade*" ) ) != NULL )
	{
		Vector vecDist = pEntity->GetAbsOrigin() - vecOrigin;
		float flDist = vecDist.Length();

		if ( flDist > DETECT_RADIUS )
			continue;

		IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
		if ( pPhysics )
		{
			Vector vecVel;
			pPhysics->GetVelocity( &vecVel, NULL );
			
			if ( vecVel.Length() > 50 )
			{
				Vector vecNormDist = vecDist;
				VectorNormalize( vecNormDist );
				Vector vecNormVel = vecVel;
				VectorNormalize( vecNormVel );

				float flDot = DotProduct( vecNormDist, vecNormVel );
				if ( flDot < -0.3f )
				{
					// Skip if grenade thrown by ally
					CBaseGrenade *pGrenade = dynamic_cast<CBaseGrenade*>(pEntity);
					if (pGrenade)
					{
						CBaseEntity *pThrower = pGrenade->GetThrower();
						if (pThrower && GetOuter()->IRelationType(pThrower) == D_LI)
							continue;  // Skip ally grenades
					}

					m_tacticState.m_hIncomingGrenade = pEntity;
					m_tacticState.m_flGrenadeDetectTime = gpGlobals->curtime;
					if ( ai_tactic_debug.GetBool() )
						DevMsg( "[DEFLECT] Detected %s grenade at dist %.0f\n", pEntity->GetClassname(), flDist );
					return;
				}
			}
		}
	}

	// Clear grenade reference if too old or exploded
	if ( m_tacticState.m_hIncomingGrenade )
	{
		if ( gpGlobals->curtime - m_tacticState.m_flGrenadeDetectTime > 5.0f || 
		     !m_tacticState.m_hIncomingGrenade->IsAlive() )
		{
			m_tacticState.m_hIncomingGrenade = NULL;
		}
	}
}

bool CAI_TacticBehavior::ShouldDeflectGrenade()
{
	if ( !m_tacticState.m_hIncomingGrenade || !m_tacticState.m_hIncomingGrenade->IsAlive() )
		return false;

	// Time window for reaction: detected recently enough to respond
	float flTimeSinceDetect = gpGlobals->curtime - m_tacticState.m_flGrenadeDetectTime;
	if ( flTimeSinceDetect > 2.5f )
		return false; // Too late to dodge

	// Distance check: too close to escape
	float flDist = GetOuter()->GetAbsOrigin().DistTo( m_tacticState.m_hIncomingGrenade->GetAbsOrigin() );
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[DEFLECT] NPC %s: grenade dist=%.0f timeSince=%.2f deflectChance=%.0f%%\n", 
			GetOuter()->GetDebugName(), flDist, flTimeSinceDetect, m_flGrenadeDeflectChanceBase );
	
	// Calculate reaction probability based on distance and adaptation
	float flDeflectChance = m_flGrenadeDeflectChanceBase;  // Base 12.5%
	
	// Closer = higher chance
	if ( flDist < 200 )
		flDeflectChance += 70.0f;  // 82.5% if very close
	else if ( flDist < 400 )
		flDeflectChance += 40.0f;  // 52.5% if reasonably close
	else if ( flDist < 600 )
		flDeflectChance += 20.0f;  // 32.5% if far
	
	// Faster reaction = higher chance
	if ( flTimeSinceDetect < 0.5f )
		flDeflectChance += 25.0f;
	else if ( flTimeSinceDetect < 1.0f )
		flDeflectChance += 15.0f;
	
	// Cap at 100%
	flDeflectChance = MIN(100.0f, flDeflectChance);
	
	return RandomFloat(0, 100.0f) < flDeflectChance;
}

EGrenadeAction CAI_TacticBehavior::DetermineGrenadeAction()
{
	if ( !m_tacticState.m_hIncomingGrenade )
		return GRENADE_ACTION_NONE;

	float flTimeSinceDetect = gpGlobals->curtime - m_tacticState.m_flGrenadeDetectTime;
	
	// Fresh grenade (< 1 sec in flight) - try to deflect/hit it back
	if ( flTimeSinceDetect < 1.0f )
	{
		if ( ai_tactic_debug.GetBool() )
			DevMsg( "[DEFLECT] NPC %s: ACTION_DEFLECT (fresh grenade)\n", GetOuter()->GetDebugName() );
		return GRENADE_ACTION_DEFLECT;
	}

	// Old grenade (> 1 sec) - dodge, it's about to explode
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[DEFLECT] NPC %s: ACTION_DODGE (old grenade, %.2f sec)\n", GetOuter()->GetDebugName(), flTimeSinceDetect );
	return GRENADE_ACTION_DODGE;
}

Vector CAI_TacticBehavior::FindDeflectPosition()
{
	Vector vecOrigin = GetOuter()->GetAbsOrigin();
	
	if ( !m_tacticState.m_hIncomingGrenade )
		return vecOrigin;

	Vector vecGrenadePos = m_tacticState.m_hIncomingGrenade->GetAbsOrigin();
	Vector vecAwayFromGrenade = vecOrigin - vecGrenadePos;
	VectorNormalize( vecAwayFromGrenade );

	// Random side dodge (left or right)
	Vector vecSideways( -vecAwayFromGrenade.y, vecAwayFromGrenade.x, 0 );
	if ( RandomInt( 0, 1 ) )
		vecSideways = vecSideways * -1;

	// Move away AND to the side
	Vector vecDodge = vecOrigin + vecAwayFromGrenade * 200 + vecSideways * 150;
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[DEFLECT] Dodge target: %.0f %.0f %.0f\n", vecDodge.x, vecDodge.y, vecDodge.z );
	
	return vecDodge;
}

int CAI_TacticBehavior::SelectSchedule_DeflectGrenade()
{
	if ( !m_tacticState.m_hIncomingGrenade )
		return SCHED_RUN_FROM_ENEMY;

	EGrenadeAction eAction = DetermineGrenadeAction();
	m_tacticState.m_eGrenadeAction = eAction;

	if ( eAction == GRENADE_ACTION_DEFLECT )
	{
		PerformGrenadeDeflect();
		return SCHED_MELEE_ATTACK1; // Hit animation
	}

	// DODGE: Instant knockback away from grenade
	Vector vecGrenadePos = m_tacticState.m_hIncomingGrenade->GetAbsOrigin();
	Vector vecNPCPos = GetOuter()->GetAbsOrigin();
	Vector vecAwayDir = vecNPCPos - vecGrenadePos;
	VectorNormalize( vecAwayDir );

	Vector vecKnockback = vecAwayDir * 400;
	GetOuter()->SetAbsVelocity( vecKnockback );
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[DEFLECT] NPC %s: DODGE knockback vel=%.0f\n", GetOuter()->GetDebugName(), vecKnockback.Length() );
	
	return SCHED_RUN_FROM_ENEMY;
}

void CAI_TacticBehavior::PerformGrenadeDeflect()
{
	if (!m_tacticState.m_hIncomingGrenade)
		return;

	CBaseEntity *pGrenadeEntity = m_tacticState.m_hIncomingGrenade;
	if (!pGrenadeEntity)
		return;

	// ===== ДИНАМИЧЕСКИЙ ШАНС =====
	float flDeflectChance = 100.0f;

	// 1. ВРЕМЯ ДО ВЗРЫВА - получаем из гранаты
	CBaseGrenade *pGrenade = dynamic_cast<CBaseGrenade*>(pGrenadeEntity);
	float flTimeToExplosion = 2.0f;  // Default fallback
	if (pGrenade)
	{
		flTimeToExplosion = pGrenade->GetDetonateTime() - gpGlobals->curtime;
		if (flTimeToExplosion < 0.0f)
			flTimeToExplosion = 0.0f;
	}
	
	if (flTimeToExplosion < 2.0f)
		flDeflectChance -= 20.0f;
	if (flTimeToExplosion < 1.0f)
		flDeflectChance -= 30.0f;
	if (flTimeToExplosion < 0.5f)
	{
		if (ai_tactic_debug.GetBool())
			DevMsg("[DEFLECT_FAIL] NPC %s: NO TIME (%.2f sec)\n",
				GetOuter()->GetDebugName(), flTimeToExplosion);
		return;
	}

	// 2. ДИСТАНЦИЯ
	float flDistToGrenade = (pGrenadeEntity->GetAbsOrigin() - GetOuter()->GetAbsOrigin()).Length();
	
	if (flDistToGrenade < 100.0f)
		flDeflectChance -= 25.0f;
	else if (flDistToGrenade > 300.0f)
		flDeflectChance -= 40.0f;

	// 3. ЗДОРОВЬЕ
	if (m_tacticState.m_flHealthRatio < 0.25f)
		flDeflectChance -= 30.0f;

	// 4. РОЛЬ
	CAI_Schedule *pSchedule = GetOuter()->GetCurSchedule();
	if (m_currentRole == ROLE_SUPPRESSOR && pSchedule && pSchedule->GetId() == SCHED_RANGE_ATTACK1)
		flDeflectChance -= 15.0f;

	// 5. ПОСЛЕДНИЙ ВЫЖИВШИЙ
	if (m_tacticState.m_bIsLastSurvivor)
		flDeflectChance -= 20.0f;

	// 6. ПОЗИЦИЯ
	if (!GetOuter()->GetNavigator() || GetOuter()->GetNavigator()->IsGoalActive() == false)
		flDeflectChance -= 25.0f;

	flDeflectChance = MAX(0.0f, flDeflectChance);

	if (ai_tactic_debug.GetBool())
	{
		DevMsg("[DEFLECT] NPC %s: calculating deflect chance\n", GetOuter()->GetDebugName());
		DevMsg("  Time: %.2f sec\n", flTimeToExplosion);
		DevMsg("  Distance: %.0f\n", flDistToGrenade);
		DevMsg("  Health: %.0f%%\n", m_tacticState.m_flHealthRatio * 100);
		DevMsg("  FINAL CHANCE: %.0f%%\n", flDeflectChance);
	}

	float flRandom = RandomFloat(0, 100);
	
	if (flRandom > flDeflectChance)
	{
		if (ai_tactic_debug.GetBool())
			DevMsg("[DEFLECT_FAIL] NPC %s: MISSED! (%.0f > %.0f)\n",
				GetOuter()->GetDebugName(), flRandom, flDeflectChance);
		return;
	}

	// УСПЕХ!
	if (ai_tactic_debug.GetBool())
		DevMsg("[DEFLECT_SUCCESS] NPC %s: DEFLECTED! (%.0f <= %.0f)\n",
			GetOuter()->GetDebugName(), flRandom, flDeflectChance);

	// PROJECT BRUTALITY: Kick grenade toward player instead of away
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if (!pPlayer)
	{
		// Fallback: kick away from grenade if no player
		Vector vecAwayFrom = GetOuter()->GetAbsOrigin() - pGrenadeEntity->GetAbsOrigin();
		VectorNormalize(vecAwayFrom);
		
		IPhysicsObject *pPhysics = pGrenadeEntity->VPhysicsGetObject();
		if (pPhysics)
		{
			Vector vecNewVel = vecAwayFrom * 500;
			pPhysics->SetVelocity(&vecNewVel, NULL);
		}
	}
	else
	{
		// PROJECT BRUTALITY: Safety checks before throwing at player
		Vector vecToPlayer = pPlayer->GetAbsOrigin() - pGrenadeEntity->GetAbsOrigin();
		float flDistToPlayer = vecToPlayer.Length();
		
		// Don't throw if player is too close (self-damage risk)
		if (flDistToPlayer < 200.0f)
		{
			if (ai_tactic_debug.GetBool())
				DevMsg("[DEFLECT] NPC %s: Player too close (%.0f < 200), throwing away instead\n",
					GetOuter()->GetDebugName(), flDistToPlayer);
			
			Vector vecAwayFrom = GetOuter()->GetAbsOrigin() - pGrenadeEntity->GetAbsOrigin();
			VectorNormalize(vecAwayFrom);
			
			IPhysicsObject *pPhysics = pGrenadeEntity->VPhysicsGetObject();
			if (pPhysics)
			{
				Vector vecNewVel = vecAwayFrom * 500;
				pPhysics->SetVelocity(&vecNewVel, NULL);
			}
		}
		else
		{
			// Safe to throw at player - simplified check
			Vector vecToPlayerThrow = vecToPlayer;
			VectorNormalize(vecToPlayerThrow);
			
			// Add slight upward angle for arc
			vecToPlayerThrow.z += 0.2f;
			VectorNormalize(vecToPlayerThrow);
			
			Vector vecNewVel = vecToPlayerThrow * 900;
			
			IPhysicsObject *pPhysics = pGrenadeEntity->VPhysicsGetObject();
			if (pPhysics)
			{
				pPhysics->SetVelocity(&vecNewVel, NULL);
			}
			
			if (ai_tactic_debug.GetBool())
				DevMsg("[DEFLECT] NPC %s: Throwing grenade toward player at vel=%.0f\n",
					GetOuter()->GetDebugName(), vecNewVel.Length());
		}
	}

	m_tacticState.m_flLastDeflectTime = gpGlobals->curtime;
	m_tacticState.m_hIncomingGrenade = NULL;
}

int CAI_TacticBehavior::SelectSchedule_SelfDestruct()
{
	// Detonate at critical health - throw grenade as last resort
	Vector vecThrowOrigin = GetOuter()->GetAbsOrigin() + Vector( 0, 0, 40 );
	
	if ( ai_tactic_debug.GetBool() )
		DevMsg( "[SELF_DESTRUCT] NPC %s throwing grenade as last resort!\n", GetOuter()->GetDebugName() );
	
	// Drop a grenade at NPC location
	CBaseEntity *pGrenade = GetOuter()->DropItem( "weapon_frag", vecThrowOrigin, RandomAngle(0,360) );
	if ( pGrenade )
	{
		// Give it initial velocity upward
		pGrenade->SetAbsVelocity( Vector(0, 0, 200) + RandomVector(-50, 50) );
	}
	
	// Kill the NPC
	GetOuter()->TakeDamage( CTakeDamageInfo( GetOuter(), GetOuter(), GetOuter()->GetHealth() + 50, DMG_CRUSH ) );
	
	return SCHED_COMBAT_STAND;
}

//=============================================================================
// ===== 10 НОВЫХ МЕХАНИК =====
//=============================================================================

// ========================================
// 1. ПОДАВЛЕНИЕ (SUPPRESSION)
// ========================================

void CAI_TacticBehavior::StartSuppression(Vector vecTarget, float flDuration)
{
	m_suppressionData.bIsSuppressing = true;
	m_suppressionData.vecSuppressionTarget = vecTarget;
	m_suppressionData.flSuppressionStartTime = gpGlobals->curtime;
	m_suppressionData.flSuppressionDuration = flDuration;

	if (ai_tactic_debug.GetBool())
		DevMsg("[SUPPRESSION] NPC %s: START suppressing for %.1f sec\n",
			GetOuter()->GetDebugName(), flDuration);
}

void CAI_TacticBehavior::ContinueSuppression()
{
	if (!m_suppressionData.bIsSuppressing)
		return;

	float flElapsed = gpGlobals->curtime - m_suppressionData.flSuppressionStartTime;
	
	if (flElapsed < m_suppressionData.flSuppressionDuration)
	{
		GetOuter()->SetHeadDirection(m_suppressionData.vecSuppressionTarget, 0.1f);
		
		// NEW: Dynamic repositioning during suppression (every 2 seconds)
		if (flElapsed > 0.0f && fmod(flElapsed, 2.0f) < 0.1f)
		{
			CAI_BaseNPC *pNPC = GetOuter();
			Vector vecNewPos = pNPC->GetAbsOrigin();
			
			// Random sidestep (left/right)
			Vector vecSide = (m_suppressionData.vecSuppressionTarget - pNPC->GetAbsOrigin()).Cross(Vector(0, 0, 1));
			VectorNormalize(vecSide);
			
			// 50% chance to move left or right
			if (RandomInt(0, 1))
				vecNewPos += vecSide * RandomFloat(50.0f, 150.0f);
			else
				vecNewPos -= vecSide * RandomFloat(50.0f, 150.0f);
			
			// Try to move to new position
			pNPC->GetNavigator()->SetGoal(vecNewPos);
			
			if (ai_tactic_debug.GetBool())
				DevMsg("[SUPPRESSION_REPOSITION] NPC %s: moving to new position\n", pNPC->GetDebugName());
		}
		
		CBaseCombatWeapon *pWeapon = GetOuter()->GetActiveWeapon();
		if (pWeapon)
		{
			pWeapon->m_flNextPrimaryAttack = gpGlobals->curtime + 0.05f;
		}
	}
	else
	{
		StopSuppression();
	}
}

void CAI_TacticBehavior::StopSuppression()
{
	m_suppressionData.bIsSuppressing = false;
	
	if (ai_tactic_debug.GetBool())
		DevMsg("[SUPPRESSION] NPC %s: STOP suppressing\n", GetOuter()->GetDebugName());
}

// ========================================
// 2. ВЫСОТА (HIGH GROUND)
// ========================================

bool CAI_TacticBehavior::FindHighGroundPosition(Vector *pResultPos)
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if (!pPlayer)
		return false;

	Vector vecPlayerPos = pPlayer->GetAbsOrigin();
	float flPlayerHeight = vecPlayerPos.z;
	float flNPCHeight = GetOuter()->GetAbsOrigin().z;

	if (flNPCHeight > flPlayerHeight + 100)
	{
		m_flHeightAdvantage = flNPCHeight - flPlayerHeight;
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[HIGH_GROUND] NPC %s: advantage %.0f units\n",
				GetOuter()->GetDebugName(), m_flHeightAdvantage);
		
		if (pResultPos)
			*pResultPos = GetOuter()->GetAbsOrigin();
		return true;
	}

	return false;
}

bool CAI_TacticBehavior::IsHighGround(Vector vecPos)
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if (!pPlayer)
		return false;

	return (vecPos.z > pPlayer->GetAbsOrigin().z + 50);
}

// ========================================
// 3. ФЛАНГОВЫЕ ПОЗИЦИИ
// ========================================

void CAI_TacticBehavior::CalculateFlankPositions()
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if (!pPlayer)
		return;

	m_flankPositions.Purge();

	Vector vecPlayerPos = pPlayer->GetAbsOrigin();
	Vector vecMyPos = GetOuter()->GetAbsOrigin();
	Vector vecToPlayer = (vecPlayerPos - vecMyPos).Normalized();
	
	// Improved: pick positions closer to enemy + better angles
	for (int i = 0; i < 8; i++)
	{
		float flAngle = (360.0f / 8.0f) * i;
		float flRad = DEG2RAD(flAngle);
		
		// Vary distance: 200-350 units (closer = more aggressive)
		float flDist = 200 + (i % 3) * 75;
		
		Vector vecFlankPos = vecPlayerPos;
		vecFlankPos.x += cos(flRad) * flDist;
		vecFlankPos.y += sin(flRad) * flDist;

		FlankPosition flank;
		flank.vecPos = vecFlankPos;
		flank.flDistance = (vecFlankPos - vecMyPos).Length();
		flank.flAngleFromEnemy = flAngle;
		flank.bOccupied = false;

		m_flankPositions.AddToTail(flank);
	}

	if (ai_tactic_debug.GetBool())
		DevMsg("[FLANK_POS] NPC %s: calculated %d flank positions (closer strategy)\\n",
			GetOuter()->GetDebugName(), m_flankPositions.Count());
}

bool CAI_TacticBehavior::GetAvailableFlankPosition(Vector *pResultPos)
{
	CAI_Squad *pSquad = GetOuter()->GetSquad();
	if (!pSquad || m_flankPositions.Count() == 0)
		return false;

	float flBestDist = 999999;
	FlankPosition *pBestFlank = NULL;
	CAI_BaseNPC *pNPC = GetOuter();

	for (int i = 0; i < m_flankPositions.Count(); i++)
	{
		if (m_flankPositions[i].bOccupied)
			continue;

		// NEW: Check if path is reachable (feasibility check)
		Vector vecFlankPos = m_flankPositions[i].vecPos;
		Vector vecPathDir = (vecFlankPos - pNPC->GetAbsOrigin()).Normalized();
		float flPathDist = (vecFlankPos - pNPC->GetAbsOrigin()).Length();
		
		// Trace path to flank position
		trace_t tr;
		UTIL_TraceLine(pNPC->GetAbsOrigin(), vecFlankPos, MASK_SOLID_BRUSHONLY, pNPC, COLLISION_GROUP_NONE, &tr);
		
		// Skip if path blocked (less than 80% reachable)
		if (tr.fraction < 0.8f)
		{
			if (ai_tactic_debug.GetBool())
				DevMsg("[FLANK_POS] NPC %s: flank position blocked (fraction: %.2f)\n", pNPC->GetDebugName(), tr.fraction);
			continue;
		}

		if (m_flankPositions[i].flDistance < flBestDist)
		{
			flBestDist = m_flankPositions[i].flDistance;
			pBestFlank = &m_flankPositions[i];
		}
	}

	if (pBestFlank)
	{
		*pResultPos = pBestFlank->vecPos;
		pBestFlank->bOccupied = true;
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[FLANK_POS] NPC %s: moving to angle %.0f (feasible)\n",
				pNPC->GetDebugName(), pBestFlank->flAngleFromEnemy);
		
		return true;
	}

	return false;
}

// ========================================
// 4. ПЕРЕЗАРЯЖАНИЕ
// ========================================

void CAI_TacticBehavior::CheckAmmoStatus()
{
	CBaseCombatWeapon *pWeapon = GetOuter()->GetActiveWeapon();
	if (!pWeapon)
		return;

	m_ammoStatus.iCurrentAmmo = pWeapon->m_iClip1;
	m_ammoStatus.iMaxAmmo = pWeapon->GetMaxClip1();
	m_ammoStatus.bNeedsReload = (m_ammoStatus.iCurrentAmmo < 5);

	if (m_ammoStatus.iCurrentAmmo == 0)
		m_eAmmoLevel = AMMO_CRITICAL;
	else if (m_ammoStatus.iCurrentAmmo < m_ammoStatus.iMaxAmmo * 0.25f)
		m_eAmmoLevel = AMMO_LOW;
	else if (m_ammoStatus.iCurrentAmmo < m_ammoStatus.iMaxAmmo * 0.75f)
		m_eAmmoLevel = AMMO_MEDIUM;
	else
		m_eAmmoLevel = AMMO_PLENTY;
}

bool CAI_TacticBehavior::ShouldReload()
{
	if (m_eAmmoLevel == AMMO_CRITICAL || m_eAmmoLevel == AMMO_LOW)
		return true;

	if (GetOuter()->GetActivity() == ACT_RANGE_ATTACK1)
		return false;

	return m_ammoStatus.bNeedsReload;
}

void CAI_TacticBehavior::CoordinateReloading()
{
	CAI_Squad *pSquad = GetOuter()->GetSquad();
	if (!pSquad)
		return;

	int iReloadingCount = 0;
	AISquadIter_t iter;
	CAI_BaseNPC *pMember = pSquad->GetFirstMember(&iter);
	while (pMember)
	{
		if (pMember->IsAlive() && pMember->GetActivity() == ACT_RELOAD)
			iReloadingCount++;
		pMember = pSquad->GetNextMember(&iter);
	}

	if (iReloadingCount > 0)
	{
		StartSuppression(GetOuter()->GetEnemy()->GetAbsOrigin(), 2.0f);
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[RELOAD_COORD] NPC %s: covering ally reload (%d reloading)\n",
				GetOuter()->GetDebugName(), iReloadingCount);
	}
	else if (ShouldReload())
	{
		GetOuter()->CheckAmmo();
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[RELOAD_COORD] NPC %s: RELOADING (ammo level %d)\n",
				GetOuter()->GetDebugName(), m_eAmmoLevel);
	}
}

// ========================================
// 5. ПРЕДСКАЗЫВАЮЩИЙ ОГОНЬ
// ========================================

Vector CAI_TacticBehavior::PredictPlayerPosition(float flTimeAhead)
{
	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if (!pPlayer)
		return vec3_origin;

	Vector vecPlayerPos = pPlayer->GetAbsOrigin();
	
	static Vector vecLastPos = vec3_origin;
	Vector vecVelocity = vecPlayerPos - vecLastPos;
	vecLastPos = vecPlayerPos;

	Vector vecPredictedPos = vecPlayerPos + (vecVelocity * flTimeAhead);

	if (ai_tactic_debug.GetBool())
	{
		float flDistance = (vecPredictedPos - vecPlayerPos).Length();
		if (flDistance > 1.0f)
			DevMsg("[PREDICTIVE] NPC %s: predicting %.0f ahead, distance: %.0f\n",
				GetOuter()->GetDebugName(), flTimeAhead, flDistance);
	}

	return vecPredictedPos;
}

void CAI_TacticBehavior::AdjustFireTrajectory()
{
	if (m_predictiveFire.iPredictiveAccuracy < 100)
		m_predictiveFire.iPredictiveAccuracy += 2;

	float flPredictionTime = 0.5f;
	Vector vecTargetPos = PredictPlayerPosition(flPredictionTime);

	GetOuter()->SetHeadDirection(vecTargetPos, 0.1f);
}

// ========================================
// 6. УПРАВЛЕНИЕ БОЕЗАПАСОМ
// ========================================

void CAI_TacticBehavior::UpdateAmmoLevel()
{
	CheckAmmoStatus();
}

void CAI_TacticBehavior::ManageAmmoUsage()
{
	if (m_eAmmoLevel == AMMO_CRITICAL)
	{
		m_flGrenadeChance = 0.90f;
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[AMMO_MGT] NPC %s: CRITICAL ammo, using grenades\n",
				GetOuter()->GetDebugName());
	}
	else if (m_eAmmoLevel == AMMO_LOW)
	{
		m_flGrenadeChance = 0.50f;
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[AMMO_MGT] NPC %s: LOW ammo, moving to pickup\n",
				GetOuter()->GetDebugName());
	}
	else
	{
		m_flGrenadeChance = 0.60f;
	}
}

// ========================================
// 7. ЗВУКОВЫЕ РЕАКЦИИ
// ========================================

void CAI_TacticBehavior::OnHeardSound(int iSoundType, Vector vecSoundPos)
{
	m_eLastHeardSound = (ESoundReaction)iSoundType;
	m_flLastSoundTime = gpGlobals->curtime;
	m_vecLastSoundPos = vecSoundPos;

	if (ai_tactic_debug.GetBool())
		DevMsg("[SOUND] NPC %s: heard sound type %d at %.0f %.0f %.0f\n",
			GetOuter()->GetDebugName(), iSoundType, vecSoundPos.x, vecSoundPos.y, vecSoundPos.z);

	ReactToSound();
}

void CAI_TacticBehavior::ReactToSound()
{
	switch (m_eLastHeardSound)
	{
	case SOUND_REACT_EXPLOSION:
		GetOuter()->AddLookTarget(m_vecLastSoundPos, 1.0f, 2.0f);
		break;

	case SOUND_REACT_ALLY_SCREAM:
		m_pInjuredAlly = NULL;
		if (ai_tactic_debug.GetBool())
			DevMsg("[REACT] NPC %s: ally screaming! Finding them\n",
				GetOuter()->GetDebugName());
		break;

	case SOUND_REACT_GUNFIRE_NEAR:
		if (ai_tactic_debug.GetBool())
			DevMsg("[REACT] NPC %s: gunfire near! Getting ready\n",
				GetOuter()->GetDebugName());
		break;

	case SOUND_REACT_FOOTSTEPS:
		GetOuter()->AddLookTarget(m_vecLastSoundPos, 1.0f, 2.0f);
		break;
	}
}

// ========================================
// 8. ПОМОЩЬ РАНЕНОМУ (MEDIC)
// ========================================

void CAI_TacticBehavior::CheckForInjuredAllies()
{
	CAI_Squad *pSquad = GetOuter()->GetSquad();
	if (!pSquad)
		return;

	float flClosestInjuredDist = 999999;
	CAI_BaseNPC *pClosestInjured = NULL;

	AISquadIter_t iter;
	CAI_BaseNPC *pMember = pSquad->GetFirstMember(&iter);
	while (pMember)
	{
		if (!pMember->IsAlive() || pMember == GetOuter())
		{
			pMember = pSquad->GetNextMember(&iter);
			continue;
		}

		if (pMember->GetHealth() < pMember->GetMaxHealth() * 0.5f)
		{
			float flDist = (pMember->GetAbsOrigin() - GetOuter()->GetAbsOrigin()).Length();
			
			if (flDist < flClosestInjuredDist && flDist < 500)
			{
				flClosestInjuredDist = flDist;
				pClosestInjured = pMember;
			}
		}

		pMember = pSquad->GetNextMember(&iter);
	}

	m_pInjuredAlly = pClosestInjured;
}

void CAI_TacticBehavior::MoveTowardInjuredAlly()
{
	if (!m_pInjuredAlly || !m_pInjuredAlly->IsAlive())
		return;

	m_bHelpingAlly = true;
	m_flHelpStartTime = gpGlobals->curtime;

	GetOuter()->SetHeadDirection(m_pInjuredAlly->GetAbsOrigin(), 0.1f);

	if (ai_tactic_debug.GetBool())
		DevMsg("[MEDIC] NPC %s: moving to help %s (health: %.0f%%)\n",
			GetOuter()->GetDebugName(),
			m_pInjuredAlly->GetDebugName(),
			(float)m_pInjuredAlly->GetHealth() / m_pInjuredAlly->GetMaxHealth() * 100);
}

bool CAI_TacticBehavior::CanHelpAlly()
{
	if (!m_pInjuredAlly)
		return false;

	if (m_eSquadRank != RANK_SERGEANT && m_eSquadRank != RANK_COMMANDER)
		return false;

	return true;
}

// ========================================
// 9. ЛИНИИ ОТСТУПЛЕНИЯ
// ========================================

void CAI_TacticBehavior::CalculateRetreatRoute()
{
	Vector vecCurrentPos = GetOuter()->GetAbsOrigin();
	
	m_retreatRoute.waypoints.Purge();
	m_retreatRoute.iCurrentWaypoint = 0;

	Vector vecDir = GetOuter()->GetAbsOrigin() - GetOuter()->GetEnemy()->GetAbsOrigin();
	VectorNormalize(vecDir);
	
	for (int i = 1; i <= 5; i++)
	{
		Vector vecWaypoint = vecCurrentPos + (vecDir * 100 * i);
		m_retreatRoute.waypoints.AddToTail(vecWaypoint);
	}

	if (ai_tactic_debug.GetBool())
		DevMsg("[RETREAT_ROUTE] NPC %s: calculated retreat with %d waypoints\n",
			GetOuter()->GetDebugName(), m_retreatRoute.waypoints.Count());
}

Vector CAI_TacticBehavior::GetNextRetreatWaypoint()
{
	if (m_retreatRoute.waypoints.Count() == 0)
		return GetOuter()->GetAbsOrigin();

	if (m_retreatRoute.iCurrentWaypoint < m_retreatRoute.waypoints.Count())
	{
		Vector vecWaypoint = m_retreatRoute.waypoints[m_retreatRoute.iCurrentWaypoint];
		m_retreatRoute.iCurrentWaypoint++;
		return vecWaypoint;
	}

	return m_retreatRoute.waypoints[m_retreatRoute.waypoints.Count() - 1];
}

// ========================================
// 10. БЛОКИРОВКА ДВЕРИ (CHOKEPOINT)
// ========================================

bool CAI_TacticBehavior::FindChokepoint(Vector *pResultPos)
{
	CBaseEntity *pDoor = NULL;
	float flClosestDist = 999999;
	CBaseEntity *pClosestDoor = NULL;

	while ((pDoor = gEntList.FindEntityByClassname(pDoor, "func_door")) != NULL)
	{
		float flDist = (pDoor->GetAbsOrigin() - GetOuter()->GetAbsOrigin()).Length();
		
		if (flDist < flClosestDist && flDist < 500)
		{
			flClosestDist = flDist;
			pClosestDoor = pDoor;
		}
	}

	if (pClosestDoor)
	{
		m_pBlockedDoor = pClosestDoor;
		*pResultPos = pClosestDoor->GetAbsOrigin();
		
		if (ai_tactic_debug.GetBool())
			DevMsg("[CHOKEPOINT] NPC %s: found door at %.0f distance\n",
				GetOuter()->GetDebugName(), flClosestDist);
		
		return true;
	}

	return false;
}

bool CAI_TacticBehavior::IsChokepointSafe()
{
	if (m_tacticState.m_flHealthRatio < 0.30f)
		return false;

	CAI_Squad *pSquad = GetOuter()->GetSquad();
	if (!pSquad || pSquad->NumMembers() < 2)
		return false;

	return true;
}

void CAI_TacticBehavior::HoldChokepoint()
{
	if (!m_pBlockedDoor || !m_pBlockedDoor->IsAlive())
		return;

	m_bBlockingChokepoint = true;

	Vector vecChokepointPos = m_pBlockedDoor->GetAbsOrigin();
	StartSuppression(GetOuter()->GetEnemy()->GetAbsOrigin(), 3.0f);

	if (ai_tactic_debug.GetBool())
		DevMsg("[CHOKEPOINT] NPC %s: HOLDING door position\n",
			GetOuter()->GetDebugName());
}

// ========================================
// КОМАНДЫ КОМАНДИРА
// ========================================

void CAI_TacticBehavior::CommanderIssueOrder()
{
	if (m_eSquadRank != RANK_COMMANDER)
		return;

	CBaseEntity *pPlayer = GetOuter()->GetEnemy();
	if (!pPlayer)
		return;

	Vector vecPlayerPos = pPlayer->GetAbsOrigin();
	Vector vecNPCPos = GetOuter()->GetAbsOrigin();
	Vector vecToPlayer = vecPlayerPos - vecNPCPos;
	float flDist = vecToPlayer.Length();

	ESquadOrder eNewOrder = ORDER_SUPPRESS;

	if (m_tacticState.m_flHealthRatio < 0.3f && m_tacticState.m_iSquadMembersAlive > 1)
	{
		eNewOrder = ORDER_RETREAT;
		if (ai_tactic_debug.GetBool())
			DevMsg("[COMMANDER] Decision: RETREAT (health low)\n");
	}
	else if (flDist > 500)
	{
		eNewOrder = ORDER_ADVANCE;
		if (ai_tactic_debug.GetBool())
			DevMsg("[COMMANDER] Decision: ADVANCE (enemy far)\n");
	}
	else if (flDist < 200)
	{
		eNewOrder = (RandomInt(0, 1) == 0) ? ORDER_SUPPRESS : ORDER_FLANK_LEFT;
		if (ai_tactic_debug.GetBool())
			DevMsg("[COMMANDER] Decision: %s (enemy close)\n",
				eNewOrder == ORDER_SUPPRESS ? "SUPPRESS" : "FLANK");
	}
	else
	{
		eNewOrder = (RandomInt(0, 1) == 0) ? ORDER_FLANK_LEFT : ORDER_FLANK_RIGHT;
		if (ai_tactic_debug.GetBool())
			DevMsg("[COMMANDER] Decision: %s (coordinate)\n",
				eNewOrder == ORDER_FLANK_LEFT ? "FLANK_LEFT" : "FLANK_RIGHT");
	}

	EmitSquadOrder(eNewOrder);
}

void CAI_TacticBehavior::EmitSquadOrder(ESquadOrder eOrder)
{
	CAI_Squad *pSquad = GetOuter()->GetSquad();
	if (!pSquad)
		return;

	CSoundEnt::InsertSound(SOUND_TACTICAL_ALERT, GetOuter()->GetAbsOrigin(), 500, 1.0f, GetOuter());

	AISquadIter_t iter;
	CAI_BaseNPC *pMember = pSquad->GetFirstMember(&iter);
	
	while (pMember)
	{
		if (pMember != GetOuter())
		{
			// TODO: Implement order passing to squad members
			// pMember->OnReceiveOrder(eOrder);
		}
		pMember = pSquad->GetNextMember(&iter);
	}

	if (ai_tactic_debug.GetBool())
		DevMsg("[COMMANDER] NPC %s: issued order %d to squad\n",
			GetOuter()->GetDebugName(), eOrder);
}

void CAI_TacticBehavior::ReceiveSquadOrder(ESquadOrder eOrder)
{
	m_eCurrentOrder = eOrder;
	m_flOrderTime = gpGlobals->curtime;

	if (ai_tactic_debug.GetBool())
		DevMsg("[ORDER_RCV] NPC %s: received order %d\n",
			GetOuter()->GetDebugName(), eOrder);
}

// ========================================
// ОБУЧЕНИЕ НА ГРАНАТАХ
// ========================================

void CAI_TacticBehavior::AdaptToPlayerBehavior()
{
	static int nGrenadeThrownCount = 0;
	static float flLastUpdateTime = 0;

	if (gpGlobals->curtime - flLastUpdateTime < 2.0f)
		return;

	flLastUpdateTime = gpGlobals->curtime;

	if (m_tacticState.m_hIncomingGrenade && m_tacticState.m_hIncomingGrenade->IsAlive())
	{
		nGrenadeThrownCount++;
	}

	if (nGrenadeThrownCount > 0 && nGrenadeThrownCount % 3 == 0)
	{
		m_flGrenadeDeflectChanceBase += 5.0f;
		m_flGrenadeDeflectChanceBase = MIN(80.0f, m_flGrenadeDeflectChanceBase);

		if (ai_tactic_debug.GetBool())
			DevMsg("[ADAPT] Enemy grenades: %d, deflect chance now %.0f%%\n",
				nGrenadeThrownCount, m_flGrenadeDeflectChanceBase);
	}
}

// ========================================
// ДИНАМИЧЕСКИЙ ШАНС ALT_FIRE (ГРАНАТЫ SMG1)
// ========================================

bool CAI_TacticBehavior::IsAltFireSpecialist()
{
	CAI_BaseNPC *pNPC = GetOuter();
	CAI_Squad *pSquad = pNPC->GetSquad();
	
	if (!pSquad)
		return true;  // Solo enemies can use alt-fire
	
	// Check if any squad member is currently using alt-fire
	AISquadIter_t iter;
	CAI_BaseNPC *pMember = pSquad->GetFirstMember(&iter);
	
	while (pMember)
	{
		if (pMember != pNPC)
		{
			// Check if this squad member is currently firing grenades
			// Use a simple heuristic: if they're in RANGE_ATTACK2 schedule or similar
			if (pMember->GetActivity() == ACT_RANGE_ATTACK2)
			{
				// Someone else is already using alt-fire, skip
				return false;
			}
		}
		pMember = pSquad->GetNextMember(&iter);
	}
	
	// No one else is using alt-fire, I can use it
	return true;
}

void CAI_TacticBehavior::CoordinateAltFireRole()
{
	CAI_BaseNPC *pNPC = GetOuter();
	
	// If I'm the specialist, I can use alt-fire (but rarely)
	// If I'm not, never use alt-fire
	if (!IsAltFireSpecialist())
	{
		// Not the specialist - no alt-fire for you
		if (ai_tactic_debug.GetBool())
			DevMsg("[ALT_FIRE] NPC %s: not specialist, skipping alt-fire\n", pNPC->GetDebugName());
		return;
	}
	
	if (ai_tactic_debug.GetBool())
		DevMsg("[ALT_FIRE] NPC %s: IS specialist, can use alt-fire\n", pNPC->GetDebugName());
}

float CAI_TacticBehavior::CalculateAltFireChance()
{
	CAI_BaseNPC *pNPC = GetOuter();
	CBaseEntity *pEnemy = pNPC->GetEnemy();
	
	if (!pEnemy)
		return 0.0f;
	
	// Only specialist can use alt-fire
	if (!IsAltFireSpecialist())
		return 0.0f;
	
	// Alt-fire cooldown: 15 seconds between shots
	if (gpGlobals->curtime - m_flLastAltFireTime < 15.0f)
		return 0.0f;
	
	// Must have SMG1 weapon!
	CBaseCombatWeapon *pWeapon = pNPC->GetActiveWeapon();
	if (!pWeapon || !FClassnameIs(pWeapon, "weapon_smg1"))
		return 0.0f;  // No SMG1, no alt-fire
	
	float flChance = 0.0f;
	float flDistance = (pEnemy->GetAbsOrigin() - pNPC->GetAbsOrigin()).Length();
	float flHealth = (float)pNPC->GetHealth() / pNPC->GetMaxHealth();
	
	// Get current weapon ammo
	int iCurrentAmmo = pWeapon->Clip1();
	int iMaxAmmo = pWeapon->GetMaxClip1();
	
	// RARE base chance: 5-8% (very conservative, only specialist uses)
	flChance = 0.05f;
	
	// Distance bonus: 300-800 units optimal range
	if (flDistance > 300 && flDistance < 800)
	{
		flChance += 0.05f;  // +5% bonus in good range
	}
	else if (flDistance > 800)
	{
		flChance += 0.02f;  // +2% bonus at distance
	}
	else if (flDistance < 300)
	{
		flChance -= 0.05f;  // -5% penalty too close
	}
	
	// Health pressure: low health = slightly more desperate
	if (flHealth < 0.3f)
	{
		flChance += 0.08f;  // +8% when critical (but still rare)
	}
	else if (flHealth < 0.6f)
	{
		flChance += 0.03f;  // +3% when moderate damage
	}
	
	// Ammo conservation: if grenades already used, reduce chance
	if (iCurrentAmmo < (iMaxAmmo * 0.3f))
	{
		flChance -= 0.04f;  // -4% when ammo getting low
	}
	
	// Last survivor: more desperate with grenades
	if (m_tacticState.m_bIsLastSurvivor)
	{
		flChance += 0.08f;  // +8% when last survivor
	}
	
	// Clamp to valid range [0.0 - 0.3] (max 30% for specialist)
	flChance = MAX(0.0f, MIN(0.3f, flChance));
	
	if (ai_tactic_debug.GetBool())
		DevMsg("[ALT_FIRE] NPC %s: chance %.0f%% (dist: %.0f, health: %.0f%%, ammo: %d/%d, cooldown: %.1fs, specialist: yes)\n",
			pNPC->GetDebugName(), flChance * 100, flDistance, flHealth * 100, iCurrentAmmo, iMaxAmmo,
			MAX(0.0f, 15.0f - (gpGlobals->curtime - m_flLastAltFireTime)));
	
	// If chance triggers, record the time
	if (RandomFloat(0, 1.0f) < flChance)
	{
		m_flLastAltFireTime = gpGlobals->curtime;
		return flChance;
	}
	
	return 0.0f;
}

// ========================================
// ФРАГМЕНТИРУЮЩИЕ ГРАНАТЫ (ЗАБРАСЫВАНИЕ В УКРЫТИЯ)
// ========================================

bool CAI_TacticBehavior::CanThrowFragGrenade()
{
	CAI_BaseNPC *pNPC = GetOuter();
	
	// Cooldown: 2 сек между бросками
	if (gpGlobals->curtime - m_flLastFragThrowTime < 2.0f)
		return false;
	
	// Только если знаем укрытие игрока
	if (m_tacticState.m_vecPlayerCoverPos == vec3_origin)
		return false;
	
	// Расстояние от последнего известного укрытия игрока
	float flDistToCover = (m_tacticState.m_vecPlayerCoverPos - pNPC->GetAbsOrigin()).Length();
	
	// Проверка дистанции: не слишком близко (128) и не слишком далеко (1024)
	if (flDistToCover > 1024 || flDistToCover < 128)
		return false;
	
	// Проверка, есть ли враг
	if (!pNPC->GetEnemy())
		return false;
	
	// Получаем Combine NPC
	CNPC_Combine *pCombine = dynamic_cast<CNPC_Combine*>(pNPC);
	if (!pCombine)
		return false;
	
	// Проверка: есть ли свои в зоне поражения гранаты
	CAI_Squad *pSquad = pNPC->GetSquad();
	if (pSquad)
	{
		Vector vecTarget = m_tacticState.m_vecPlayerCoverPos;
		if (pSquad->SquadMemberInRange(vecTarget, 300))
		{
			// Есть свои рядом - не кидаем
			return false;
		}
	}
	
	// Проверка: не кидаем слишком близко к себе (256 units минимум)
	float flDistToSelf = (m_tacticState.m_vecPlayerCoverPos - pNPC->GetAbsOrigin()).Length();
	if (flDistToSelf < 256)
		return false;
	
	// Используем встроенную проверку Combine
	return pCombine->CanThrowGrenade(m_tacticState.m_vecPlayerCoverPos);
}

void CAI_TacticBehavior::ThrowFragGrenadeAtCover()
{
	CAI_BaseNPC *pNPC = GetOuter();
	if (!CanThrowFragGrenade())
		return;
	
	CNPC_Combine *pCombine = dynamic_cast<CNPC_Combine*>(pNPC);
	if (!pCombine)
		return;
	
	Vector vecTarget = m_tacticState.m_vecPlayerCoverPos + Vector(RandomInt(-50, 50), RandomInt(-50, 50), 0);
	
	// Используем встроенный механизм: создаём info_target и вызываем input
	CBaseEntity *pTarget = CBaseEntity::Create("info_target", vecTarget, vec3_angle);
	if (pTarget)
	{
		// Даём target уникальное имя
		char szTargetName[64];
		Q_snprintf(szTargetName, sizeof(szTargetName), "tactic_gren_target_%d_%d", pNPC->entindex(), RandomInt(1000, 9999));
		pTarget->SetName(MAKE_STRING(szTargetName));
		
		// Используем input function через dispatchoutput
		inputdata_t inputdata;
		inputdata.value.SetString(MAKE_STRING(szTargetName));
		pCombine->InputThrowGrenadeAtTarget(inputdata);
		
		// Удалим target через 2 секунды
		UTIL_Remove(pTarget);
	}
	
	m_flLastFragThrowTime = gpGlobals->curtime;
	
	if (ai_tactic_debug.GetBool())
		DevMsg("[FRAG] NPC %s: throwing frag at cover pos (%.0f %.0f %.0f), dist=%.0f\n",
			pNPC->GetDebugName(),
			vecTarget.x, vecTarget.y, vecTarget.z,
			(vecTarget - pNPC->GetAbsOrigin()).Length());
}

// ===== EMOTIONAL STATE MANAGEMENT (npc_metropolice only) =====

void CAI_TacticBehavior::UpdateEmotionalState( bool bAllyDied, bool bPlayerNear, float flHealthRatio )
{
	CAI_BaseNPC *pNPC = GetOuter();
	if ( !pNPC )
		return;
	
	// ONLY for npc_metropolice - combine have no emotions
	bool bIsMetroPolice = FClassnameIs( pNPC, "npc_metropolice" );
	if ( !bIsMetroPolice )
		return;  // Combine stay neutral/logical
	
	// Get actual health
	if ( flHealthRatio <= 0.0f )
	{
		flHealthRatio = (float)pNPC->GetHealth() / max(1, pNPC->GetMaxHealth());
	}
	
	// PANIC at critical health: much more aggressive fear
	if ( flHealthRatio < 0.1f )
		m_flFearLevel += 0.5f;  // Panic spike for metro at very low HP
	else
	{
		// Regular fear updates
		if ( bAllyDied )
			m_flFearLevel += 0.4f;
		
		if ( flHealthRatio < 0.25f )
			m_flFearLevel += 0.3f;  // Critical health
		else if ( flHealthRatio < 0.5f )
			m_flFearLevel += 0.15f;  // Low health
	}
	
	if ( bPlayerNear && flHealthRatio < 0.6f )
		m_flFearLevel += 0.2f;  // Player close + hurt
	
	// Increase confidence from health
	if ( flHealthRatio > 0.9f )
		m_flConfidenceLevel += 0.15f;
	else if ( flHealthRatio > 0.7f )
		m_flConfidenceLevel += 0.1f;
	
	// Confidence from squad size
	if ( pNPC->GetSquad() )
	{
		int iAliveCount = 0;
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pMember = pNPC->GetSquad()->GetFirstMember( &iter ); pMember; pMember = pNPC->GetSquad()->GetNextMember( &iter ) )
		{
			if ( pMember && pMember->IsAlive() )
				iAliveCount++;
		}
		
		if ( iAliveCount > 2 )
			m_flConfidenceLevel += 0.1f;  // Squad backup
	}
	
	// Decay toward neutral (0.5) - faster recovery
	// If NPC is retreating, faster decay (they feel safer)
	float flDecayRate = 0.95f;
	if ( m_tacticState.m_eCurrentGoal == TACTIC_GOAL_RETREAT )
		flDecayRate = 0.85f;  // Faster recovery during retreat
	
	m_flFearLevel *= flDecayRate;
	m_flConfidenceLevel = Lerp( 0.1f, m_flConfidenceLevel, 0.5f );  // Faster back to neutral
	
	// Clamp
	m_flFearLevel = clamp( m_flFearLevel, 0.0f, 1.0f );
	m_flConfidenceLevel = clamp( m_flConfidenceLevel, 0.0f, 1.0f );
	
	// Determine state
	if ( m_flFearLevel > 0.5f )
		m_eEmotionalState = EMOTION_FEAR;
	else if ( m_flConfidenceLevel > 0.6f )
		m_eEmotionalState = EMOTION_CONFIDENCE;
	else
		m_eEmotionalState = EMOTION_NEUTRAL;
	
	// Spread fear to squad members
	if ( m_flFearLevel > 0.6f && pNPC->GetSquad() )
	{
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pMember = pNPC->GetSquad()->GetFirstMember( &iter ); pMember; pMember = pNPC->GetSquad()->GetNextMember( &iter ) )
		{
			if ( !pMember || pMember == pNPC || !pMember->IsAlive() )
				continue;
			
			// Check if close enough to spread fear
			float flDist = pNPC->GetAbsOrigin().DistTo( pMember->GetAbsOrigin() );
			if ( flDist > 500.0f )  // 500 unit fear radius
				continue;
			
			CAI_TacticBehavior *pMemberTactic = dynamic_cast<CAI_TacticBehavior*>(pMember);
			if ( pMemberTactic )
			{
				// Transfer 30% of this NPC's fear
				float flTransferFear = m_flFearLevel * 0.3f;
				pMemberTactic->m_flFearLevel = max( pMemberTactic->m_flFearLevel, flTransferFear );
			}
		}
	}
	
	if ( ai_tactic_debug.GetBool() )
	{
		const char *emotionNames[] = { "NEUTRAL", "FEAR", "CONFIDENCE" };
		DevMsg( "[EMOTION] NPC %s: state=%s fear=%.2f conf=%.2f health=%.0f%%\n",
			pNPC->GetDebugName(), emotionNames[m_eEmotionalState], m_flFearLevel, m_flConfidenceLevel, flHealthRatio*100 );
	}
}

// Apply emotional state to tactical parameters
void CAI_TacticBehavior::ApplyEmotionalInfluence()
{
	// Alt-fire (underbarrel launcher) usage influenced by emotion
	float flAltFireChance = 20.0f;  // Base 20% alt-fire usage

	if ( m_eEmotionalState == EMOTION_FEAR )
	{
		// Scared: defensive, cautious, want cover
		m_flCoverDesirability = 90.0f;      // Want cover badly
		m_flFlankChance = 20.0f;            // Less aggressive flanking
		m_flRetreatThreshold = 0.5f;        // Retreat sooner
		flAltFireChance = 70.0f;        // Panic spray with launcher
		// Use cover more, suppress less
	}
	else if ( m_eEmotionalState == EMOTION_CONFIDENCE )
	{
		// Brave: aggressive, risky, offensive
		m_flCoverDesirability = 30.0f;      // Less need for cover
		m_flFlankChance = 85.0f;            // Aggressive flanking
		m_flRetreatThreshold = 0.2f;        // Rarely retreat
		flAltFireChance = 10.0f;        // Confident in regular fire
		// Push hard, suppress aggressively
	}
	else
	{
		// Neutral: balanced behavior (default tuning)
		m_flCoverDesirability = 70.0f;
		m_flFlankChance = 70.0f;
		m_flRetreatThreshold = 0.4f;
		flAltFireChance = 30.0f;        // Moderate launcher usage
	}

	// Store alt-fire preference
	m_flAltFireChance = flAltFireChance;
}

BEGIN_DATADESC( CAI_TacticBehavior )
	DEFINE_EMBEDDED( m_tacticState ),
	DEFINE_EMBEDDED( m_flNextBroadcastTime ),
	DEFINE_EMBEDDED( m_flNextGrenadeTime ),
	DEFINE_EMBEDDED( m_flNextReplanTime ),
	DEFINE_FIELD( m_flLastHealth, FIELD_FLOAT ),
END_DATADESC();

// ===== PROJECT BRUTALITY: VSCRIPT BINDINGS =====
#ifdef MAPBASE_VSCRIPT

void CAI_TacticBehavior::ScriptSetGoal( int goalType )
{
	if ( goalType < TACTIC_GOAL_NONE || goalType > TACTIC_GOAL_SELF_DESTRUCT )
		return;
	m_tacticState.m_eCurrentGoal = (ETacticGoal)goalType;
	m_tacticState.m_flGoalSetTime = gpGlobals->curtime;
}

int CAI_TacticBehavior::ScriptGetCurrentGoal()
{
	return (int)m_tacticState.m_eCurrentGoal;
}

void CAI_TacticBehavior::ScriptForceReplan()
{
	m_tacticState.m_flReplanTime = 0.0f;
	Replan();
}

void CAI_TacticBehavior::ScriptSetAggressionLevel( float level )
{
	level = clamp( level, 0.0f, 1.0f );
	// Map 0-1 to actual parameters
	m_flFlankChance        = level * 100.0f;
	m_flCoverDesirability  = ( 1.0f - level ) * 100.0f;
	m_flRetreatThreshold   = 0.5f - level * 0.3f;  // 0.5 at passive, 0.2 at max aggro
}

void CAI_TacticBehavior::ScriptSetFlankChance( float chance )
{
	m_flFlankChance = clamp( chance, 0.0f, 1.0f ) * 100.0f;
}

void CAI_TacticBehavior::ScriptSetCoverDesirability( float value )
{
	m_flCoverDesirability = clamp( value, 0.0f, 1.0f ) * 100.0f;
}

void CAI_TacticBehavior::ScriptSetRetreatThreshold( float health )
{
	m_flRetreatThreshold = clamp( health, 0.0f, 1.0f );
}

bool CAI_TacticBehavior::ScriptIsInCombat()
{
	return m_tacticState.m_bInCombat;
}

bool CAI_TacticBehavior::ScriptIsInCover()
{
	return IsInCover();
}

float CAI_TacticBehavior::ScriptGetHealthRatio()
{
	return m_tacticState.m_flHealthRatio;
}

int CAI_TacticBehavior::ScriptGetSquadMembersAlive()
{
	return m_tacticState.m_iSquadMembersAlive;
}

void CAI_TacticBehavior::ScriptSetRole( int role )
{
	if ( role < ROLE_SOLO || role > ROLE_EXPLOSIVES )
		return;
	m_currentRole = (ESquadRole)role;
	m_iAssignedRole = role;
}

int CAI_TacticBehavior::ScriptGetRole()
{
	return (int)m_currentRole;
}

void CAI_TacticBehavior::ScriptIssueSquadOrder( int order )
{
	if ( order < ORDER_NONE || order > ORDER_RETREAT )
		return;
	EmitSquadOrder( (ESquadOrder)order );
}

void CAI_TacticBehavior::ScriptSetEmotionalState( int emotion )
{
	if ( emotion < EMOTION_NEUTRAL || emotion > EMOTION_CONFIDENCE )
		return;
	m_eEmotionalState = (EEmotionalState)emotion;
	ApplyEmotionalInfluence();
}

int CAI_TacticBehavior::ScriptGetEmotionalState()
{
	return (int)m_eEmotionalState;
}

void CAI_TacticBehavior::ScriptSetFearLevel( float level )
{
	m_flFearLevel = clamp( level, 0.0f, 1.0f );
}

float CAI_TacticBehavior::ScriptGetFearLevel()
{
	return m_flFearLevel;
}

float CAI_TacticBehavior::ScriptDistanceToPlayer()
{
	return DistanceToPlayer();
}

bool CAI_TacticBehavior::ScriptHasLineOfFireToPlayer()
{
	return HasLineOfFireToPlayer();
}

bool CAI_TacticBehavior::ScriptIsPlayerInCover()
{
	return IsPlayerInCover();
}

void CAI_TacticBehavior::ScriptEnableSuppression( bool enable )
{
	if ( !enable )
	{
		StopSuppression();
	}
	else
	{
		CAI_BaseNPC *pNPC = GetOuter();
		if ( pNPC && pNPC->GetEnemy() )
			StartSuppression( pNPC->GetEnemy()->GetAbsOrigin(), 3.0f );
	}
}

void CAI_TacticBehavior::ScriptSetHighGroundPreference( bool prefer )
{
	m_bPreferHighGround = prefer;
}

void CAI_TacticBehavior::ScriptSetPredictiveAccuracy( int accuracy )
{
	m_predictiveFire.iPredictiveAccuracy = clamp( accuracy, 0, 100 );
}

#endif // MAPBASE_VSCRIPT