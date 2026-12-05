#include "cbase.h"
#include "c_weapon_brutal_base.h"

// memdbgon должен быть последним include-файлом в .cpp
#include "tier0/memdbgon.h"

class C_WeaponCrowbarBrutal : public C_WeaponBrutalBase
{
	DECLARE_CLASS(C_WeaponCrowbarBrutal, C_WeaponBrutalBase);
public:
	DECLARE_CLIENTCLASS();

	C_WeaponCrowbarBrutal() {}
};

IMPLEMENT_CLIENTCLASS_DT(C_WeaponCrowbarBrutal, DT_WeaponCrowbarBrutal, CWeaponCrowbarBrutal)
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS(weapon_crowbar_brutal, C_WeaponCrowbarBrutal);
PRECACHE_WEAPON_REGISTER(weapon_crowbar_brutal);
