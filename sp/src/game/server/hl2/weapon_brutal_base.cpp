#include "cbase.h"
#include "weapon_brutal_base.h"

// Макросы для регистрации сервер-класса
IMPLEMENT_SERVERCLASS_ST( CWeaponBrutalBase, DT_WeaponBrutalBase )
END_SEND_TABLE()

BEGIN_DATADESC( CWeaponBrutalBase )
	DEFINE_FIELD( m_bAimingDown, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iAltFireMode, FIELD_INTEGER ),
	DEFINE_FIELD( m_bCanSlowMotion, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flSlowMotionEnd, FIELD_TIME ),
	DEFINE_FIELD( m_bFriendlyFire, FIELD_BOOLEAN ),
END_DATADESC()

CWeaponBrutalBase::CWeaponBrutalBase()
{
	m_bAimingDown = false;
	m_iAltFireMode = 0;
	m_bCanSlowMotion = true;
	m_flSlowMotionEnd = 0.0f;
	m_bFriendlyFire = false;
}

void CWeaponBrutalBase::ActivateSlowMotion( float flDuration, float flTimescale )
{
	// TODO: Реализация замедления времени (FEAR-подобный эффект)
	m_flSlowMotionEnd = gpGlobals->curtime + flDuration;
}
