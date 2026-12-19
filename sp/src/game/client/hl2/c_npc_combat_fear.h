#ifndef C_NPC_COMBAT_FEAR_H
#define C_NPC_COMBAT_FEAR_H

#ifdef _WIN32
#pragma once
#endif

#include "c_ai_basenpc.h"

//=============================================================================
// Project Brutality: Клиентская версия FEAR NPC
//=============================================================================

class C_NPC_CombatFEAR : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_CombatFEAR, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	C_NPC_CombatFEAR();
};

#endif // C_NPC_COMBAT_FEAR_H
