#ifndef C_WEAPON_CROWBAR_BRUTAL_H
#define C_WEAPON_CROWBAR_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponCrowbarBrutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponCrowbarBrutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponCrowbarBrutal() {}
};

#endif // C_WEAPON_CROWBAR_BRUTAL_H
