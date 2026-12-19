//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: F.E.A.R.-inspired squad communication behaviors.
//          Info exchange, requests for reinforcement, wounded-npc interactions.
//=============================================================================//

#ifndef AI_BEHAVIOR_COMM_H
#define AI_BEHAVIOR_COMM_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"
#include "ai_hint.h"
#include "ai_squad.h"
#include "ai_condition.h"
#include "tier1/utlmap.h"
#include "tier1/utlstring.h"
#include "networkvar.h"

// Concepts for squad communication
#define TLK_SQUAD_SPOT_PLAYER		"Squad:PlayerSpotted"
#define TLK_SQUAD_SEEK_REINFORCE	"Squad:SeekReinforce"
#define TLK_SQUAD_WOUNDED_HELP		"Squad:WoundedHelp"
#define TLK_SQUAD_GIVE_WAY			"Squad:GiveWay"
#define TLK_SQUAD_OUT_OF_AMMO		"Squad:OutOfAmmo"

//-----------------------------------------------------------------------------
// Squad communication concepts - info exchange about player position, etc.
// These messages are spoken/broadcast when certain conditions are met.
//-----------------------------------------------------------------------------
struct SquadCommConcept_t
{
	const char *pszConcept;		// broadcast concept name
	float flConceptDuration;	// how long this info stays valid (seconds)
	
	SquadCommConcept_t() : pszConcept(NULL), flConceptDuration(5.0f) {}
};

//-----------------------------------------------------------------------------
// Squad chatter/broadcast system
//-----------------------------------------------------------------------------
class CAI_CommBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_CommBehavior, CAI_SimpleBehavior );

public:
	CAI_CommBehavior( CAI_BaseNPC *pOuter = NULL );

	virtual const char *GetName() { return "Comm"; }

	// Called when NPC spots player - broadcasts to squad
	void BroadcastSpotPlayer( Vector vecPlayerPos, Vector vecPlayerEyePos );
	
	// Called when NPC takes damage - may request help
	void BroadcastDamageTaken( CBaseEntity *pAttacker, float flDamageTaken );
	
	// Called when an ally is wounded - may offer help
	void BroadcastAllyWounded( CBaseCombatCharacter *pWoundedAlly, CBaseEntity *pAttacker );
	
	// Called when last survivor - requests backup
	void BroadcastLastSolicitReinforce( void );

	// Concept duration tracking (so messages don't flood)
	bool HasRecentConcept( const char *pszConcept );
	void RecordConceptSeen( const char *pszConcept );

protected:
	// Concept registry - broadcasts on these conditions
	CUtlVector<SquadCommConcept_t>	m_Concepts;
	CSimpleSimTimer						m_flNextBroadcastTime;
	CUtlMap< CUtlString, float >		m_flConceptLastSeen;		// per-concept timestamps

	DECLARE_DATADESC();
};

//-----------------------------------------------------------------------------
// F.E.A.R. style squad communication - concepts, messages, squad interactions
//-----------------------------------------------------------------------------
// When an NPC spots the player, it broadcasts "Squad:PlayerSpotted" with location info.
// Squadmates who hear this concept update their tactical state and reposition.
// When an NPC is wounded, it broadcasts "Squad:WoundedHelp" - nearby allies may:
//   - Move to assist
//   - Provide covering fire while wounded NPC retreats
//   - Request medic if system supports it
//
// When the last survivor of a squad is alive and player is pressing,
// it broadcasts "Squad:SeekReinforce" - a conceptual request that could trigger
// squad respawn/reinforcement logic in the map/mod.
//
// Squad members can acknowledge receipt of concepts via condition updates:
//   COND_SQUAD_SPOT_PLAYER, COND_SQUAD_WOUNDED, COND_SQUAD_SEEK_REINFORCE, etc.
#endif // AI_BEHAVIOR_COMM_H