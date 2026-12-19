#include "cbase.h"
#include "weapon_brutal_base.h"

//=============================================================================
// SMG1 (улучшенная версия с режимами стрельбы)
//=============================================================================

class CWeaponSMG1Brutal : public CWeaponBrutalBase
{
	DECLARE_CLASS( CWeaponSMG1Brutal, CWeaponBrutalBase );
	DECLARE_SERVERCLASS();

public:
	void PrimaryAttack() { /* TODO: Одиночный и очередной огонь */ }
	void SecondaryAttack() { /* TODO: Альтернативный режим */ }
};

IMPLEMENT_SERVERCLASS_ST( CWeaponSMG1Brutal, DT_WeaponSMG1Brutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_smg1_brutal, CWeaponSMG1Brutal );
