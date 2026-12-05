#include "cbase.h"
#include "c_weapon_brutal_base.h"

// memdbgon должен быть последним include-файлом в .cpp
#include "tier0/memdbgon.h"

class C_WeaponSMG1Brutal : public C_WeaponBrutalBase
{
	DECLARE_CLASS(C_WeaponSMG1Brutal, C_WeaponBrutalBase);
public:
	DECLARE_CLIENTCLASS();

	C_WeaponSMG1Brutal() {}
};

IMPLEMENT_CLIENTCLASS_DT(C_WeaponSMG1Brutal, DT_WeaponSMG1Brutal, CWeaponSMG1Brutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(weapon_smg1_brutal, C_WeaponSMG1Brutal);
PRECACHE_WEAPON_REGISTER(weapon_smg1_brutal);
