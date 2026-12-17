#ifndef _REMOVE_VIEWS_SHARED_H_
#define _REMOVE_VIEWS_SHARED_H_

#define MAX_REMOTE_VIEWS 3
#define MAX_REMOTE_VIEW_PLAYERS MAX_REMOTE_VIEWS+1

extern int GetNumRemoteViewPlayers( void );

extern bool ShouldUseRemoteViews( void );
extern bool ShouldUseRemoteViewForPlayer( int iPlayerIndex );

#endif // _REMOVE_VIEWS_SHARED_H_