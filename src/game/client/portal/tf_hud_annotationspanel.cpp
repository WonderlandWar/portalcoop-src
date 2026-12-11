//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "tf_hud_annotationspanel.h"
#include "vgui_controls/AnimationController.h"
#include "iclientmode.h"
#include "c_portal_player.h"
#include "c_playerresource.h"
#include <vgui_controls/Label.h>
#include <vgui/ILocalize.h>
#include <vgui/ISurface.h>
#include "fmtstr.h"
#include "portal_gamerules.h"
#include "view.h"
#include "ivieweffects.h"
#include "viewrender.h"
#include "ienginevgui.h"
#include "c_weapon_portalgun.h"
#include "c_npc_portal_turret_floor.h"
#include "engine/IEngineSound.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

DECLARE_HUDELEMENT_DEPTH( CTFAnnotationsPanel, 1 );

#if 1
#define LIFE_TIME 1.0f
#else
static const float LIFE_TIME = 1.0f;
#endif
CTFAnnotationsPanel *g_pAnnotationsPanel = NULL;


//-----------------------------------------------------------------------------
// Purpose: Localize text for training messages.  Used in annotations and in the training hud. Assumes the output string size is greater than or equal to MAX_TRAINING_MSG_LENGTH
//-----------------------------------------------------------------------------
bool FormatTrainingText(const char* inputString, wchar_t* outputString)
{
	static wchar_t szBuf[MAX_TRAINING_MSG_LENGTH];
	static wchar_t *pszBuf;

	if ( !inputString || !inputString[0] )
	{
		return false;
	}

	// init buffers & pointers
	outputString[0] = 0;
	szBuf[0] = 0;
	pszBuf = szBuf;

	// try to localize
	pszBuf = g_pVGuiLocalize->Find( inputString );

	if ( !pszBuf )
	{
		// use plain ASCII string 
		g_pVGuiLocalize->ConvertANSIToUnicode( inputString, szBuf, sizeof(szBuf) );
		pszBuf = szBuf;
	}

	// Replace bindings with the keys
	// parse out the text into a label set
	wchar_t *ws = pszBuf;
	while ( *ws )
	{
		wchar_t token[MAX_TRAINING_MSG_LENGTH];
		bool isVar = false;

		// check for variables
		if ( *ws == '%' )
		{
			isVar = true;
			++ws;
		}

		// parse out the string
		wchar_t *end = wcschr( ws, '%' );
		if ( end )
		{
			wcsncpy( token, ws, end - ws );
			token[end - ws] = 0;
		}
		else
		{
			V_wcscpy_safe( token, ws );
		}
		ws += wcslen( token );
		if ( isVar )
		{
			// move over the end of the variable
			++ws; 
		}

		// modify the label if necessary
		if ( isVar )
		{
			// lookup key names
			char binding[64];
			g_pVGuiLocalize->ConvertUnicodeToANSI( token, binding, sizeof(binding) );

			//!! change some key names into better names
			char friendlyName[64];
			const char *key = engine->Key_LookupBinding( *binding == '+' ? binding + 1 : binding );
			if ( !key )
			{
				key = "< not bound >";
			}

			Q_snprintf( friendlyName, sizeof(friendlyName), "#%s", key );
			Q_strupr( friendlyName );

			// set the variable text - key may need to be localized (button images for example)
			wchar_t *locName = g_pVGuiLocalize->Find( friendlyName );
			if ( !locName || wcslen(locName) <= 0)
			{
				wchar_t wszFriendly[64];
				g_pVGuiLocalize->ConvertANSIToUnicode( friendlyName+1, wszFriendly, sizeof( wszFriendly ) );
				V_wcsncat( outputString, wszFriendly, MAX_TRAINING_MSG_LENGTH );
			}
			else
			{
				V_wcsncat( outputString, locName, MAX_TRAINING_MSG_LENGTH );
			}
		}
		else
		{
			V_wcsncat( outputString, token, MAX_TRAINING_MSG_LENGTH );
		}
	}
  return true;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFAnnotationsPanel::CTFAnnotationsPanel( const char *pElementName )
	: EditablePanel( NULL, "AnnotationsPanel" ), CHudElement( pElementName )
{
	vgui::Panel *pParent = g_pClientMode->GetViewport();
	SetParent( pParent );
	m_bShouldBeVisible = false;
	SetScheme( "ClientScheme" );

	g_pAnnotationsPanel = this;

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFAnnotationsPanel::~CTFAnnotationsPanel()
{
	Reset();
	g_pAnnotationsPanel = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::Reset()
{
	RemoveAll();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::Init()
{
	// listen for events
	ListenForGameEvent( "show_annotation" );
	ListenForGameEvent( "hide_annotation" );
	
	RemoveAll();

	CHudElement::Init();
}

//-----------------------------------------------------------------------------
// Purpose: Applies scheme settings
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	SetAlpha(0); // Gets rid of box on the top left

	BaseClass::ApplySchemeSettings( pScheme );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::FireGameEvent( IGameEvent * event )
{
	const char *pEventName = event->GetName();

	if ( Q_strcmp( "hide_annotation", pEventName ) == 0 )
	{
		HideAnnotation( event->GetInt("id") );
	}
	else if ( Q_strcmp( "show_annotation", pEventName ) == 0 )
	{
		AddAnnotation( event );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFAnnotationsPanelCallout *CTFAnnotationsPanel::TestAndAddCallout( int id, Vector &origin, const char *text )
{
	int insertSlot = -1;

	// Find an available slot and also see if this call out already exists in the list.
	for (int i=0; i<m_pCalloutPanels.Count(); ++i)
	{
		if (NULL == m_pCalloutPanels[i])
		{
			insertSlot = i;
			continue;
		}

		// If we already have this annotation, return and don't add it again.
		if (m_pCalloutPanels[i]->GetAnnotationID() == id)
		{
#if 0
			m_pCalloutPanels[i]->DeletePanel();
#else

			m_pCalloutPanels[i]->SetText( text );
			m_pCalloutPanels[i]->SetLocation( origin );
			m_pCalloutPanels[i]->SetFollowEntity( NULL );
			m_pCalloutPanels[i]->InvalidateLayout();

			m_pCalloutPanels[i]->m_flAlpha[0] = m_pCalloutPanels[i]->m_flAlpha[1] = 0.0f;
			return m_pCalloutPanels[i];
#endif
		}
		// if one is available, use it
		if ( m_pCalloutPanels[i]->IsVisible() == false )
		{
			insertSlot = i;
			continue;
		}
	}

	CTFAnnotationsPanelCallout *pCallout = new CTFAnnotationsPanelCallout( g_pClientMode->GetViewport(), "AnnotationsPanelCallout", id, origin, text );

	if (-1 == insertSlot)
	{
		m_pCalloutPanels.AddToTail( vgui::SETUP_PANEL(pCallout) );
	}
	else
	{
		if ( m_pCalloutPanels[insertSlot] != NULL )
		{
			m_pCalloutPanels[insertSlot]->MarkForDeletion();
		}
		m_pCalloutPanels[insertSlot] = vgui::SETUP_PANEL(pCallout);
	}

	return pCallout;
}


void CTFAnnotationsPanel::UpdateAnnotations( void )
{

	//Find an available slot and also see if this call out already exists in the list.
	for ( int i = m_pCalloutPanels.Count()-1; i >= 0; i-- )
	{
		if ( !m_pCalloutPanels[i] ) 
		{
			m_pCalloutPanels.Remove(i);
			continue;
		}

		// Update the callout. If it says it's finished, remove it.
		if ( m_pCalloutPanels[i]->UpdateCallout() )
		{
			m_pCalloutPanels[i]->MarkForDeletion();
			m_pCalloutPanels.Remove(i);
		}
	}

	// If we have no active callouts, hide
	if ( !m_pCalloutPanels.Count() )
	{
		m_bShouldBeVisible = false;
	}
}

static void PlayPingHudSound()
{
	// Was:
	//vgui::surface()->PlaySound( "npc/roller/mine/rmine_chirp_quest1.wav" );

	CSoundParameters params;
	if ( C_BaseEntity::GetParametersForSound( COOP_PING_SOUNDSCRIPT_NAME_HUD, params, NULL ) )
	{
		CLocalPlayerFilter filter;

		EmitSound_t ep;
		ep.m_nChannel = CHAN_STATIC;
		ep.m_pSoundName = COOP_PING_SOUNDSCRIPT_NAME_HUD;
		ep.m_flVolume = params.volume;
		ep.m_SoundLevel = params.soundlevel;
		ep.m_nFlags = SND_CHANGE_VOL;
		ep.m_nPitch = params.pitch;
		ep.m_pOrigin = NULL;

		C_BaseEntity::EmitSound( filter, SOUND_FROM_WORLD, ep );
	}
}

static void PlayPingPlayerSound( C_BaseEntity *pPlayer )
{
	pPlayer->EmitSound( COOP_PING_SOUNDSCRIPT_NAME );
}

ConVar cl_portal_coop_show_annotations("cl_portal_coop_show_annotations", "1", FCVAR_ARCHIVE | FCVAR_CLIENTCMD_CAN_EXECUTE, "Sets if you can see your own alerts when pinging");
ConVar cl_portal_coop_show_my_annotations("cl_portal_coop_show_my_annotations", "1", FCVAR_ARCHIVE | FCVAR_CLIENTCMD_CAN_EXECUTE, "Sets if you can see your own alerts when pinging");

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::AddAnnotation( IGameEvent * event )
{
	const char *text = event->GetString( "text" );
	int id = event->GetInt("id");
	float x = event->GetFloat("worldPosX");
	float y = event->GetFloat("worldPosY");
	float z = event->GetFloat("worldPosZ");
	int iVisibilityBitfield = event->GetInt("visibilityBitfield");
	float flLifetime = event->GetFloat("lifetime");
	int iFollowEntIndex = event->GetInt("follow_entindex");
	int iOwnerEntIndex = event->GetInt( "owner_entindex" );
	bool bShowDistance = event->GetBool("show_distance");
	bool bShowEffect = event->GetBool( "show_effect" );
	int iForcedPingIcon = event->GetInt( "forcedpingicon" );

	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	C_BaseEntity *pPingOwner = ClientEntityList().GetEnt(iOwnerEntIndex);

	if ( ( !cl_portal_coop_show_my_annotations.GetBool() && pPingOwner == pLocalPlayer ) ||
		!cl_portal_coop_show_annotations.GetBool() ) 
	{
		PlayPingPlayerSound( pPingOwner );
		return;
	}

	Vector location;

	location.x = x;
	location.y = y;
	location.z = z;

	m_bShouldBeVisible = true;

	// Try and add the callout
	CTFAnnotationsPanelCallout *pCallout = TestAndAddCallout( id, location, text );

	if ( pCallout )
	{
		C_BaseEntity *pFollowEntity = iFollowEntIndex != 0 ? ClientEntityList().GetEnt( iFollowEntIndex ) : NULL;
		pCallout->Touch();
		pCallout->SetLifetime( flLifetime );
		pCallout->SetVisibilityBitfield( iVisibilityBitfield );
		pCallout->SetFollowEntity( pFollowEntity );
		pCallout->SetShowDistance( bShowDistance );
		pCallout->SetOwner( ClientEntityList().GetEnt(iOwnerEntIndex) );
		pCallout->SetForcedPingIcon( iForcedPingIcon );
		pCallout->UpdateCallout();

		if ( pCallout->IsVisible() )
		{
			PlayPingHudSound();
			
			if ( bShowEffect )
			{
				if ( pFollowEntity && pFollowEntity->ParticleProp())
				{
					pFollowEntity->ParticleProp()->Create( "ping_circle", PATTACH_ABSORIGIN_FOLLOW );
				}
				else
				{
					Vector vecNormal( event->GetFloat("worldNormalX"), event->GetFloat("worldNormalY"), event->GetFloat("worldNormalZ") );
					Vector vecOrigin( x, y, z );
					vecOrigin += vecNormal * 20.0f;

					QAngle vecAngles;
					VectorAngles( vecNormal, vecAngles );
					DispatchParticleEffect( "ping_circle", vecOrigin, vecAngles );
				}				
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::HideAnnotation( int id )
{
	// Delete all our callout panels
	for ( int i = m_pCalloutPanels.Count()-1; i >= 0; i-- )
	{
		if ( m_pCalloutPanels[i]->GetAnnotationID() == id )
		{
			 m_pCalloutPanels[i]->FadeAndRemove();
			 break;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::RemoveAll()
{
	m_bShouldBeVisible = false;

	// Delete all our callout panels
	for ( int i = m_pCalloutPanels.Count()-1; i >= 0; i-- )
	{
		m_pCalloutPanels[i]->MarkForDeletion();
	}
	m_pCalloutPanels.RemoveAll();
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFAnnotationsPanel::ShouldDraw( void )
{
	return m_bShouldBeVisible;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanel::OnThink( void )
{
	BaseClass::OnThink();

	if ( IsVisible() )
	{
		UpdateAnnotations();
	}

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFAnnotationsPanelCallout::~CTFAnnotationsPanelCallout()
{
	if ( m_pArrowImages )
	{
		m_pArrowImages->deleteThis();
		m_pArrowImages = NULL;
	}
	if (m_pAnnotationImage)
	{
		m_pAnnotationImage->DeletePanel();
		m_pAnnotationImage = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFAnnotationsPanelCallout::CTFAnnotationsPanelCallout( Panel *parent, const char *name, int id, Vector &location, const char* text ) : EditablePanel( parent, name )
{
	m_pAnnotationLabel = NULL;
	m_pAnnotationImage = NULL;
	m_pDistanceLabel = NULL;
	m_pArrowImages = NULL;
	m_ID = id;
	m_Location = location;
	m_Text = text;
	m_DeathTime = 0.0f;
	m_flLerpPercentage = 1.0f;
	m_bWasOffscreen = false;
	m_bShowDistance = false;
	m_flAlpha[0] = m_flAlpha[1] = 0.0f;
	SetWorldPositionCurrentFrame( true );

	m_iForcedPingIcon = (PINGICON)0;
}

//-----------------------------------------------------------------------------
// Purpose: Applies scheme settings
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::ApplySettings( KeyValues *pInResourceData )
{
	BaseClass::ApplySettings( pInResourceData );

	if ( !m_pArrowImages )
	{
		KeyValues *pArrowImagesSubKey = pInResourceData->FindKey( "ArrowIcons" );	AssertMsg( pArrowImagesSubKey, "This must exist!" );
		m_pArrowImages = pArrowImagesSubKey->MakeCopy();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Applies scheme settings
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/UI/AnnotationsPanelCallout.res" );

	m_pDistanceLabel = dynamic_cast<Label *>( FindChildByName( "DistanceLabel" ) );

	m_pBackground = FindChildByName( "CalloutBG" );
	if ( m_pBackground )
	{

		//m_pBackground->SetImage("../hud/color_panel_blu");

		m_pAnnotationLabel = dynamic_cast<Label *>( FindChildByName( "CalloutLabel" ) );
		m_pAnnotationLabel->SetParent( m_pBackground );
	
		m_pAnnotationImage = dynamic_cast<ImagePanel*>( FindChildByName( "CalloutImage" ) );

		//vgui::Panel *pParent = g_pClientMode->GetViewport();
		m_pAnnotationImage->SetParent( this );
		//m_pAnnotationImage->SetParent( m_pBackground );

		

		m_pDistanceLabel->SetParent( m_pBackground );
	}

	wchar_t outputText[MAX_TRAINING_MSG_LENGTH];
	if ( m_pAnnotationLabel && FormatTrainingText( m_Text, outputText ) )
	{
		m_pAnnotationLabel->SetText(outputText);
	}

	m_pArrow = dynamic_cast<ImagePanel *>( FindChildByName( "ArrowIcon" ) );
}

//-----------------------------------------------------------------------------
// Purpose: Applies scheme settings
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::PerformLayout( void )
{
	
	if (m_DeathTime > 0.0f && m_DeathTime <= gpGlobals->curtime)
	{
		//g_pAnnotationsPanel->HideAnnotation( GetAnnotationID() );
		//SetVisible(false);
		DeletePanel();
		if (m_pAnnotationImage)
		{
			m_pAnnotationImage->DeletePanel();
			m_pAnnotationImage = NULL;
		}
		return;
	}

	if ( !m_pAnnotationLabel || !m_pDistanceLabel || !m_pAnnotationImage )
		return;

	C_Portal_Player *pLocalPortalPlayer = C_Portal_Player::GetLocalPortalPlayer();
	if ( pLocalPortalPlayer == NULL )
		return;

	C_Prop_Portal *pPortal = dynamic_cast<C_Prop_Portal*>(m_FollowEntity.Get());


	if ( pPortal && !pPortal->IsActive() ) // This means that our Portal exists, but is inactive
	{
		// This code works well, but I don't like the idea of having a loop that could possibly run 32768 times on a function that constantly gets called and it's probably better for gameplay anyway to make it disappear.
#if 0
		for (int i = 1; i <= gpGlobals->maxClients; ++i)
		{
			bool bWantsBreak = false;

			int iLinkageID = 0;
			int bCanFirePortal1 = 0;
			int bCanFirePortal2 = 0;
		
			C_BasePlayer *pPlayer = dynamic_cast<C_BasePlayer*>( UTIL_PlayerByIndex(i) );		
			if (!pPlayer)
				continue;

			C_WeaponPortalgun  *pPortalgun = dynamic_cast<C_WeaponPortalgun*>(pPlayer->Weapon_OwnsThisType("weapon_portalgun"));
			if (pPortalgun)
			{
				iLinkageID = pPortalgun->m_iPortalLinkageGroupID;
				bCanFirePortal1 = pPortalgun->CanFirePortal1();
				bCanFirePortal2 = pPortalgun->CanFirePortal2();
			}
			
			
			// Don't run the loop if the portal is controlled by someone.
			if ( pPortal->m_iLinkageGroupID != iLinkageID && ( ( pPortal->m_bIsPortal2 && !bCanFirePortal2 ) || ( !pPortal->m_bIsPortal2 && !bCanFirePortal1 ) ) )
			{
				for (int iPortal = 1; iPortal <= 1024; ++iPortal)
				{
					C_Prop_Portal *pNewPortal = dynamic_cast<C_Prop_Portal*>(ClientEntityList().GetEnt(iPortal));

					// Don't continue this loop if our Portal is active.
					if ( pNewPortal && pNewPortal->IsActive() )
					{
						if ( pNewPortal == pPortal )
						{
							bWantsBreak = true;
							break;
						}

						if ( pPortal->GetLinkageGroup() == pNewPortal->GetLinkageGroup() && pPortal->m_bIsPortal2 == pNewPortal->m_bIsPortal2 )
						{
							m_FollowEntity = pNewPortal;
							bWantsBreak = true;
							break;
						}

					}
				}
			}

		if ( bWantsBreak )
			break;
		}

#else
	m_DeathTime = gpGlobals->curtime;
	return;
#endif
	}

	SetupPingImage();
		
	Color color = Color( 255, 255, 255, 255 );

	if ( m_hOwner.Get() )
		UTIL_Portal_ColorSet_Color( GetColorSetForPlayer( m_hOwner.Get()->entindex() ), color );

	if (m_pArrow)
		m_pArrow->SetDrawColor(color);

	m_pAnnotationImage->SetDrawColor(color);

	// @todo Tom Bui: not sure why we need to do this again, but if we don't
	// we still have the camera lag!
	InvalidateLayout();

	// Reposition the callout based on our target's position
	Vector vecTarget = m_Location;
	if ( m_FollowEntity.Get() )
	{
		vecTarget = m_FollowEntity->GetAbsOrigin();
		if ( m_FollowEntity->CollisionProp() )
		{
			// NPCs are weird, so we do this:
			if(m_FollowEntity->IsNPC())
				vecTarget.z += (m_FollowEntity->CollisionProp()->OBBSize().z);
			else
				vecTarget.z += (m_FollowEntity->CollisionProp()->OBBSize().z) - (m_FollowEntity->CollisionProp()->OBBSize().z * 0.5);
				
			
		}
		else if ( m_FollowEntity->IsNPC() )
		{
		//	vecTarget.z += (m_FollowEntity->CollisionProp()->OBBSize().z) - (m_FollowEntity->CollisionProp()->OBBSize().z * 0.5);
		}
	}
	Vector vDelta = vecTarget - MainViewOrigin();
	float flDistance = vDelta.Length();
	VectorNormalize( vDelta );	// Only necessary so we can use it as part of our alpha calculation

	// Is the target visible on screen?
	int iX, iY;
	bool bOnscreen = GetVectorInHudSpace( vecTarget, iX, iY ); // Tested - confirmed NOT GetVectorInScreenSpace

	// Calculate the perp dot product
	QAngle angPlayerView = MainViewAngles();
	Vector vView, vRight, vUp;
	AngleVectors( angPlayerView, &vView, &vRight, &vUp );
	const float flPerpDot = vDelta.x * vView.y - vDelta.y * vView.x;

	// Calculate the alpha - the more the user looks away from the target, the greater the alpha
	/*
	if ( m_DeathTime > 0.0f && m_DeathTime - LIFE_TIME >= gpGlobals->curtime )
	{
		m_flAlpha[0] = m_flAlpha[1] = 255 * clamp( ( m_DeathTime - gpGlobals->curtime ) / LIFE_TIME, 0.0f, 1.0f );
	}
	else
	
	*/
	{
		m_flAlpha[1] = 255;
		SetBgColor(Color(0, 0, 0, 0.0));
		SetFgColor(Color(0, 0, 0, 0.0));
		// BUGBUG: the following lines don't do anything because of the clamp range
		//const float flDot = DotProduct( vDelta, vView );	// As the player looks away the target to the target, this will go from -1 to 1
		//m_flAlpha[1] = clamp( -255 * flDot, 255, 255 );	// Set target.
		m_flAlpha[0] = Lerp( gpGlobals->frametime, m_flAlpha[0], m_flAlpha[1] );	 // Move towards target
	}
	//const int fade_alpha = m_flAlpha[0];

	//SetAlpha( fade_alpha ); // Setting this to 0 will make everything invisible
	SetBgColor( Color( 0, 0, 0, 0 ) ); // Gets rid of the random display
	m_pArrow->SetAlpha( 255.0 );
	m_pBackground->SetAlpha( 0 ); // Setting this to 0 clears the white, but also clears the text and the image (not that the text matters in portalcoop)


	m_pAnnotationImage->SetAlpha( 255.0 );
	//m_pAnnotationImage->SetPos( m_pBackground->GetXPos(), m_pBackground->GetYPos() ); //HACK!! Let m_pBackground have 0 alpha while keeping the Annotating Image in the same location without needing a parent!


	m_pBackground->SetBgColor( Color( 0, 0, 0, 0) );
	m_pBackground->SetFgColor( Color( 0, 0, 0, 0) );

	const int halfWidth = m_pBackground->GetWide() / 2;
	bool bOffscreen = !bOnscreen || iX < halfWidth || iX > ScreenWidth()-halfWidth;
	if ( bOffscreen )
	{
		m_pArrow->SetSize( XRES( 16 ), YRES( 20 ) );

		const int nHorizontalBuffer = XRES( 20 );
		iX = flPerpDot <= 0.0f ? nHorizontalBuffer : ( ScreenWidth() - nHorizontalBuffer - m_pBackground->GetWide() - m_pArrow->GetWide() );
		iY = ( ScreenHeight() - m_pBackground->GetTall() ) / 2;
	}
	else
	{		
		iX = iX - m_pBackground->GetWide() / 2;
		iY = iY - m_pBackground->GetTall() - m_pArrow->GetTall();
	}
	
	if ( m_bWasOffscreen != bOffscreen )
	{
		m_flLerpPercentage = 0.0f;
		m_bWasOffscreen = bOffscreen;
	}
	// lerp to the new position if applicable
	// note that this accelerates, cause it uses the current position as the "last position"
	if ( m_flLerpPercentage < 1.0f )
	{
		const float kInvLerpTime = 1.0f / 2.5f;
		m_flLerpPercentage = MIN( m_flLerpPercentage + gpGlobals->frametime * kInvLerpTime, 1.0f );
		int currentX, currentY;
		GetPos( currentX, currentY );
		iX = Lerp( m_flLerpPercentage, currentX, iX );
		iY = Lerp( m_flLerpPercentage, currentY, iY );
	}
	SetPos( iX, iY );

	int wide, tall;
	m_pAnnotationLabel->GetContentSize( wide, tall );

	if ( m_bShowDistance )
	{
		wchar_t *wzFollowEntityName = NULL;
		// No buildables in Portal Coop
		/*
		if ( m_FollowEntity.Get() )
		{
			C_BaseObject *pBuilding = dynamic_cast< C_BaseObject* >( m_FollowEntity.Get() );
			if ( pBuilding && pBuilding->GetType() < OBJ_LAST )
			{
				// Must match resource/tf_objects.txt!!!
				const char *szLocalizedObjectNames[OBJ_LAST] =
				{
					"#TF_Object_Dispenser",
					"#TF_Object_Tele",
					"#TF_Object_Sentry",
					"#TF_object_Sapper"
				};
				wzFollowEntityName = g_pVGuiLocalize->Find( szLocalizedObjectNames[pBuilding->GetType()] );
			}
		}
		*/
		const float kInchesToMeters = 0.0254f;
		int distance = RoundFloatToInt( flDistance * kInchesToMeters );
		wchar_t wzValue[32];
		_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%u", distance );

		wchar_t wzText[256];
		if ( wzFollowEntityName == NULL )
		{
			g_pVGuiLocalize->ConstructString( wzText, sizeof(wzText), g_pVGuiLocalize->Find("#TR_DistanceTo"), 1, wzValue );
		}
		else
		{
			g_pVGuiLocalize->ConstructString( wzText, sizeof(wzText), g_pVGuiLocalize->Find("#TR_DistanceToObject"), 2, wzFollowEntityName, wzValue );
		}

		m_pDistanceLabel->SetText( wzText );
		int distanceWide, distanceTall;
		m_pDistanceLabel->GetContentSize( distanceWide, distanceTall );
		wide = MAX( distanceWide, wide );
		tall += distanceTall;
	}

//	int wide2 = wide;
		
	wide += XRES(9);
	tall += YRES(18);

	// Set this panel, the label, and the background to contain the text
	const int aArrowBuffers[2] = { (int)(XRES( 20 ) * 2), (int)YRES( 20 ) };	// Leave enough room for arrows
	SetSize( wide + aArrowBuffers[0], tall + aArrowBuffers[1] );
	m_pDistanceLabel->SetSize( wide, m_pDistanceLabel->GetTall() );
	if ( m_pBackground )
	{
		// also adjust the background image
		m_pBackground->SetSize( wide, tall );
		m_pAnnotationLabel->SetSize( m_pBackground->GetWide(), m_pBackground->GetTall() );
		m_pAnnotationImage->SetSize( XRES(20), YRES(27) );
		m_pDistanceLabel->SetSize( m_pBackground->GetWide(), m_pDistanceLabel->GetTall() );
	}

	// position background and arrows
	if ( bOffscreen )
	{
		// Set the arrow to left or right, depending on which side of the screen the panel is on
		if ( m_pBackground )
		{
			if ( iX + m_pBackground->GetWide() / 2 < ScreenWidth() / 2 )
			{
				m_pArrow->SetImage( m_pArrowImages->GetString( "left" ) );
				m_pArrow->SetPos( 0, ( m_pBackground->GetTall() - m_pArrow->GetTall() ) / 2 );
				m_pBackground->SetPos( m_pArrow->GetWide() + XRES( 1 ), 0 );

				//God this is so frustrating to work with - Wonderland_War

				m_pAnnotationImage->SetPos((GetWide() - m_pAnnotationImage->GetWide()) / 2.333, (m_pBackground->GetTall() - m_pAnnotationImage->GetTall() / 2) - YRES(12));
			}
			else
			{
				m_pArrow->SetImage( m_pArrowImages->GetString( "right" ) );
				m_pArrow->SetPos( m_pBackground->GetWide(), ( m_pBackground->GetTall() - m_pArrow->GetTall() ) / 2 );
				m_pBackground->SetPos( 0, 0 );
				
				m_pAnnotationImage->SetPos((m_pBackground->GetWide() - m_pAnnotationImage->GetWide()) / 2, (m_pBackground->GetTall() - m_pAnnotationImage->GetTall() / 2) - YRES(12));
			}
		}
	}
	else
	{
		if ( m_pBackground )
		{
			// Set the arrow image to the one that points down
			m_pBackground->SetPos( 0, 0 );
			
			//Having the arrow point down towards the obvious target is unnecessary
#if 0
			m_pArrow->SetImage( m_pArrowImages->GetString( "down" ) );
			m_pArrow->SetSize( XRES( 16 ), YRES( 20 ) );
			m_pArrow->SetPos( ( m_pBackground->GetWide() - m_pArrow->GetWide() ) / 2, m_pBackground->GetTall() );
#else
			m_pArrow->SetAlpha(0);
#endif
			
			m_pAnnotationImage->SetPos((m_pBackground->GetWide() - m_pAnnotationImage->GetWide()) / 2, (GetTall() - GetTall() / 2) - YRES(8));
		}
	}
	

	// check that we haven't run off the right side of the screen
	int x,y;
	GetPos( x, y );
	if ( (x + wide) > ScreenWidth() )
	{
		// push ourselves to the left to fit on the screen
		SetPos( ScreenWidth() - wide - XRES(8), y );
	}
}

void CTFAnnotationsPanelCallout::Touch()
{
	SetVisible( true );
	m_DeathTime = gpGlobals->curtime + LIFE_TIME;
	m_bWasOffscreen = true;
	SetPos( ScreenWidth() * 0.125f, ScreenHeight() * 0.125f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::SetLifetime( float flLifetime )
{
	if ( flLifetime < 0 )
	{
		m_DeathTime = 0.0f;
	}
	else if ( flLifetime == 0 )
	{
		m_DeathTime = gpGlobals->curtime + LIFE_TIME;
	}
	else
	{
		m_DeathTime = gpGlobals->curtime + flLifetime;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::SetShowDistance( bool bShowDistance )
{
	m_bShowDistance = bShowDistance;
	if ( m_pDistanceLabel && m_pDistanceLabel->IsVisible() != m_bShowDistance )
	{
		m_pDistanceLabel->SetVisible( bShowDistance );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::SetText( const char *text )
{
	m_Text = text;
	wchar_t outputText[MAX_TRAINING_MSG_LENGTH];
	if ( m_pAnnotationLabel && FormatTrainingText( m_Text, outputText ) )
	{
		m_pAnnotationLabel->SetText(outputText);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAnnotationsPanelCallout::FadeAndRemove()
{
	m_DeathTime = gpGlobals->curtime + 0.25f;
}

void CTFAnnotationsPanelCallout::SetupPingImage()
{

	PINGICON pingicon = m_iForcedPingIcon;
	
	/*
	if (!m_FollowEntity)
	{
		m_pAnnotationImage->SetImage("pingicons/default");
		return;
	}
	*/

	// You can only force default if you use an out of range value
	if ( pingicon == PING_ICON_DEFAULT && m_FollowEntity )
		pingicon = m_FollowEntity->GetPingIcon();
	
	if (pingicon == PING_ICON_DEFAULT)
		m_pAnnotationImage->SetImage("pingicons/default");
	else if (pingicon == PING_ICON_DOOR)
		m_pAnnotationImage->SetImage("pingicons/door");
	else if (pingicon == PING_ICON_BOX)
		m_pAnnotationImage->SetImage("pingicons/box");
	else if (pingicon == PING_ICON_SPHERE)
		m_pAnnotationImage->SetImage("pingicons/sphere");
	else if (pingicon == PING_ICON_FLOORBUTTON)
		m_pAnnotationImage->SetImage("pingicons/floor_button");
	else if (pingicon == PING_ICON_SWITCH)
		m_pAnnotationImage->SetImage("pingicons/switch");
	else if (pingicon == PING_ICON_ENERGYBALL_LAUNCHER)
		m_pAnnotationImage->SetImage("pingicons/energyball_launcher");
	else if (pingicon == PING_ICON_ENERGYBALL_CATCHER)
		m_pAnnotationImage->SetImage("pingicons/energyball_catcher");
	else if (pingicon == PING_ICON_PISTON_VERTICAL)
		m_pAnnotationImage->SetImage("pingicons/piston_vertical");
	else if (pingicon == PING_ICON_PISTON_HORIZONTAL)
		m_pAnnotationImage->SetImage("pingicons/piston_horizontal");
	else if (pingicon == PING_ICON_PORTAL)
		m_pAnnotationImage->SetImage("pingicons/portal");
	else if (pingicon == PING_ICON_TURRET)
		m_pAnnotationImage->SetImage("pingicons/turret");
	else if (pingicon == PING_ICON_GLADOS_CORE)
		m_pAnnotationImage->SetImage("pingicons/glados_core");
	else
		m_pAnnotationImage->SetImage("pingicons/default");

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFAnnotationsPanelCallout::UpdateCallout()
{
	if ( m_DeathTime > 0.0f )
	{
		float pct_life = clamp( (m_DeathTime - gpGlobals->curtime) / LIFE_TIME, 0.0f, 1.0f );
		if (pct_life <= 0.0f)
		{
			SetVisible( false );
			return true;
		}
	}

	C_Portal_Player *pLocalPortalPlayer = C_Portal_Player::GetLocalPortalPlayer();
	if ( !pLocalPortalPlayer )
		return true;
	
	if ( m_iVisibilityBitfield != 0 )
	{
		int bit = 1 << pLocalPortalPlayer->entindex();
		if (  ( m_iVisibilityBitfield & bit ) == 0 )
		{
			SetVisible( false );
			return true;
		}
	}

	if ( !IsVisible() )
	{
		SetVisible( true );
	}

	InvalidateLayout();

	return false;
}

void CTFAnnotationsPanelCallout::SetOwner( C_BaseEntity *pEntity )
{
	m_hOwner = pEntity;
}