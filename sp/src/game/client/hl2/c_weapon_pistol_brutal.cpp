#include "cbase.h"
#include "c_weapon_brutal_base.h"

// memdbgon должен быть последним include-файлом в .cpp
#include "tier0/memdbgon.h"

class C_WeaponPistolBrutal : public C_WeaponBrutalBase
{
	DECLARE_CLASS(C_WeaponPistolBrutal, C_WeaponBrutalBase);
public:
	DECLARE_CLIENTCLASS();

	C_WeaponPistolBrutal() {}
};

IMPLEMENT_CLIENTCLASS_DT(C_WeaponPistolBrutal, DT_WeaponPistolBrutal, CWeaponPistolBrutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(weapon_pistol_brutal, C_WeaponPistolBrutal);
PRECACHE_WEAPON_REGISTER(weapon_pistol_brutal);
