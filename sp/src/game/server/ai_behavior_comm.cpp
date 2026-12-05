//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: F.E.A.R.-inspired squad communication behaviors (implementation).
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_comm.h"
#include "ai_basenpc.h"
#include "ai_squad.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar ai_comm_debug( "ai_comm_debug", "0", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// CAI_CommBehavior
//-----------------------------------------------------------------------------

CAI_CommBehavior::CAI_CommBehavior( CAI_BaseNPC *pOuter ) : BaseClass( pOuter )
{
}

void CAI_CommBehavior::BroadcastSpotPlayer( Vector vecPlayerPos, Vector vecPlayerEyePos )
{
	if ( m_flNextBroadcastTime.Expired() )
	{
		// Squad communication via sentence dispatch is handled by NPC-specific code
		m_flNextBroadcastTime.Set( 3.0f );
		RecordConceptSeen( TLK_SQUAD_SPOT_PLAYER );
	}
}

void CAI_CommBehavior::BroadcastDamageTaken( CBaseEntity *pAttacker, float flDamageTaken )
{
	if ( m_flNextBroadcastTime.Expired() )
	{
		m_flNextBroadcastTime.Set( 2.0f );
		RecordConceptSeen( TLK_SQUAD_WOUNDED_HELP );
	}
}

void CAI_CommBehavior::BroadcastAllyWounded( CBaseCombatCharacter *pWoundedAlly, CBaseEntity *pAttacker )
{
	if ( m_flNextBroadcastTime.Expired() )
	{
		m_flNextBroadcastTime.Set( 2.0f );
		RecordConceptSeen( TLK_SQUAD_WOUNDED_HELP );
	}
}

void CAI_CommBehavior::BroadcastLastSolicitReinforce( void )
{
	if ( m_flNextBroadcastTime.Expired() )
	{
		m_flNextBroadcastTime.Set( 5.0f );
		RecordConceptSeen( TLK_SQUAD_SEEK_REINFORCE );
	}
}

bool CAI_CommBehavior::HasRecentConcept( const char *pszConcept )
{
	CUtlString key( pszConcept );
	CUtlMap< CUtlString, float >::IndexType_t idx = m_flConceptLastSeen.Find( key );
	if ( idx == m_flConceptLastSeen.InvalidIndex() )
		return false;

	float flLast = m_flConceptLastSeen.Element( idx );
	return ( gpGlobals->curtime - flLast < 5.0f );
}

void CAI_CommBehavior::RecordConceptSeen( const char *pszConcept )
{
	if ( pszConcept )
	{
		CUtlString key( pszConcept );
		CUtlMap< CUtlString, float >::IndexType_t idx = m_flConceptLastSeen.Find( key );
		if ( idx != m_flConceptLastSeen.InvalidIndex() )
		{
			m_flConceptLastSeen.Element( idx ) = gpGlobals->curtime;
		}
		else
		{
			m_flConceptLastSeen.Insert( key, gpGlobals->curtime );
		}
	}
}
