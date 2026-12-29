#include "cbase.h"
#include "c_remote_views.h"
#include "remote_views_shared.h"
#include "view_shared.h"
#include "c_playerresource.h"
#include "VGuiMatSurface/IMatSystemSurface.h"
#include "vgui_controls/controls.h"
#include "c_portal_player.h"
#include "portal_util_shared.h"
#include "viewrender.h"
#include "view_shared.h"
#include "view_scene.h"
#include "view.h"
#include "viewdebug.h"
#include "c_func_reflective_glass.h"
#include "glow_overlay.h"
#include "c_effects.h"
#include "portal_render_targets.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static bool g_bViewButtonPressed = false;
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

void CalcNumRemoteViews()
{
	if ( !g_bViewButtonPressed )
	{
		g_iNumRemoteViews = 0;
		return;
	}

	if ( !ShouldUseRemoteViews() )
	{
		g_iNumRemoteViews = 0;
	}
	else
	{
		g_iNumRemoteViews = GetNumRemoteViewPlayers() - 1; // Everybody (except the local player)
	}
}

bool ShouldUseRemoteView( int iView )
{
	int iPlayerIndex = PlayerIndexFromRemoteView( iView );
	return ShouldUseRemoteViewForPlayer( iPlayerIndex );
}

ConVar remote_view_scale( "remote_view_scale", "0.2" );
ConVar remote_view_x("remote_view_x", "0.79" );
ConVar remote_view_y("remote_view_y", "0.79" );

void GetRemoteViewRenderBounds( int iView, int &x, int &y, int &width, int &height )
{
	width = ScreenWidth() * remote_view_scale.GetFloat();
	height = ScreenHeight() * remote_view_scale.GetFloat();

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
	if ( !ShouldUseRemoteViews() )
		return;

	for ( int i = 0; i < GetNumRemoteViews(); ++i )
	{
		if ( !ShouldUseRemoteView( i ) )
			continue;

		int x, y, width, height;
		GetRemoteViewRenderBounds( i, x, y, width, height );

		PortalColorSet_t colorSet = GetColorSetForPlayer( PlayerIndexFromRemoteView( i ) );
	
		Color color;
		UTIL_Portal_ColorSet_Color( colorSet, color );

		vgui::surface()->DrawSetColor( color.r(), color.g(), color.b(), 200 );
		vgui::surface()->DrawOutlinedRect( x, y, width+x, height+y );
	}
}

extern void SetupCurrentView( const Vector &vecOrigin, const QAngle &angles, view_id_t viewID );

void CViewRender::AddRemoteViewScenesToView( const CViewSetup &viewRender )
{
	if ( !ShouldUseRemoteViews() )
		return;

	for ( int i = 0; i < GetNumRemoteViews(); ++i )
	{
		if ( !ShouldUseRemoteView( i ) )
			continue;

		AddRemoteView( viewRender, i );
	}
}

void CViewRender::AddRemoteView( const CViewSetup &viewRenderIn, int iRemoteViewIndex )
{
	ViewCustomVisibility_t customVisibility;

	//CViewSetup backupSetup = *pView->GetViewSetup();

	///CRemoteView *pRemoteView = new CRemoteView( this );
	//pRemoteView->Setup( viewRender, iRemoteViewIndex, &customVisibility );

	CViewSetup viewRender( viewRenderIn );
	
	CBasePlayer *pRemotePlayer = UTIL_PlayerByIndex( PlayerIndexFromRemoteView( iRemoteViewIndex ) );

	Vector playerOrigin = pRemotePlayer->EyePosition();
	QAngle playerAngles = pRemotePlayer->EyeAngles();

	/*VisibleFogVolumeInfo_t fogInfo;
	if( g_pPortalRender->GetViewRecursionLevel() == 0 )
	{
		render->GetVisibleFogVolume( playerOrigin, &fogInfo );
	}
	else
	{
		render->GetVisibleFogVolume( g_pPortalRender->GetExitPortalFogOrigin(), &fogInfo );
	}
	
	WaterRenderInfo_t waterInfo;
	DetermineWaterRenderInfo( fogInfo, waterInfo );*/

	VisOverrideData_t data;
	data.m_vecVisOrigin = playerOrigin;
	customVisibility.ForceVisOverride( data );
	customVisibility.AddVisOrigin( playerOrigin );
	
	viewRender.origin = playerOrigin;
	viewRender.angles = playerAngles;

	GetRemoteViewRenderBounds( iRemoteViewIndex, viewRender.x, viewRender.y, viewRender.width, viewRender.height );

	//viewRender.m_nUnscaledWidth = viewRenderIn.width;
	//viewRender.m_nUnscaledHeight = viewRender.height;
	//viewRender.m_nUnscaledX = viewRender.x;
	//viewRender.m_nUnscaledY = viewRender.y;
#if 0
	unsigned int visFlags = 0;
	SetupVis( viewRender, visFlags, &customVisibility );

	int nClearFlags = VIEW_CLEAR_DEPTH;
		
	CSimpleWorldView *pClientView = new CSimpleWorldView( this );
	pClientView->Setup( viewRender, nClearFlags, false, fogInfo, waterInfo, &customVisibility );
	
	CViewSetup *pViewClientSetup = (CViewSetup *)pClientView;

	CopyViewFrom( viewRender );
	
	SetRenderingInRemoteView ( true );
	SetRemotePlayer( pRemotePlayer );

	render->Push3DView( *pViewClientSetup, VIEW_CLEAR_DEPTH, NULL, GetFrustum() );

	SetupCurrentView( playerOrigin, playerAngles, VIEW_REMOTE );
	
	// Draw!
	AddViewToScene( pClientView );
	
	render->PopView( GetFrustum() );
	
	SetRenderingInRemoteView( false );
	SetRemotePlayer( NULL );

	SafeRelease( pClientView );
#else
	SetRenderingInRemoteView ( true );
	SetRemotePlayer( pRemotePlayer );

	CMatRenderContextPtr pRenderContext( materials );
	// Clear the depth buffer, otherwise the main view will draw over the remote view
	//pRenderContext->ClearBuffers( false, true );

	CopyViewFrom( viewRender );
	
	// Record old view stats
	Vector vecOldOrigin = CurrentViewOrigin();
	QAngle vecOldAngles = CurrentViewAngles();

	int iCurrentViewID = CurrentViewID();
	
	bool bDrew3dSkybox = false;
	SkyboxVisibility_t nSkyboxVisible = SKYBOX_NOT_VISIBLE;
	int nClearFlags = 0;

	//UpdateRefractTexture( viewRender.x, viewRender.y, viewRender.width, viewRender.height, true );

	render->Push3DView( viewRender, VIEW_CLEAR_DEPTH, NULL, GetFrustum() );
	
	// if the 3d skybox world is drawn, then don't draw the normal skybox
	CSkyboxView *pSkyView = new CSkyboxView( this );
	if ( ( bDrew3dSkybox = pSkyView->Setup( viewRender, &nClearFlags, &nSkyboxVisible ) ) != false )
	{
		AddViewToScene( pSkyView );
	}
	SafeRelease( pSkyView );

	// Force it to clear the framebuffer if they're in solid space.
	if ( ( nClearFlags & VIEW_CLEAR_COLOR ) == 0 )
	{
		if ( enginetrace->GetPointContents( viewRender.origin ) == CONTENTS_SOLID )
		{
			nClearFlags |= VIEW_CLEAR_COLOR;
		}
	}

	extern ConVar r_skybox;
	bool drawSkybox = r_skybox.GetBool();
	if ( bDrew3dSkybox || ( nSkyboxVisible == SKYBOX_NOT_VISIBLE ) )
	{
		drawSkybox = false;
	}

	//generate unique view ID's for each stencil view
	SetupCurrentView( viewRender.origin, viewRender.angles, VIEW_REMOTE );
	
	// update vis data
	unsigned int visFlags;
	SetupVis( viewRender, visFlags, &customVisibility );

	VisibleFogVolumeInfo_t fogInfo;
	if( g_pPortalRender->GetViewRecursionLevel() == 0 )
	{
		render->GetVisibleFogVolume( viewRender.origin, &fogInfo );
	}
	else
	{
		render->GetVisibleFogVolume( g_pPortalRender->GetExitPortalFogOrigin(), &fogInfo );
	}

	WaterRenderInfo_t waterInfo;
	DetermineWaterRenderInfo( fogInfo, waterInfo );

	if ( waterInfo.m_bCheapWater )
	{		     
		cplane_t glassReflectionPlane;
		if ( IsReflectiveGlassInView( viewRender, glassReflectionPlane ) )
		{								    
			CRefPtr<CReflectiveGlassView> pGlassReflectionView = new CReflectiveGlassView( this );
			pGlassReflectionView->Setup( viewRender, VIEW_CLEAR_DEPTH, drawSkybox, fogInfo, waterInfo, glassReflectionPlane );
			AddViewToScene( pGlassReflectionView );

			CRefPtr<CRefractiveGlassView> pGlassRefractionView = new CRefractiveGlassView( this );
			pGlassRefractionView->Setup( viewRender, VIEW_CLEAR_DEPTH, drawSkybox, fogInfo, waterInfo, glassReflectionPlane );
			AddViewToScene( pGlassRefractionView );
		}

		CSimpleWorldView *pClientView = new CSimpleWorldView( this );
		pClientView->Setup( viewRender, VIEW_CLEAR_DEPTH, drawSkybox, fogInfo, waterInfo, &customVisibility );
		AddViewToScene( pClientView );
		SafeRelease( pClientView );
	}
	else
	{
		// We can see water of some sort
		if ( !fogInfo.m_bEyeInFogVolume )
		{
			CRefPtr<CAboveWaterView> pAboveWaterView = new CAboveWaterView( this );
			pAboveWaterView->Setup( viewRender, drawSkybox, fogInfo, waterInfo );
			AddViewToScene( pAboveWaterView );
		}
		else
		{
			CRefPtr<CUnderWaterView> pUnderWaterView = new CUnderWaterView( this );
			pUnderWaterView->Setup( viewRender, drawSkybox, fogInfo, waterInfo );
			AddViewToScene( pUnderWaterView );
		}
	}

	// Disable fog for the rest of the stuff
	DisableFog();

	CGlowOverlay::DrawOverlays( viewRender.m_bCacheFullSceneState );

	// Draw rain..
	DrawPrecipitation();

	//prerender version only
	// issue the pixel visibility tests
	PixelVisibility_EndCurrentView();

	// Make sure sound doesn't stutter
	engine->Sound_ExtraUpdate();

	// Debugging info goes over the top
	CDebugViewRender::Draw3DDebuggingInfo( viewRender );
	
	render->PopView( GetFrustum() );

	// Return to the previous view
	SetupCurrentView( vecOldOrigin, vecOldAngles, (view_id_t)iCurrentViewID );
	//g_CurrentViewID = iCurrentViewID; //just in case the cast to view_id_t screwed up the id #
	
	SetRenderingInRemoteView( false );
	SetRemotePlayer( NULL );
#endif
}

static void InRemoteView_f()
{
	g_bViewButtonPressed = true;
	CalcNumRemoteViews();
}

static void OutRemoteView_f()
{
	g_bViewButtonPressed = false;
	CalcNumRemoteViews();
}

static ConCommand in_remote_view( "+remote_view", InRemoteView_f, "" );
static ConCommand out_remote_view( "-remote_view", OutRemoteView_f, "" );


class CGlobalRemoteView : public CAutoGameSystem, public CGameEventListener
{
	typedef CAutoGameSystem BaseClass;
public:
	CGlobalRemoteView( const char *name );

	void FireGameEvent( IGameEvent *event );

	void LevelInitPreEntity();
	void LevelShutdownPostEntity();
};

CGlobalRemoteView::CGlobalRemoteView( const char *name ) : BaseClass( name )
{
	ListenForGameEvent( "player_client_client" );
	ListenForGameEvent( "player_disconnect" );
}

void CGlobalRemoteView::FireGameEvent( IGameEvent *event )
{
	if ( !Q_strcmp( event->GetName(), "player_client_client" ) )
	{
		CalcNumRemoteViews();
	}
	else if ( !Q_strcmp( event->GetName(), "player_disconnect" ) )
	{
		CalcNumRemoteViews();
	}
}

void CGlobalRemoteView::LevelInitPreEntity()
{
	CalcNumRemoteViews();
}

void CGlobalRemoteView::LevelShutdownPostEntity()
{
	CalcNumRemoteViews();
}

CGlobalRemoteView g_GlobalRemoteView( "GlobalRemoteView" );