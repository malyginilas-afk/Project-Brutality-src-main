#ifndef C_WEAPON_BRUTAL_BASE_H
#define C_WEAPON_BRUTAL_BASE_H

#ifdef _WIN32
#pragma once
#endif

#include "c_basehlcombatweapon.h"

//=============================================================================
// Project Brutality: Клиентская версия базового оружия
//=============================================================================

class C_WeaponBrutalBase : public C_BaseHLCombatWeapon
{
public:
	DECLARE_CLASS( C_WeaponBrutalBase, C_BaseHLCombatWeapon );
	DECLARE_CLIENTCLASS();

	C_WeaponBrutalBase();
};

#endif // C_WEAPON_BRUTAL_BASE_H
