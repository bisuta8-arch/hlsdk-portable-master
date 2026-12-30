// HEV suit inspection model for the optional Xash3D isolated viewport.
#include <string.h>

#include "hud.h"
#include "cl_util.h"
#include "entity_types.h"
#include "../common/ref_params.h"

static qboolean s_bSuitPreview = FALSE;
static struct model_s *s_pSuitModel = NULL;
static int s_iSuitModelIndex = 0;
static cl_entity_t s_SuitPreview;
static float s_flSuitYaw = 180.0f;
static float s_flSuitPitch = 0.0f;
static float s_flSuitDistance = 128.0f;
static int s_iSuitInspectionModelType = 0; // 0 = HEV suit, 1 = live first-person viewmodel

static void HEV_SuitInspection_RotateLeft( void ) { s_flSuitYaw -= 15.0f; }
static void HEV_SuitInspection_RotateRight( void ) { s_flSuitYaw += 15.0f; }
static void HEV_SuitInspection_PitchUp( void ) { s_flSuitPitch += 10.0f; if( s_flSuitPitch > 60.0f ) s_flSuitPitch = 60.0f; }
static void HEV_SuitInspection_PitchDown( void ) { s_flSuitPitch -= 10.0f; if( s_flSuitPitch < -60.0f ) s_flSuitPitch = -60.0f; }
static void HEV_SuitInspection_ZoomIn( void ) { s_flSuitDistance -= 8.0f; if( s_flSuitDistance < 72.0f ) s_flSuitDistance = 72.0f; }
static void HEV_SuitInspection_ZoomOut( void ) { s_flSuitDistance += 8.0f; if( s_flSuitDistance > 256.0f ) s_flSuitDistance = 256.0f; }
static void HEV_SuitInspection_ResetView( void ) { s_flSuitYaw = 180.0f; s_flSuitPitch = 0.0f; s_flSuitDistance = 128.0f; }

static void HEV_SuitInspection_ToggleModelType( void )
{
	if( !s_bSuitPreview )
	{
		gEngfuncs.Con_Printf( "Open the HEV inspection first: soulness_suit_inspect\\n" );
		return;
	}

	s_iSuitInspectionModelType = !s_iSuitInspectionModelType;
	if( s_iSuitInspectionModelType )
		gEngfuncs.pfnCenterPrint( "FIRST-PERSON VIEWMODEL INSPECTION\\nShowing the currently equipped v_*.mdl model\\nUse soulness_suit_inspect_viewmodel to switch back" );
	else
		gEngfuncs.pfnCenterPrint( "HEV SUIT INSPECTION\\nShowing the full suit model" );
}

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

static qboolean HEV_SuitInspection_UpdateEntity( void )
{
	cl_entity_t *pPlayer;
	cl_entity_t *pViewModel;

	if( !s_bSuitPreview )
		return FALSE;

	pPlayer = gEngfuncs.GetLocalPlayer();
	if( !pPlayer )
		return FALSE;

	// The renderer reads its live view entity for model_type 1. Validate it
	// here as well, but do not replace it with the HEV suit preview entity.
	if( s_iSuitInspectionModelType == 1 )
	{
		pViewModel = gEngfuncs.GetViewModel();
		return ( pViewModel && pViewModel->model ) ? TRUE : FALSE;
	}

	if( !s_pSuitModel )
		return FALSE;

	// Keep a private entity for the renderer; never add it to the world list.
	s_SuitPreview = *pPlayer;
	s_SuitPreview.player = 0;
	s_SuitPreview.model = s_pSuitModel;
	s_SuitPreview.curstate.modelindex = s_iSuitModelIndex;
	s_SuitPreview.curstate.movetype = MOVETYPE_NONE;
	s_SuitPreview.curstate.rendermode = kRenderNormal;
	s_SuitPreview.curstate.renderfx = kRenderFxNone;
	s_SuitPreview.curstate.renderamt = 255;
	s_SuitPreview.curstate.scale = 1.0f;
	s_SuitPreview.curstate.sequence = 0;
	s_SuitPreview.curstate.frame = 0;
	s_SuitPreview.curstate.framerate = 1.0f;
	s_SuitPreview.curstate.animtime = gpGlobals->time;

	s_SuitPreview.origin[0] = s_SuitPreview.origin[1] = s_SuitPreview.origin[2] = 0.0f;
	s_SuitPreview.curstate.origin[0] = s_SuitPreview.curstate.origin[1] = s_SuitPreview.curstate.origin[2] = 0.0f;
	s_SuitPreview.angles[0] = s_flSuitPitch;
	s_SuitPreview.angles[1] = s_flSuitYaw;
	s_SuitPreview.angles[2] = 0.0f;
	VectorCopy( s_SuitPreview.angles, s_SuitPreview.curstate.angles );
	return TRUE;
}

extern "C"
{
void DLLEXPORT HUD_GetHEVInspectionParams( hev_inspection_params_t *params )
{
	if( !params )
		return;

	memset( params, 0, sizeof( *params ));
	if( !s_bSuitPreview )
		return;

	if( s_iSuitInspectionModelType == 0 && !s_pSuitModel )
		return;

	if( !HEV_SuitInspection_UpdateEntity() )
		return;

	params->active = TRUE;
	params->model_type = s_iSuitInspectionModelType;
	params->entity = &s_SuitPreview;
	params->yaw = s_flSuitYaw;
	params->pitch = s_flSuitPitch;
	params->distance = s_flSuitDistance;
}
}

void HEV_SuitInspection_Init( void )
{
	// Do not retain a model pointer across client/map reinitialization.
	s_bSuitPreview = FALSE;
	s_iSuitInspectionModelType = 0;
	s_pSuitModel = NULL;
	s_iSuitModelIndex = 0;
	memset( &s_SuitPreview, 0, sizeof( s_SuitPreview ));
	HEV_SuitInspection_ResetView();

	gEngfuncs.pfnAddCommand( "soulness_suit_inspect", HEV_SuitInspection_Toggle );
	gEngfuncs.pfnAddCommand( "soulness_suit_inspect_viewmodel", HEV_SuitInspection_ToggleModelType );
	gEngfuncs.pfnAddCommand( "soulness_suit_left", HEV_SuitInspection_RotateLeft );
	gEngfuncs.pfnAddCommand( "soulness_suit_right", HEV_SuitInspection_RotateRight );
	gEngfuncs.pfnAddCommand( "soulness_suit_up", HEV_SuitInspection_PitchUp );
	gEngfuncs.pfnAddCommand( "soulness_suit_down", HEV_SuitInspection_PitchDown );
	gEngfuncs.pfnAddCommand( "soulness_suit_zoom_in", HEV_SuitInspection_ZoomIn );
	gEngfuncs.pfnAddCommand( "soulness_suit_zoom_out", HEV_SuitInspection_ZoomOut );
	gEngfuncs.pfnAddCommand( "soulness_suit_reset_view", HEV_SuitInspection_ResetView );
}
