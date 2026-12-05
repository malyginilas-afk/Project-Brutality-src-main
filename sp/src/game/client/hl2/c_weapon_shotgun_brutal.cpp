#include "cbase.h"
#include "c_weapon_brutal_base.h"

// memdbgon должен быть последним include-файлом в .cpp
#include "tier0/memdbgon.h"

class C_WeaponShotgunBrutal : public C_WeaponBrutalBase
{
	DECLARE_CLASS(C_WeaponShotgunBrutal, C_WeaponBrutalBase);
public:
	DECLARE_CLIENTCLASS();

	C_WeaponShotgunBrutal() {}
};

IMPLEMENT_CLIENTCLASS_DT(C_WeaponShotgunBrutal, DT_WeaponShotgunBrutal, CWeaponShotgunBrutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(weapon_shotgun_brutal, C_WeaponShotgunBrutal);
PRECACHE_WEAPON_REGISTER(weapon_shotgun_brutal);
