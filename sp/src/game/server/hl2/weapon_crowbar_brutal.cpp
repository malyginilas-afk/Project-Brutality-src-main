#include "cbase.h"
#include "weapon_brutal_base.h"

//=============================================================================
// Монтировка (улучшенная версия с усиленными ударами)
//=============================================================================

class CWeaponCrowbarBrutal : public CWeaponBrutalBase
{
	DECLARE_CLASS( CWeaponCrowbarBrutal, CWeaponBrutalBase );
	DECLARE_SERVERCLASS();

public:
	void PrimaryAttack() { /* TODO: Обычный удар */ }
	void SecondaryAttack() { /* TODO: Усиленный удар */ }
};

IMPLEMENT_SERVERCLASS_ST( CWeaponCrowbarBrutal, DT_WeaponCrowbarBrutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_crowbar_brutal, CWeaponCrowbarBrutal );
