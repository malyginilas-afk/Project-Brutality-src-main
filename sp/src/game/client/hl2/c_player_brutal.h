#ifndef C_PLAYER_BRUTAL_H
#define C_PLAYER_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_basehlplayer.h"

//=============================================================================
// Project Brutality: Клиентская версия расширенного игрока
//=============================================================================

class C_PlayerBrutal : public C_BaseHLPlayer
{
public:
	DECLARE_CLASS( C_PlayerBrutal, C_BaseHLPlayer );
	DECLARE_CLIENTCLASS();

	C_PlayerBrutal();
};

#endif // C_PLAYER_BRUTAL_H
