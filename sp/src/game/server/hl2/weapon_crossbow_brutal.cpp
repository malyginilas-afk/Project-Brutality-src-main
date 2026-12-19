#include "cbase.h"
#include "weapon_brutal_base.h"

//=============================================================================
// Арбалет (улучшенная версия с взрывными болтами)
//=============================================================================

class CWeaponCrossboxBrutal : public CWeaponBrutalBase
{
	DECLARE_CLASS( CWeaponCrossboxBrutal, CWeaponBrutalBase );
	DECLARE_SERVERCLASS();

public:
	void PrimaryAttack() { /* TODO: Обычные болты */ }
	void SecondaryAttack() { /* TODO: Взрывные болты */ }
};

IMPLEMENT_SERVERCLASS_ST( CWeaponCrossboxBrutal, DT_WeaponCrossboxBrutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_crossbow_brutal, CWeaponCrossboxBrutal );
