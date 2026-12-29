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

void HEV_SuitInspection_Toggle( void )
{
	if( !s_bSuitPreview )
	{
		s_pSuitModel = gEngfuncs.CL_LoadModel( "models/w_suit.mdl", &s_iSuitModelIndex );
		if( !s_pSuitModel )
		{
			gEngfuncs.Con_Printf( "HEV inspection: couldn't load models/w_suit.mdl\\n" );
			return;
		}
		s_bSuitPreview = TRUE;
		gEngfuncs.pfnCenterPrint( "HEV SUIT PREVIEW\\nUse soulness_suit_inspect again to close" );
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
	s_SuitPreview.origin[0] = pPlayer->origin[0] + forward[0] * 64.0f;
	s_SuitPreview.origin[1] = pPlayer->origin[1] + forward[1] * 64.0f;
	s_SuitPreview.origin[2] = pPlayer->origin[2] + forward[2] * 64.0f - 12.0f;
	VectorCopy( s_SuitPreview.origin, s_SuitPreview.curstate.origin );

	yaw = gEngfuncs.GetClientTime() * 45.0f;
	s_SuitPreview.angles[0] = 0.0f;
	s_SuitPreview.angles[1] = yaw;
	s_SuitPreview.angles[2] = 0.0f;
	VectorCopy( s_SuitPreview.angles, s_SuitPreview.curstate.angles );

	gEngfuncs.CL_CreateVisibleEntity( ET_NORMAL, &s_SuitPreview );
}

void HEV_SuitInspection_Init( void )
{
	gEngfuncs.pfnAddCommand( "soulness_suit_inspect", HEV_SuitInspection_Toggle );
}
