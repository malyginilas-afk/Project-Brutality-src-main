//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Project Brutality - Extended player client implementation
//
//=============================================================================//
#include "cbase.h"
#include "c_player_brutal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT(C_PlayerBrutal, DT_PlayerBrutal, CPlayerBrutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(player, C_PlayerBrutal);

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
C_PlayerBrutal::C_PlayerBrutal()
{
}
