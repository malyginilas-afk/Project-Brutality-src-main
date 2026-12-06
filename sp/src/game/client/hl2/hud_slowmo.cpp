//========= PROJECT BRUTALITY ============//
//
// Purpose: Displays slow motion charge on HUD
//
//=============================================================================//
#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "c_basehlplayer.h"
#include "cdll_util.h"

#include <vgui/ISurface.h>
#include <vgui/IScheme.h>
#include <vgui/ILocalize.h>
#include <vgui_controls/Panel.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Shows slow motion charge bar in lower center of screen
//-----------------------------------------------------------------------------
class CHudSlowMo : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudSlowMo, vgui::Panel );

public:
	CHudSlowMo( const char *pElementName );
	void Init( void );
	void Reset( void );
	void VidInit( void );
	virtual void Paint( void );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	bool ShouldDraw( void );

private:
	CPanelAnimationVar( Color, m_ChargeColor, "ChargeColor", "255 220 0 220" );
	CPanelAnimationVar( Color, m_ChargeBgColor, "ChargeBgColor", "0 0 0 160" );
	CPanelAnimationVar( Color, m_ChargeEmptyColor, "ChargeEmptyColor", "80 80 80 100" );
	CPanelAnimationVar( Color, m_ActiveColor, "ActiveColor", "255 128 0 240" );
	
	CPanelAnimationVar( vgui::HFont, m_hTextFont, "TextFont", "HudNumbersSmall" );

	float m_flLastCharge;
};

DECLARE_HUDELEMENT( CHudSlowMo );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CHudSlowMo::CHudSlowMo( const char *pElementName ) : 
	CHudElement( pElementName ), BaseClass( NULL, "HudSlowMo" )
{
	vgui::Panel *pParent = g_pClientMode->GetViewport();
	SetParent( pParent );
	
	SetHiddenBits( HIDEHUD_PLAYERDEAD );
	
	m_flLastCharge = -1.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudSlowMo::Init( void )
{
	Reset();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudSlowMo::Reset( void )
{
	m_flLastCharge = -1.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudSlowMo::VidInit( void )
{
	Reset();

	// Занять весь экран — рисуем сами в Paint() по абсолютным координатам
	int screenWide, screenTall;
	GetHudSize( screenWide, screenTall );
	SetBounds( 0, 0, screenWide, screenTall );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudSlowMo::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	
	SetPaintBackgroundEnabled( false );
	SetPaintBorderEnabled( false );
}

//-----------------------------------------------------------------------------
// Purpose: Only draw when charge < max or slowmo is active, and suit equipped
//-----------------------------------------------------------------------------
bool CHudSlowMo::ShouldDraw( void )
{
	C_BaseHLPlayer *pPlayer = (C_BaseHLPlayer *)C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return false;
	
	// Don't show if no suit
	if ( !pPlayer->IsSuitEquipped() )
		return false;
	
	float flCharge = pPlayer->GetSlowMotionCharge();
	bool bActive = pPlayer->IsSlowMotionActive();
	
	// Show if charge not full or slowmo active
	ConVarRef pb_slowmo_charge_max( "pb_slowmo_charge_max" );
	float flMaxCharge = pb_slowmo_charge_max.IsValid() ? pb_slowmo_charge_max.GetFloat() : 5.0f;
	
	bool bNeedsDraw = ( flCharge < flMaxCharge - 0.05f ) || bActive;
	
	return ( bNeedsDraw && CHudElement::ShouldDraw() );
}

//-----------------------------------------------------------------------------
// Purpose: Draw the charge bar
//-----------------------------------------------------------------------------
void CHudSlowMo::Paint( void )
{
	C_BaseHLPlayer *pPlayer = (C_BaseHLPlayer *)C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;
	
	float flCharge = pPlayer->GetSlowMotionCharge();
	bool bActive = pPlayer->IsSlowMotionActive();
	
	ConVarRef pb_slowmo_charge_max( "pb_slowmo_charge_max" );
	float flMaxCharge = pb_slowmo_charge_max.IsValid() ? pb_slowmo_charge_max.GetFloat() : 5.0f;
	
	int screenWide, screenTall;
	GetHudSize( screenWide, screenTall );
	
	int barWidth = XRES(120);
	int barHeight = YRES(6);
	int barX = ( screenWide - barWidth ) / 2;
	int barY = screenTall - YRES(45);
	
	// Draw background
	vgui::surface()->DrawSetColor( m_ChargeBgColor );
	vgui::surface()->DrawFilledRect( barX - 2, barY - 2, barX + barWidth + 2, barY + barHeight + 2 );
	
	// Draw empty bar
	vgui::surface()->DrawSetColor( m_ChargeEmptyColor );
	vgui::surface()->DrawFilledRect( barX, barY, barX + barWidth, barY + barHeight );
	
	// Draw charge bar
	float flFraction = clamp( flCharge / flMaxCharge, 0.0f, 1.0f );
	int chargeWidth = (int)( barWidth * flFraction );
	
	Color drawColor = bActive ? m_ActiveColor : m_ChargeColor;
	vgui::surface()->DrawSetColor( drawColor );
	vgui::surface()->DrawFilledRect( barX, barY, barX + chargeWidth, barY + barHeight );
}
