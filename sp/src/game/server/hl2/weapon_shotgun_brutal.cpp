#include "cbase.h"
#include "weapon_brutal_base.h"

//=============================================================================
// Дробовик (улучшенная версия)
//=============================================================================

class CWeaponShotgunBrutal : public CWeaponBrutalBase
{
	DECLARE_CLASS( CWeaponShotgunBrutal, CWeaponBrutalBase );
	DECLARE_SERVERCLASS();

public:
	void PrimaryAttack() { /* TODO: Основной огонь */ }
	void SecondaryAttack() { /* TODO: Альтернативный режим */ }
};

IMPLEMENT_SERVERCLASS_ST( CWeaponShotgunBrutal, DT_WeaponShotgunBrutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_shotgun_brutal, CWeaponShotgunBrutal );
