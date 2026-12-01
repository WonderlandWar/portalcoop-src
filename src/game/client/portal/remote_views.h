#ifndef _REMOTE_VIEWS_H_
#define _REMOTE_VIEWS_H_

#define MAX_REMOTE_VIEWS 2

class CViewRender;

extern int GetNumRemoteViews( void );
extern void ResetNumRemoteViews( void );
extern void CalcNumRemoteViews( bool bRemoteViewPressed );

extern bool ShouldUseRemoteView( int iView );

extern void GetRemoteViewRenderBounds( int iView, int &x, int &y, int &width, int &height );
extern void GetRemoteViewOriginAndAngles( int iView, Vector &origin, QAngle &angles );

extern C_BasePlayer *FindRemotePlayer( int iView );
extern C_BasePlayer *GetRemotePlayer( void );
extern void SetRemotePlayer( C_BasePlayer *pRemotePlayer );

extern bool IsRenderingInRemoteView( void );
extern void SetRenderingInRemoteView( bool bIsRemoteView );

extern void DrawRemoteViewBackground( void );
extern void AddRemoteViewScenesToView( CViewRender *pView, const CViewSetup &viewRender );

#endif // _REMOTE_VIEWS_H_