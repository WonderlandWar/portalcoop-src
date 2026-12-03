#include "cbase.h"
#include "portal_shareddefs.h"
#include "portal_gamerules.h"
#ifdef CLIENT_DLL
#include "c_playerresource.h"
#endif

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

	const int max_supported_remote_view_players = 4; // 'this number' - 1 = 'the number of remote views supported'
	
	if ( GetNumRemoteViewPlayers() > max_supported_remote_view_players )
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