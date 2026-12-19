#ifndef C_WEAPON_SHOTGUN_BRUTAL_H
#define C_WEAPON_SHOTGUN_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponShotgunBrutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponShotgunBrutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponShotgunBrutal() {}
};

#endif // C_WEAPON_SHOTGUN_BRUTAL_H
