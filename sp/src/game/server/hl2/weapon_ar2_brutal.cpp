#include "cbase.h"
#include "weapon_ar2_brutal.h"
#include "player.h"
#include "basecombatcharacter.h"
#include "ai_basenpc.h"
#include "in_buttons.h"
#include "gamerules.h"
#include "gamestats.h"
#include "soundent.h"

// memdbgon должен быть последним include-файлом
#include "tier0/memdbgon.h"

//=============================================================================
// Datadesc для сохранения/загрузки
//=============================================================================
BEGIN_DATADESC( CWeaponAR2Brutal )
	DEFINE_FIELD( m_iCurrentFireMode, FIELD_INTEGER ),
	DEFINE_FIELD( m_iShotsInBurst, FIELD_INTEGER ),
	DEFINE_FIELD( m_flLastFireTime, FIELD_TIME ),
END_DATADESC()

//=============================================================================
// ServerClass
//=============================================================================
IMPLEMENT_SERVERCLASS_ST( CWeaponAR2Brutal, DT_WeaponAR2Brutal )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( weapon_ar2_brutal, CWeaponAR2Brutal );
PRECACHE_WEAPON_REGISTER( weapon_ar2_brutal );

//=============================================================================
// Конструктор
//=============================================================================
CWeaponAR2Brutal::CWeaponAR2Brutal()
{
	m_iCurrentFireMode = AR2_FIREMODE_FULLAUTO;
	m_iShotsInBurst = 0;
	m_flLastFireTime = 0.0f;
}

//=============================================================================
// PrimaryAttack - стрельба в зависимости от режима
//=============================================================================
void CWeaponAR2Brutal::PrimaryAttack()
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	
	if ( !pPlayer )
		return;

	// Проверка на воду
	if ( pPlayer->GetWaterLevel() == 3 )
	{
		SendWeaponAnim( ACT_VM_DRYFIRE );
		WeaponSound( EMPTY );
		m_flNextPrimaryAttack = gpGlobals->curtime + 0.5f;
		return;
	}

	// Проверка боеприпасов
	if ( (UsesClipsForAmmo1() && m_iClip1 == 0) || (!UsesClipsForAmmo1() && !pPlayer->GetAmmoCount(m_iPrimaryAmmoType)) )
	{
		return;
	}

	switch ( m_iCurrentFireMode )
	{
		case AR2_FIREMODE_FULLAUTO:
			FireFullAuto( pPlayer );
			break;

		case AR2_FIREMODE_BURST:
			FireBurst( pPlayer );
			break;

		case AR2_FIREMODE_SEMI:
			FireSemi( pPlayer );
			break;
	}
}

//=============================================================================
// FireFullAuto - режим полного автомата (стандартная стрельба)
//=============================================================================
void CWeaponAR2Brutal::FireFullAuto( CBasePlayer *pPlayer )
{
	// Стандартная машинная стрельба, берём из базового класса логику
	m_nShotsFired++;

	pPlayer->DoMuzzleFlash();

	int iBulletsToFire = 0;
	float fireRate = GetFireRate();

	while ( m_flNextPrimaryAttack <= gpGlobals->curtime )
	{
		WeaponSound( SINGLE, m_flNextPrimaryAttack );
		m_flNextPrimaryAttack = m_flNextPrimaryAttack + fireRate;
		iBulletsToFire++;
	}

	if ( UsesClipsForAmmo1() )
	{
		if ( iBulletsToFire > m_iClip1 )
			iBulletsToFire = m_iClip1;
		m_iClip1 -= iBulletsToFire;
	}
	else
	{
		pPlayer->RemoveAmmo( iBulletsToFire, m_iPrimaryAmmoType );
	}

	m_iPrimaryAttacks++;
	gamestats->Event_WeaponFired( pPlayer, true, GetClassname() );

	FireBulletsInfo_t info;
	info.m_iShots = iBulletsToFire;
	info.m_vecSrc = pPlayer->Weapon_ShootPosition();
	info.m_vecDirShooting = pPlayer->GetAutoaimVector( AUTOAIM_SCALE_DEFAULT );
	info.m_vecSpread = pPlayer->GetAttackSpread( this );
	info.m_flDistance = MAX_TRACE_LENGTH;
	info.m_iAmmoType = m_iPrimaryAmmoType;
	info.m_iTracerFreq = 2;
	FireBullets( info );

	AddViewKick();

	CSoundEnt::InsertSound( SOUND_COMBAT, GetAbsOrigin(), SOUNDENT_VOLUME_MACHINEGUN, 0.2, pPlayer );

	SendWeaponAnim( ACT_VM_PRIMARYATTACK );
	pPlayer->SetAnimation( PLAYER_ATTACK1 );
	pPlayer->SetMuzzleFlashTime( gpGlobals->curtime + 0.5f );
}

//=============================================================================
// FireBurst - режим очередей (3 выстрела за нажим)
//=============================================================================
void CWeaponAR2Brutal::FireBurst( CBasePlayer *pPlayer )
{
	// Если это новый нажим (выстрелы закончились)
	if ( m_iShotsInBurst == 0 )
	{
		m_flLastFireTime = gpGlobals->curtime;
	}

	// Стреляем максимум 3 раза с интервалом в GetFireRate()
	if ( m_iShotsInBurst < 3 && gpGlobals->curtime >= m_flLastFireTime + (GetFireRate() * m_iShotsInBurst) )
	{
		// Проверка боеприпасов перед каждым выстрелом
		if ( UsesClipsForAmmo1() && m_iClip1 <= 0 )
			return;
		if ( !UsesClipsForAmmo1() && pPlayer->GetAmmoCount(m_iPrimaryAmmoType) <= 0 )
			return;

		m_nShotsFired++;
		pPlayer->DoMuzzleFlash();

		// Один выстрел
		FireBulletsInfo_t info;
		info.m_iShots = 1;
		info.m_vecSrc = pPlayer->Weapon_ShootPosition();
		info.m_vecDirShooting = pPlayer->GetAutoaimVector( AUTOAIM_SCALE_DEFAULT );
		info.m_vecSpread = pPlayer->GetAttackSpread( this );
		info.m_flDistance = MAX_TRACE_LENGTH;
		info.m_iAmmoType = m_iPrimaryAmmoType;
		info.m_iTracerFreq = 2;
		FireBullets( info );

		if ( UsesClipsForAmmo1() )
		{
			m_iClip1--;
		}
		else
		{
			pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
		}

		m_iShotsInBurst++;
		AddViewKick();
		WeaponSound( SINGLE );
		SendWeaponAnim( ACT_VM_PRIMARYATTACK );
		pPlayer->SetAnimation( PLAYER_ATTACK1 );
		pPlayer->SetMuzzleFlashTime( gpGlobals->curtime + 0.5f );

		// Следующий выстрел не раньше чем через GetFireRate()
		m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	}
	else if ( m_iShotsInBurst >= 3 )
	{
		// Очередь закончилась, устанавливаем задержку перед следующей очередью
		m_iShotsInBurst = 0;
		m_flNextPrimaryAttack = gpGlobals->curtime + 0.5f;
	}
}

//=============================================================================
// FireSemi - режим одиночных выстрелов
//=============================================================================
void CWeaponAR2Brutal::FireSemi( CBasePlayer *pPlayer )
{
	// Один выстрел в нажим кнопки
	if ( gpGlobals->curtime < m_flNextPrimaryAttack )
		return;

	m_nShotsFired++;
	pPlayer->DoMuzzleFlash();

	FireBulletsInfo_t info;
	info.m_iShots = 1;
	info.m_vecSrc = pPlayer->Weapon_ShootPosition();
	info.m_vecDirShooting = pPlayer->GetAutoaimVector( AUTOAIM_SCALE_DEFAULT );
	info.m_vecSpread = pPlayer->GetAttackSpread( this );
	info.m_flDistance = MAX_TRACE_LENGTH;
	info.m_iAmmoType = m_iPrimaryAmmoType;
	info.m_iTracerFreq = 1;
	FireBullets( info );

	if ( UsesClipsForAmmo1() )
	{
		m_iClip1--;
	}
	else
	{
		pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
	}

	m_iPrimaryAttacks++;
	gamestats->Event_WeaponFired( pPlayer, true, GetClassname() );

	AddViewKick();
	WeaponSound( SINGLE );
	SendWeaponAnim( ACT_VM_PRIMARYATTACK );
	pPlayer->SetAnimation( PLAYER_ATTACK1 );
	pPlayer->SetMuzzleFlashTime( gpGlobals->curtime + 0.5f );

	// Задержка между одиночными выстрелами (немного дольше чем в полном автомате)
	m_flNextPrimaryAttack = gpGlobals->curtime + 0.15f;
}

//=============================================================================
// SecondaryAttack - заряд гранаты AR2 (как в оригинальной версии)
// Переключение режимов теперь на MOUSE3 через команду +cyclefire
//=============================================================================
void CWeaponAR2Brutal::SecondaryAttack()
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	
	if ( !pPlayer )
		return;

	// TODO: Реализовать заряд гранаты как в оригинальной AR2
	SendWeaponAnim( ACT_VM_FIDGET );
	WeaponSound( SPECIAL1 );
	
	m_flNextSecondaryAttack = gpGlobals->curtime + 0.5f;
}

//=============================================================================
// CycleFireMode - цикличное переключение режимов
//=============================================================================
void CWeaponAR2Brutal::CycleFireMode()
{
	m_iCurrentFireMode++;
	
	if ( m_iCurrentFireMode > AR2_FIREMODE_SEMI )
	{
		m_iCurrentFireMode = AR2_FIREMODE_FULLAUTO;
	}

	m_iShotsInBurst = 0;
	
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( pPlayer )
	{
		const char *pszMode = "";
		switch ( m_iCurrentFireMode )
		{
			case AR2_FIREMODE_FULLAUTO:
				pszMode = "Full Auto";
				break;
			case AR2_FIREMODE_BURST:
				pszMode = "Burst (3x)";
				break;
			case AR2_FIREMODE_SEMI:
				pszMode = "Semi-Auto";
				break;
		}
		
		ClientPrint( pPlayer, HUD_PRINTCENTER, UTIL_VarArgs( "Fire Mode: %s\n", pszMode ) );
	}
}

//=============================================================================
// ItemPostFrame - проверка состояния в каждом кадре
//=============================================================================
void CWeaponAR2Brutal::ItemPostFrame()
{
	BaseClass::ItemPostFrame();
	
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( pPlayer && m_iCurrentFireMode == AR2_FIREMODE_BURST )
	{
		// Если отпустили кнопку в режиме BURST, сбрасываем счётчик
		if ( !(pPlayer->m_nButtons & IN_ATTACK) )
		{
			if ( m_iShotsInBurst > 0 )
			{
				m_iShotsInBurst = 0;
				m_flNextPrimaryAttack = gpGlobals->curtime + 0.5f;
			}
		}
	}
}
