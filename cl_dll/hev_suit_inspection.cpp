// HEV suit world-preview prototype.
// This is a temporary in-world preview; it does not yet provide an isolated UI viewport.
#include <string.h>

#include "hud.h"
#include "cl_util.h"
#include "entity_types.h"

static qboolean s_bSuitPreview = FALSE;
static struct model_s *s_pSuitModel = NULL;
static int s_iSuitModelIndex = 0;
static cl_entity_t s_SuitPreview;
static float s_flSuitYaw = 180.0f;
static float s_flSuitPitch = 0.0f;
static float s_flSuitDistance = 64.0f;

static void HEV_SuitInspection_RotateLeft( void ) { s_flSuitYaw -= 15.0f; }
static void HEV_SuitInspection_RotateRight( void ) { s_flSuitYaw += 15.0f; }
static void HEV_SuitInspection_PitchUp( void ) { s_flSuitPitch += 10.0f; if( s_flSuitPitch > 60.0f ) s_flSuitPitch = 60.0f; }
static void HEV_SuitInspection_PitchDown( void ) { s_flSuitPitch -= 10.0f; if( s_flSuitPitch < -60.0f ) s_flSuitPitch = -60.0f; }
static void HEV_SuitInspection_ZoomIn( void ) { s_flSuitDistance -= 8.0f; if( s_flSuitDistance < 32.0f ) s_flSuitDistance = 32.0f; }
static void HEV_SuitInspection_ZoomOut( void ) { s_flSuitDistance += 8.0f; if( s_flSuitDistance > 128.0f ) s_flSuitDistance = 128.0f; }
static void HEV_SuitInspection_ResetView( void ) { s_flSuitYaw = 180.0f; s_flSuitPitch = 0.0f; s_flSuitDistance = 64.0f; }

void HEV_SuitInspection_Toggle( void )
{
	if( !s_bSuitPreview )
	{
		s_pSuitModel = gEngfuncs.CL_LoadModel( "models/w_suit.mdl", &s_iSuitModelIndex );
		if( !s_pSuitModel )
		{
			gEngfuncs.Con_Printf( "HEV inspection: couldn't load models/w_suit.mdl\n" );
			return;
		}
		s_bSuitPreview = TRUE;
		HEV_SuitInspection_ResetView();
		gEngfuncs.pfnCenterPrint( "HEV SUIT PREVIEW\nLeft/right: rotate | up/down: tilt\nZoom: zoom_in / zoom_out\nClose: soulness_suit_inspect" );
		return;
	}

	s_bSuitPreview = FALSE;
	gEngfuncs.pfnCenterPrint( "HEV suit preview closed" );
}

void HEV_SuitInspection_CreateEntity( void )
{
	cl_entity_t *pPlayer;
	vec3_t viewAngles, forward, right, up;
	float yaw;

	if( !s_bSuitPreview )
		return;

	pPlayer = gEngfuncs.GetLocalPlayer();
	if( !pPlayer || !s_pSuitModel )
		return;

	gEngfuncs.GetViewAngles( viewAngles );
	gEngfuncs.pfnAngleVectors( viewAngles, forward, right, up );

	// Place the model in front of the player as a first integration test.
	s_SuitPreview = *pPlayer;
	s_SuitPreview.player = 0;
	s_SuitPreview.model = s_pSuitModel;
	s_SuitPreview.curstate.modelindex = s_iSuitModelIndex;
	s_SuitPreview.origin[0] = pPlayer->origin[0] + forward[0] * s_flSuitDistance + right[0] * 12.0f + up[0] * 8.0f;
	s_SuitPreview.origin[1] = pPlayer->origin[1] + forward[1] * s_flSuitDistance + right[1] * 12.0f + up[1] * 8.0f;
	s_SuitPreview.origin[2] = pPlayer->origin[2] + forward[2] * s_flSuitDistance + right[2] * 12.0f + up[2] * 8.0f;
	VectorCopy( s_SuitPreview.origin, s_SuitPreview.curstate.origin );

	yaw = s_flSuitYaw;
	s_SuitPreview.angles[0] = s_flSuitPitch;
	s_SuitPreview.angles[1] = yaw;
	s_SuitPreview.angles[2] = 0.0f;
	VectorCopy( s_SuitPreview.angles, s_SuitPreview.curstate.angles );

	gEngfuncs.CL_CreateVisibleEntity( ET_NORMAL, &s_SuitPreview );
}

void HEV_SuitInspection_Init( void )
{
	gEngfuncs.pfnAddCommand( "soulness_suit_inspect", HEV_SuitInspection_Toggle );
	gEngfuncs.pfnAddCommand( "soulness_suit_left", HEV_SuitInspection_RotateLeft );
	gEngfuncs.pfnAddCommand( "soulness_suit_right", HEV_SuitInspection_RotateRight );
	gEngfuncs.pfnAddCommand( "soulness_suit_up", HEV_SuitInspection_PitchUp );
	gEngfuncs.pfnAddCommand( "soulness_suit_down", HEV_SuitInspection_PitchDown );
	gEngfuncs.pfnAddCommand( "soulness_suit_zoom_in", HEV_SuitInspection_ZoomIn );
	gEngfuncs.pfnAddCommand( "soulness_suit_zoom_out", HEV_SuitInspection_ZoomOut );
	gEngfuncs.pfnAddCommand( "soulness_suit_reset_view", HEV_SuitInspection_ResetView );
}
