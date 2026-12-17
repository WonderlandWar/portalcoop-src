#include "cbase.h"
#include "remote_views_shared.h"
#include "portal_shareddefs.h"
#include "portal_gamerules.h"
#ifdef CLIENT_DLL
#include "c_playerresource.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar pcoop_require_all_players;

int GetNumRemoteViewPlayers( void )
{
	if ( pcoop_require_all_players.GetBool() )
	{
		return GetRequiredPlayers();
	}

	return gpGlobals->maxClients;
}

bool ShouldUseRemoteViews( void )
{
	if ( !PortalGameRules() || PortalGameRules()->IsGamePaused() )
	{
		return false;
	}

	//if ( gpGlobals->maxClients == 1 ) // No singleplayer support
	//	return false;

	if ( GetNumRemoteViewPlayers() > MAX_REMOTE_VIEW_PLAYERS )
		return false;

	return true;
}

bool ShouldUseRemoteViewForPlayer( int iPlayerIndex )
{
#ifdef CLIENT_DLL
	if ( !g_PR->IsConnected( iPlayerIndex ) )
	{
		return false;
	}
#endif
	CBasePlayer *pPlayer = UTIL_PlayerByIndex( iPlayerIndex );
	
	if ( !pPlayer )
	{
		return false;
	}

#ifndef CLIENT_DLL
	if ( !pPlayer->IsConnected() )
	{
		return false;
	}
#endif

	if ( pPlayer->IsObserver() )
	{
		return false;
	}

	return true;
}