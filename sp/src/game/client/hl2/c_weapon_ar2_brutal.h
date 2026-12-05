#ifndef C_WEAPON_AR2_BRUTAL_H
#define C_WEAPON_AR2_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponAR2Brutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponAR2Brutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponAR2Brutal() {}
};

#endif // C_WEAPON_AR2_BRUTAL_H
