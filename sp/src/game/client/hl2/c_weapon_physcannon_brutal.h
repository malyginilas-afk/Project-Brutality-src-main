#ifndef C_WEAPON_PHYSCANNON_BRUTAL_H
#define C_WEAPON_PHYSCANNON_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponPhyscannonBrutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponPhyscannonBrutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponPhyscannonBrutal() {}
};

#endif // C_WEAPON_PHYSCANNON_BRUTAL_H
