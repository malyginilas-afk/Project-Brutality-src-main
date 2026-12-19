#include "cbase.h"
#include "weapon_brutal_base.h"

//=============================================================================
// Гравиган (не поддерживает акимбо, оригинальная функциональность)
//=============================================================================

class CWeaponPhyscannonBrutal : public CWeaponBrutalBase
{
	DECLARE_CLASS( CWeaponPhyscannonBrutal, CWeaponBrutalBase );
	DECLARE_SERVERCLASS();

public:
	void PrimaryAttack() { /* TODO: Захват объектов */ }
	void SecondaryAttack() { /* TODO: Отпускание */ }
};

IMPLEMENT_SERVERCLASS_ST( CWeaponPhyscannonBrutal, DT_WeaponPhyscannonBrutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_physcannon_brutal, CWeaponPhyscannonBrutal );
