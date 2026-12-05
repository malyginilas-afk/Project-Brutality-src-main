#include "cbase.h"
#include "weapon_brutal_base.h"

//=============================================================================
// Пистолет (улучшенная версия)
//=============================================================================

class CWeaponPistolBrutal : public CWeaponBrutalBase
{
	DECLARE_CLASS( CWeaponPistolBrutal, CWeaponBrutalBase );
	DECLARE_SERVERCLASS();

public:
	void PrimaryAttack() { /* TODO */ }
	void SecondaryAttack() { /* TODO */ }
};

IMPLEMENT_SERVERCLASS_ST( CWeaponPistolBrutal, DT_WeaponPistolBrutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_pistol_brutal, CWeaponPistolBrutal );
