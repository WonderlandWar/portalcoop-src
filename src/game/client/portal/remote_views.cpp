#include "cbase.h"
#include "remote_views.h"
#include "view_shared.h"
#include "c_playerresource.h"
#include "VGuiMatSurface/IMatSystemSurface.h"
#include "vgui_controls/controls.h"
#include "c_portal_player.h"
#include "portal_util_shared.h"
#include "viewrender.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static int g_iNumRemoteViews = 0;

int GetNumRemoteViews( void )
{
	return g_iNumRemoteViews;
}

void ResetNumRemoteViews( void )
{
	g_iNumRemoteViews = 0;
}

int PlayerIndexFromRemoteView( int iView )
{
	int iSkips = iView;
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

	AssertMsg( false, "Returned an invalid player index in PlayerIndexFromRemoteView" );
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

bool ShouldUseRemoteView( int iView )
{
	int iPlayerIndex = PlayerIndexFromRemoteView( iView );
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

void GetRemoteViewRenderBounds( int iView, int &x, int &y, int &width, int &height )
{
	width = ScreenWidth() * 0.2;
	height = ScreenHeight() * 0.2;

	x = ScreenWidth() * remote_view_x.GetFloat();
	y = ScreenHeight() * remote_view_y.GetFloat();

	for ( int i = 0; i < GetNumRemoteViews(); ++i )
	{
		if ( i > iView && ShouldUseRemoteView( i ) )
		{
			// Add the height of the view and add a tiny gap.
			y -= height + (0.01 * ScreenHeight() );
		}
	}
}

void GetRemoteViewOriginAndAngles( int iView, Vector &origin, QAngle &angles )
{
	int playerIndex = PlayerIndexFromRemoteView( iView );
	C_BasePlayer *pPlayer = UTIL_PlayerByIndex( playerIndex );
	if ( pPlayer )
	{
		origin = pPlayer->EyePosition();
		angles = pPlayer->EyeAngles();
	}
}

static C_BasePlayer *g_pRemotePlayer = NULL;

C_BasePlayer *FindRemotePlayer( int iView )
{
	int playerIndex = PlayerIndexFromRemoteView( iView );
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
	for ( int i = 0; i < GetNumRemoteViews(); ++i )
	{
		if ( !ShouldUseRemoteView( i ) )
			continue;

		int x, y, width, height;
		GetRemoteViewRenderBounds( i, x, y, width, height );

		PortalColorSet_t colorSet = GetColorSetForPlayer( PlayerIndexFromRemoteView( i ) );
	
		Color color;
		UTIL_Portal_ColorSet_Color( colorSet, color );

		int thickness = height * 0.01;

		vgui::surface()->DrawSetColor( color.r(), color.g(), color.b(), 150 );
		vgui::surface()->DrawOutlinedRect( x-thickness, y-thickness, width+x+thickness, height+y+thickness );
	}
}

class CRemoteView : public CRendering3dView
{
	DECLARE_CLASS( CRemoteView, CRendering3dView );
public:
	CRemoteView(CViewRender *pMainView ) : 
		CRendering3dView( pMainView )
	{
		m_pRemotePlayer = NULL;
	}

	void			Setup( const CViewSetup &setup, int iRemoteViewIndex );
	void			Draw();

private:

	int m_iRemoteViewIndex;
	C_BasePlayer *m_pRemotePlayer;
};

void CRemoteView::Setup( const CViewSetup &setup, int iRemoteViewIndex )
{
	BaseClass::Setup( setup );
	
	m_iRemoteViewIndex = iRemoteViewIndex;

	m_pRemotePlayer = UTIL_PlayerByIndex( PlayerIndexFromRemoteView( iRemoteViewIndex ) );

	origin = m_pRemotePlayer->EyePosition();
	angles = m_pRemotePlayer->EyeAngles();

	GetRemoteViewRenderBounds( iRemoteViewIndex, x, y, width, height );

	m_nUnscaledWidth = width;
	m_nUnscaledHeight = height;
	m_nUnscaledX = x;
	m_nUnscaledY = y;
}

void CRemoteView::Draw()
{
	SetRenderingInRemoteView ( true );
	SetRemotePlayer( m_pRemotePlayer );
	
	CMatRenderContextPtr pRenderContext( materials );

	// Clear the depth buffer, otherwise the main view will draw over the remote view
	pRenderContext->ClearBuffers( false, true );


	// BUGBUG: Fix this!!!  We shouldn't need to call setup vis for the sky if we're connecting
	// the areas.  We'd have to mark all the clusters in the skybox area in the PVS of any 
	// cluster with sky.  Then we could just connect the areas to do our vis.
	//m_bOverrideVisOrigin could hose us here, so call direct
	render->ViewSetupVis( false, 1, &origin );
	render->Push3DView( (*this), m_ClearFlags, NULL, GetFrustum(), NULL );
		
	render->BeginUpdateLightmaps();
	BuildWorldRenderLists( true, -1, -1 );
	BuildRenderableRenderLists( VIEW_3DSKY );
	render->EndUpdateLightmaps();

	//g_pClientShadowMgr->ComputeShadowTextures( (*this), m_pWorldListInfo->m_LeafCount, m_pWorldListInfo->m_pLeafList );

	DrawWorld( 0.0f );

	// Iterate over all leaves and render objects in those leaves
	DrawOpaqueRenderables( DEPTH_MODE_NORMAL );

	// Iterate over all leaves and render objects in those leaves
	DrawTranslucentRenderables( true, false );
	DrawNoZBufferTranslucentRenderables();
	
	m_pMainView->DisableFog();

	//CGlowOverlay::UpdateSkyOverlays( zFar, m_bCacheFullSceneState );

	render->PopView( GetFrustum() );
	
	SetRenderingInRemoteView( false );
	SetRemotePlayer( NULL );
}

void AddRemoteViewScenesToView( CViewRender *pView, const CViewSetup &viewRender )
{
	for ( int i = 0; i < GetNumRemoteViews(); ++i )
	{
		if ( !ShouldUseRemoteView( i ) )
			continue;

		CRemoteView *pRemoteView = new CRemoteView( pView );
		pRemoteView->Setup( viewRender, i );
		pView->AddViewToScene( pRemoteView );
		SafeRelease( pRemoteView );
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