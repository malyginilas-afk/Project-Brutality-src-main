#ifndef C_WEAPON_CROSSBOW_BRUTAL_H
#define C_WEAPON_CROSSBOW_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponCrossboxBrutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponCrossboxBrutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponCrossboxBrutal() {}
};

#endif // C_WEAPON_CROSSBOW_BRUTAL_H
