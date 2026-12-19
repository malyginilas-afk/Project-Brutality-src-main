//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Project Brutality - FEAR-based NPC client implementation
//
//=============================================================================//
#include "cbase.h"
#include "c_npc_combat_fear.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Expose to match the server
IMPLEMENT_CLIENTCLASS_DT(C_NPC_CombatFEAR, DT_NPC_CombatFEAR, CNPC_CombatFEAR)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(npc_combat_fear, C_NPC_CombatFEAR);

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_NPC_CombatFEAR::C_NPC_CombatFEAR()
{
}
