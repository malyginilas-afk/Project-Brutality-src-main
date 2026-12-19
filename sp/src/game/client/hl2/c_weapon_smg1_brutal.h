#ifndef C_WEAPON_SMG1_BRUTAL_H
#define C_WEAPON_SMG1_BRUTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_weapon_brutal_base.h"

class C_WeaponSMG1Brutal : public C_WeaponBrutalBase
{
public:
	DECLARE_CLASS( C_WeaponSMG1Brutal, C_WeaponBrutalBase );
	DECLARE_CLIENTCLASS();

	C_WeaponSMG1Brutal() {}
};

#endif // C_WEAPON_SMG1_BRUTAL_H
