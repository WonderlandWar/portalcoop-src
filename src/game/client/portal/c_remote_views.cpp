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

class CRemoteView : public CSimpleWorldView
{
	DECLARE_CLASS( CRemoteView, CSimpleWorldView );
public:
	CRemoteView(CViewRender *pMainView ) : 
		CSimpleWorldView( pMainView )
	{
		m_pRemotePlayer = NULL;
	}

	void			Setup( const CViewSetup &setup, int iRemoteViewIndex, ViewCustomVisibility_t *pCustomVisibility );
	void			Draw();

	void			FireGameEvent( IGameEvent *event );

private:

	//int m_iRemoteViewIndex;
	C_BasePlayer *m_pRemotePlayer;
};

void CRemoteView::Setup( const CViewSetup &setup, int iRemoteViewIndex, ViewCustomVisibility_t *pCustomVisibility )
{
	//m_iRemoteViewIndex = iRemoteViewIndex;

	m_pRemotePlayer = UTIL_PlayerByIndex( PlayerIndexFromRemoteView( iRemoteViewIndex ) );

	Vector playerOrigin = m_pRemotePlayer->EyePosition();
	QAngle playerAngles = m_pRemotePlayer->EyeAngles();

	VisibleFogVolumeInfo_t fogInfo;
	if( g_pPortalRender->GetViewRecursionLevel() == 0 )
	{
		render->GetVisibleFogVolume( playerOrigin, &fogInfo );
	}
	else
	{
		render->GetVisibleFogVolume( g_pPortalRender->GetExitPortalFogOrigin(), &fogInfo );
	}
	
	WaterRenderInfo_t waterInfo;
	CViewRender::GetMainView()->DetermineWaterRenderInfo( fogInfo, waterInfo );

	VisOverrideData_t data;
	data.m_vecVisOrigin = playerOrigin;
	pCustomVisibility->ForceVisOverride( data );
	pCustomVisibility->AddVisOrigin( playerOrigin );

	BaseClass::Setup( setup, 0, false, fogInfo, waterInfo, pCustomVisibility );

	// Must come AFTER the setup

	origin = playerOrigin;
	angles = playerAngles;

	GetRemoteViewRenderBounds( iRemoteViewIndex, x, y, width, height );

	m_nUnscaledWidth = width;
	m_nUnscaledHeight = height;
	m_nUnscaledX = x;
	m_nUnscaledY = y;
}

extern void SetupCurrentView( const Vector &vecOrigin, const QAngle &angles, view_id_t viewID );

void CRemoteView::Draw()
{
	SetRenderingInRemoteView ( true );
	SetRemotePlayer( m_pRemotePlayer );
	
	CMatRenderContextPtr pRenderContext( materials );

	// Clear the depth buffer, otherwise the main view will draw over the remote view
	pRenderContext->ClearBuffers( false, true );
	
	unsigned int visFlags = 0;
	render->ViewSetupVisEx( false, 1, &origin, visFlags );

	render->Push3DView( (*this), 0, NULL, GetFrustum() );

	view_id_t oldViewId = CurrentViewID();
	SetupCurrentView( origin, angles, VIEW_REMOTE );

	BaseClass::Draw();
	
	SetupCurrentView( origin, angles, oldViewId );

	render->PopView( GetFrustum() );
	
	SetRenderingInRemoteView( false );
	SetRemotePlayer( NULL );
}

void AddRemoteViewScenesToView( CViewRender *pView, const CViewSetup &viewRender )
{
	if ( !ShouldUseRemoteViews() )
		return;

	for ( int i = 0; i < GetNumRemoteViews(); ++i )
	{
		if ( !ShouldUseRemoteView( i ) )
			continue;

		ViewCustomVisibility_t customVisibility;

		//CViewSetup backupSetup = *pView->GetViewSetup();

		CRemoteView *pRemoteView = new CRemoteView( pView );
		pRemoteView->Setup( viewRender, i, &customVisibility );
		pView->CopyViewFrom( *((CViewSetup*)pRemoteView) );

		pView->AddViewToScene( pRemoteView );
		
		//pView->CopyViewFrom( backupSetup );
		SafeRelease( pRemoteView );
	}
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


class CGlobalRemoteView : public CGameEventListener
{
public:
	CGlobalRemoteView();

	void FireGameEvent( IGameEvent *event );
};

CGlobalRemoteView::CGlobalRemoteView()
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

CGlobalRemoteView g_GlobalRemoteView;