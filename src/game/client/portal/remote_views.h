#ifndef _REMOTE_VIEWS_H_
#define _REMOTE_VIEWS_H_

extern int GetNumRemoteViews( void );
extern void ResetNumRemoteViews( void );
extern void CalcNumRemoteViews( bool bRemoteViewPressed );

extern bool ShouldUseRemoteView( StereoEye_t iView );

extern void GetRemoteViewRenderBounds( StereoEye_t iView, int &x, int &y, int &width, int &height );
extern void GetRemoteViewOriginAndAngles( StereoEye_t iView, Vector &origin, QAngle &angles );

extern C_BasePlayer *FindRemotePlayer( StereoEye_t iView );
extern C_BasePlayer *GetRemotePlayer( void );
extern void SetRemotePlayer( C_BasePlayer *pRemotePlayer );

extern bool IsRenderingInRemoteView( void );
extern void SetRenderingInRemoteView( bool bIsRemoteView );

extern void DrawRemoteViewBackground( void );

#endif // _REMOTE_VIEWS_H_