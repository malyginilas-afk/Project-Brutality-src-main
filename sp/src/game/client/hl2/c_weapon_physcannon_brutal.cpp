#include "cbase.h"
#include "c_weapon_brutal_base.h"

// memdbgon должен быть последним include-файлом в .cpp
#include "tier0/memdbgon.h"

class C_WeaponPhyscannonBrutal : public C_WeaponBrutalBase
{
	DECLARE_CLASS(C_WeaponPhyscannonBrutal, C_WeaponBrutalBase);
public:
	DECLARE_CLIENTCLASS();

	C_WeaponPhyscannonBrutal() {}
};

IMPLEMENT_CLIENTCLASS_DT(C_WeaponPhyscannonBrutal, DT_WeaponPhyscannonBrutal, CWeaponPhyscannonBrutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(weapon_physcannon_brutal, C_WeaponPhyscannonBrutal);
PRECACHE_WEAPON_REGISTER(weapon_physcannon_brutal);
