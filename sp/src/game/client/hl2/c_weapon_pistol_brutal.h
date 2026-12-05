#ifndef C_WEAPON_PISTOL_BRUTAL_H
#define C_WEAPON_PISTOL_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponPistolBrutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponPistolBrutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponPistolBrutal() {}
};

#endif // C_WEAPON_PISTOL_BRUTAL_H
