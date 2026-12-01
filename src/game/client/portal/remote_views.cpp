#include "cbase.h"
#include "view_shared.h"
#include "c_playerresource.h"
#include "VGuiMatSurface/IMatSystemSurface.h"
#include "vgui_controls/controls.h"
#include "c_portal_player.h"
#include "portal_util_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static int g_iNumRemoteViews = 0;

int GetNumRemoteViews( void )
{
	return g_iNumRemoteViews;
}

void ResetNumRemoteViews( void )
{
	AssertMsg( STEREO_EYE_MONO == 0, "If this system changed, then remote_views needs to update too." );
	g_iNumRemoteViews = 0;
}

int PlayerIndexFromStereoView( StereoEye_t iView )
{
	switch ( iView )
	{
		case STEREO_EYE_MONO: // The local player view
		{
			return engine->GetLocalPlayer();
		}
#if 0
		// The "first" player that isn't me
		case STEREO_EYE_LEFT:
		{
			switch ( engine->GetLocalPlayer() )
			{
				case 1:
					return 2;
				case 2:
				case 3:
					return 1;
			}
		}
		// The "second" player that isn't me
		case STEREO_EYE_RIGHT:
		{
			switch ( engine->GetLocalPlayer() )
			{
				case 3:
					return 2;
				case 1:
				case 2:
					return 3;
			}
		}
#else
		// This version should be able to adapt to an unlimited number of views.
		default:
		{
			int iSkips = iView - 1;
			for ( int i = 1; i <= gpGlobals->maxClients; ++i )
			{
				// No need to view ourself
				if ( i == engine->GetLocalPlayer() )
				{
					continue;
				}

				// This ensures that we get the first, second, third, etc... player that's not us
				if ( iSkips > 0 )
				{
					--iSkips;
					continue;
				}

				return i;
			}
		}
#endif
	}

	AssertMsg( false, "Returned an invalid player index in PlayerIndexFromStereoView" );
	return -1;
}

void CalcNumRemoteViews( bool bRemoteViewPressed )
{
	if ( !bRemoteViewPressed )
	{
		g_iNumRemoteViews = 0;
		return;
	}

	if ( gpGlobals->maxClients <= 1 // No singleplayer support
		|| gpGlobals->maxClients > 3 // 3 player is the max supported player count
		)
	{
		g_iNumRemoteViews = 0;
	}
	else
	{
		g_iNumRemoteViews = gpGlobals->maxClients - 1; // Everybody (except the local player)
	}
}

bool ShouldUseRemoteView( StereoEye_t iView )
{
	int iPlayerIndex = PlayerIndexFromStereoView( iView );
	if ( !g_PR->IsConnected( iPlayerIndex ) )
	{
		return false;
	}

	C_BasePlayer *pPlayer = UTIL_PlayerByIndex( iPlayerIndex );
	if ( !pPlayer )
	{
		return false;
	}

	if ( pPlayer->IsObserver() )
	{
		return false;
	}

	return true;
}

ConVar remote_view_x("remote_view_x", "0.79" );
ConVar remote_view_y("remote_view_y", "0.79" );

void GetRemoteViewRenderBounds( StereoEye_t iView, int &x, int &y, int &width, int &height )
{
	width = ScreenWidth() * 0.2;
	height = ScreenHeight() * 0.2;

	x = ScreenWidth() * remote_view_x.GetFloat();
	y = ScreenHeight() * remote_view_y.GetFloat();

	for ( int i = 0; i < STEREO_EYE_MAX; ++i )
	{
		if ( i > iView && ShouldUseRemoteView( (StereoEye_t)i ) )
		{
			// Add the height of the view and add a tiny gap.
			y -= height + (0.01 * ScreenHeight() );
		}
	}
}

void GetRemoteViewOriginAndAngles( StereoEye_t iView, Vector &origin, QAngle &angles )
{
	int playerIndex = PlayerIndexFromStereoView( iView );
	C_BasePlayer *pPlayer = UTIL_PlayerByIndex( playerIndex );
	if ( pPlayer )
	{
		origin = pPlayer->EyePosition();
		angles = pPlayer->EyeAngles();
	}
}

static C_BasePlayer *g_pRemotePlayer = NULL;

C_BasePlayer *FindRemotePlayer( StereoEye_t iView )
{
	int playerIndex = PlayerIndexFromStereoView( iView );
	return UTIL_PlayerByIndex( playerIndex );
}

C_BasePlayer *GetRemotePlayer( void )
{
	return g_pRemotePlayer;
}

void SetRemotePlayer( C_BasePlayer *pRemotePlayer )
{
	g_pRemotePlayer = pRemotePlayer;
}

static bool g_bRenderingInRemoteView = false;
bool IsRenderingInRemoteView( void )
{
	return g_bRenderingInRemoteView;
}

void SetRenderingInRemoteView( bool bIsRemoteView )
{
	g_bRenderingInRemoteView = bIsRemoteView;
}

void DrawRemoteViewBackground( void )
{
	for ( int i = STEREO_EYE_LEFT; i <= g_iNumRemoteViews; ++i )
	{
		if ( !ShouldUseRemoteView( (StereoEye_t)i ) )
			continue;

		int x, y, width, height;
		GetRemoteViewRenderBounds( (StereoEye_t)i, x, y, width, height );

		PortalColorSet_t colorSet = GetColorSetForPlayer( PlayerIndexFromStereoView( (StereoEye_t)i ) );
	
		Color color;
		UTIL_Portal_ColorSet_Color( colorSet, color );

		int thickness = height * 0.015;

		vgui::surface()->DrawSetColor( color.r(), color.g(), color.b(), 60 );
		vgui::surface()->DrawFilledRect( x-thickness, y-thickness, width+x+thickness, height+y+thickness );
	}
}

static void InRemoteView_f()
{
	CalcNumRemoteViews( true );
}

static void OutRemoteView_f()
{
	CalcNumRemoteViews( false );
}

static ConCommand in_remote_view( "+remote_view", InRemoteView_f, "" );
static ConCommand out_remote_view( "-remote_view", OutRemoteView_f, "" );