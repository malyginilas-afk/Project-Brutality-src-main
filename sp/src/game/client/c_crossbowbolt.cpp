//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side Crossbow Bolt
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// C_CrossbowBolt - Client-side crossbow bolt
//=============================================================================

class C_CrossbowBolt : public C_BaseCombatCharacter
{
public:
	DECLARE_CLASS( C_CrossbowBolt, C_BaseCombatCharacter );
	DECLARE_CLIENTCLASS();

	C_CrossbowBolt();
};

IMPLEMENT_CLIENTCLASS_DT( C_CrossbowBolt, DT_CrossbowBolt, CCrossbowBolt )
END_RECV_TABLE()

C_CrossbowBolt::C_CrossbowBolt()
{
}
