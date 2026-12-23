//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#ifndef PORTAL_PLAYER_H
#define PORTAL_PLAYER_H
#pragma once

class CPortal_Player;

#include "player.h"
#include "portal_playeranimstate.h"
#include "hl2_playerlocaldata.h"
#include "hl2_player.h"
#include "simtimer.h"
#include "soundenvelope.h"
#include "portal_player_shared.h"
#include "prop_portal.h"
#include "weapon_portalbase.h"
#include "in_buttons.h"
#include "func_liquidportal.h"
#include "ai_speech.h"			// For expresser host
#include "trigger_tractorbeam.h"

#define PINGTIME 3.0

class CEntityPortalledNetworkMessage
{
public:
	DECLARE_CLASS_NOBASE( CEntityPortalledNetworkMessage );

	CEntityPortalledNetworkMessage( void );

	CHandle<CBaseEntity> m_hEntity;
	CHandle<CProp_Portal> m_hPortal;
	float m_fTime;
	bool m_bForcedDuck;
	uint32 m_iMessageCount;
};

struct PortalGunSpawnInfo_t
{
	PortalGunSpawnInfo_t()
	{
		m_bSpawnWithPortalgun = false;
		m_bCanFirePortal1 = true;
		m_bCanFirePortal2 = true;
	}

	bool m_bSpawnWithPortalgun;
	bool m_bCanFirePortal1;
	bool m_bCanFirePortal2;
};

class CInfoPlayerPortalCoop : public CPointEntity
{
public:
	DECLARE_CLASS(CInfoPlayerPortalCoop, CPointEntity);
	DECLARE_DATADESC();

	void PlayerSpawned( CBasePlayer *pPlayer );

	bool CanSpawnOnMe( CBasePlayer *pPlayer );

	void VisualizeThink( void );
	
	bool m_bSpawnWithPortalgun;
	int m_iPortalgunType;
	int m_iValidPlayerIndex;

	//Outputs

	COutputEvent m_OnPlayerSpawned;

	// Inputs
	
	void InputEnablePortalgunSpawn( inputdata_t &inputdata )	{ m_bSpawnWithPortalgun = true; }
	void InputDisablePortalgunSpawn( inputdata_t &inputdata )	{ m_bSpawnWithPortalgun = false; }
	
	void InputSetPortalgunType( inputdata_t &inputdata )		{ m_iPortalgunType = inputdata.value.Int(); }
	void InputSetPlayer( inputdata_t &inputdata )				{ m_iValidPlayerIndex = inputdata.value.Int(); }
};

class CWeaponPortalgun;

//=============================================================================
// >> Portal_Player
//=============================================================================
class CPortal_Player : public CAI_ExpresserHost<CHL2_Player> 
{
public:
	DECLARE_CLASS( CPortal_Player, CHL2_Player );

	CPortal_Player();
	~CPortal_Player( void );
	
	static CPortal_Player *CreatePlayer( const char *className, edict_t *ed )
	{
		CPortal_Player::s_PlayerEdict = ed;
		return (CPortal_Player*)CreateEntityByName( className );
	}

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void CreateSounds( void );
	virtual void StopLoopingSounds( void );
	virtual void Spawn( void );
	virtual void OnRestore( void );
	
	virtual void OnPause( void ) OVERRIDE;
	virtual void OnUnPause( float flAddedTime ) OVERRIDE;

	virtual void NotifySystemEvent( CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params );

	virtual void PostThink( void );
	virtual void PreThink( void );
	virtual void PlayerDeathThink( void );
	
	virtual void CreateCorpse( void ) { }
	
	CNetworkVar (bool, m_bHasSprintDevice);
	CNetworkVar (bool, m_bSprintEnabled);
	
	void UpdatePortalPlaneSounds( void );
	void UpdateWooshSounds( void );

	Activity TranslateActivity( Activity ActToTranslate, bool *pRequired = NULL );
	virtual void Teleport( const Vector *newPosition, const QAngle *newAngles, const Vector *newVelocity );

	//Activity TranslateTeamActivity( Activity ActToTranslate );

	virtual void SetAnimation( PLAYER_ANIM playerAnim );

	virtual CAI_Expresser* GetExpresser( void );

	virtual void PlayerRunCommand(CUserCmd *ucmd, IMoveHelper *moveHelper);
	
	// Transmit ragdolls to everyone.
	virtual int UpdateTransmitState()
	{
		return SetTransmitState(FL_EDICT_ALWAYS);
	}
	
	virtual bool ClientCommand( const CCommand &args );
	virtual void CreateViewModel( int viewmodelindex = 0 );
	virtual bool BecomeRagdollOnClient( const Vector &force );
	virtual int	OnTakeDamage( const CTakeDamageInfo &inputInfo );
	virtual int	OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual	bool ShouldCollide( int collisionGroup, int contentsMask ) const;
	virtual bool WantsLagCompensationOnEntity( const CBasePlayer *pPlayer, const CUserCmd *pCmd, const CBitVec<MAX_EDICTS> *pEntityTransmitBits ) const;
	virtual void FireBullets ( const FireBulletsInfo_t &info );
	virtual bool Weapon_Switch( CBaseCombatWeapon *pWeapon, int viewmodelindex = 0);
	virtual void Weapon_Equip( CBaseCombatWeapon *pWeapon );
	virtual	void Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget /* = NULL */, const Vector *pVelocity /* = NULL */ );
	virtual bool BumpWeapon( CBaseCombatWeapon *pWeapon );
	virtual void ShutdownUseEntity( void );
	bool WantsToBeObserver();

	virtual void VPhysicsShadowUpdate( IPhysicsObject *pPhysics );

	//virtual bool StartReplayMode( float fDelay, float fDuration, int iEntity  );
	//virtual void StopReplayMode();
 	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void Jump( void );

	bool UseFoundEntity( CBaseEntity *pUseEntity );
	CBaseEntity* FindUseEntity( void );
	CBaseEntity* FindUseEntityThroughPortal( void );

	virtual bool PlayerUse( void );
	//virtual bool StartObserverMode( int mode );
	virtual void GetStepSoundVelocities( float *velwalk, float *velrun );
	virtual void PlayStepSound( Vector &vecOrigin, surfacedata_t *psurface, float fvol, bool force );
	virtual void UpdateOnRemove( void );

	virtual void SetupVisibility( CBaseEntity *pViewEntity, unsigned char *pvs, int pvssize );
	virtual void UpdatePortalViewAreaBits( unsigned char *pvs, int pvssize );
	
	QAngle GetAnimEyeAngles( void ) { return m_angEyeAngles.Get(); }

	Vector GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget = NULL );

	void CheatImpulseCommands( int iImpulse );
	void CreateRagdollEntity( const CTakeDamageInfo &info );
	void GiveAllItems( void );
	void GiveDefaultItems( void );

	void NoteWeaponFired( void );

	void ResetAnimation( void );

	void SetPlayerModel( void );

	int	GetPlayerConcept( void );
	void UpdateExpression ( void );
	void ClearExpression ( void );
	
	void NetworkPortalTeleportation( CBaseEntity *pOther, CProp_Portal *pPortal, float fTime, bool bForcedDuck );

	//encoding these messages directly in the player to ensure it's received in sync with the corresponding entity post-teleport update
	//each player has their own copy of the buffer that is only sent to them
	CUtlVector<CEntityPortalledNetworkMessage> m_EntityPortalledNetworkMessages; 
	enum 
	{
		MAX_ENTITY_PORTALLED_NETWORK_MESSAGES = 32,
	};
	CNetworkVar( uint32, m_iEntityPortalledNetworkMessageCount ); //always ticks up by one per add
	
	void ForceDuckThisFrame( Vector origin, Vector velocity );
	void UnDuck ( void );
	inline void ForceJumpThisFrame( void ) { ForceButtons( IN_JUMP ); }

	void DoAnimationEvent( PlayerAnimEvent_t event, int nData );
	void SetupBones( matrix3x4_t *pBoneToWorld, int boneMask );

	// physics interactions
	virtual void PickupObject(CBaseEntity *pObject, bool bLimitMassAndSize );
	virtual void ForceDropOfCarriedPhysObjects( CBaseEntity *pOnlyIfHoldingThis );

	void ToggleHeldObjectOnOppositeSideOfPortal( void ) { m_bHeldObjectOnOppositeSideOfPortal = !m_bHeldObjectOnOppositeSideOfPortal; }
	void SetHeldObjectOnOppositeSideOfPortal( bool p_bHeldObjectOnOppositeSideOfPortal ) { m_bHeldObjectOnOppositeSideOfPortal = p_bHeldObjectOnOppositeSideOfPortal; }
	bool IsHeldObjectOnOppositeSideOfPortal( void ) { return m_bHeldObjectOnOppositeSideOfPortal; }
	CProp_Portal *GetHeldObjectPortal( void ) { return m_hHeldObjectPortal; }
	void SetHeldObjectPortal( CProp_Portal *pPortal ) { m_hHeldObjectPortal = pPortal; }

	void SetStuckOnPortalCollisionObject( void ) { m_bStuckOnPortalCollisionObject = true; }

	CWeaponPortalBase* GetActivePortalWeapon() const;
	
	void SetNeuroToxinDamageTime( float fCountdownSeconds ) { m_fNeuroToxinDamageTime = gpGlobals->curtime + fCountdownSeconds; }
	
	virtual void ApplyPortalTeleportation( const CProp_Portal *pEnteredPortal, CMoveData *pMove ); 
	
	Vector m_vecTotalBulletForce;	//Accumulator for bullet force in a single frame

	CNetworkVar(bool, m_bSilentDropAndPickup);

	// Tracks our ragdoll entity.
	CNetworkHandle( CBaseEntity, m_hRagdoll );	// networked entity handle

	void SuppressCrosshair( bool bState ) { m_bSuppressingCrosshair = bState; }
	bool IsSuppressingCrosshair() { return m_bSuppressingCrosshair; }

	// In multiplayer, last time we used a coop ping to draw our partner's attention
	CNetworkVar(float, m_flLastPingTime);

	CProp_Portal *m_pPrimaryPortal;
	CProp_Portal *m_pSecondaryPortal;

	PortalGunSpawnInfo_t m_PortalGunSpawnInfo;

	void SetLookingForUseEntity( bool bLookingForUseEntity ) { m_bLookingForUseEntity = bLookingForUseEntity; }
	void SetLookForUseEntity( bool bLookForUseEntity ) { m_bLookForUseEntity = bLookForUseEntity; }

	CNetworkHandle( CProp_Portal, m_hHeldObjectPortal );	// networked entity handle

	bool m_bPortalFunnel;
	bool m_bForceBumpWeapon;


	float m_fTimeLastHurt;
	bool  m_bIsRegenerating;		// Is the player currently regaining health

	bool m_bIntersectingPortalPlane;
	bool m_bStuckOnPortalCollisionObject;	

	CNetworkQAngle( m_angEyeAngles );

	bool m_bWasPaused;

private:

	bool m_bLookingForUseEntity;
	bool m_bLookForUseEntity;
	float m_flLookForUseEntityTime;

	
	virtual CAI_Expresser* CreateExpresser( void );

	CSoundPatch		*m_pWooshSound;

	CPortalPlayerAnimState*   m_PlayerAnimState;
	
	int m_iLastWeaponFireUsercmd;
	CNetworkVar( int, m_iSpawnInterpCounter );
	CNetworkVar( bool, m_bSuppressingCrosshair );

	CNetworkVar( bool, m_bIsListenServerHost )

	CNetworkVar(bool, m_bHeldObjectOnOppositeSideOfPortal);

	float m_fNeuroToxinDamageTime;
			
	CAI_Expresser				*m_pExpresser;
	string_t					m_iszExpressionScene;
	EHANDLE						m_hExpressionSceneEnt;
	float						m_flExpressionLoopTime;
	
	CNetworkHandle( CTrigger_TractorBeam, m_hTractorBeam )
    int m_nTractorBeamCount;
	
	struct RecentPortalTransform_t
	{
		int command_number;
		CHandle<CProp_Portal> Portal;
		matrix3x4_t matTransform;
	};

	CUtlVector<RecentPortalTransform_t> m_PendingPortalTransforms; //portal transforms we've sent to the client but they have not yet acknowledged, needed for some input fixup

public:
	
	bool m_bCatapulted;

	CNetworkVector( m_vecAnimStateBaseVelocity );
	
	CNetworkVar( bool, m_bPitchReorientation );

	CNetworkHandle( CProp_Portal, m_hPortalEnvironment ); //if the player is in a portal environment, this is the associated portal
	CNetworkHandle( CFunc_LiquidPortal, m_hSurroundingLiquidPortal ); //if the player is standing in a liquid portal, this will point to it

	void InputDoPingHudHint(inputdata_t &inputdata);
	
	// Coop ping effect
	void	PlayCoopPingEffect( void );
	bool	PingChildrenOfEntity( CBaseEntity *pEntity, const Vector &vColor, bool &bShouldCreateCrosshair, bool bParent );

	friend class CProp_Portal;
	
	virtual CBaseEntity* EntSelectSpawnPoint( void ) OVERRIDE;

#ifdef PORTAL_MP
public:
	void PickTeam( void );
#endif
		
	void SetInTractorBeam( CTrigger_TractorBeam *pTractorBeam );
	void SetLeaveTractorBeam( CTrigger_TractorBeam *pTractorBeam, bool bKeepFloating );
	CTrigger_TractorBeam* GetTractorBeam( void ) const { return m_hTractorBeam.Get(); }
};

inline CPortal_Player *ToPortalPlayer( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->IsPlayer() )
		return NULL;

	return static_cast<CPortal_Player*>( pEntity );
}

inline CPortal_Player *GetPortalPlayer( int iPlayerIndex )
{
	return static_cast<CPortal_Player*>( UTIL_PlayerByIndex( iPlayerIndex ) );
}

#endif //PORTAL_PLAYER_H
