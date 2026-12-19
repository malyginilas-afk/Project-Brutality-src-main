#include "cbase.h"
#include "c_weapon_brutal_base.h"

// memdbgon должен быть последним include-файлом в .cpp
#include "tier0/memdbgon.h"

class C_WeaponCrossboxBrutal : public C_WeaponBrutalBase
{
	DECLARE_CLASS(C_WeaponCrossboxBrutal, C_WeaponBrutalBase);
public:
	DECLARE_CLIENTCLASS();

	C_WeaponCrossboxBrutal() {}
};

IMPLEMENT_CLIENTCLASS_DT(C_WeaponCrossboxBrutal, DT_WeaponCrossboxBrutal, CWeaponCrossboxBrutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(weapon_crossbow_brutal, C_WeaponCrossboxBrutal);
PRECACHE_WEAPON_REGISTER(weapon_crossbow_brutal);
