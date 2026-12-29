#include "hud.h"
#include "hand_inspection.h"

extern cl_enginefunc_t gEngfuncs;

static int s_handInspectionRequested = 0;
static float s_handInspectionBlend = 0.0f;

void HandInspection_Toggle( void )
{
    s_handInspectionRequested = !s_handInspectionRequested;
    gEngfuncs.Con_Printf( s_handInspectionRequested ? "Hand inspection: enabled\\n" : "Hand inspection: disabled\\n" );
}

void HandInspection_Reset( void )
{
    s_handInspectionRequested = 0;
    s_handInspectionBlend = 0.0f;
}

float HandInspection_Update( float frametime )
{
    const float speed = 4.0f;
    const float step = ( frametime > 0.0f ? frametime : 0.0f ) * speed;
    const float target = s_handInspectionRequested ? 1.0f : 0.0f;

    if( s_handInspectionBlend < target )
    {
        s_handInspectionBlend += step;
        if( s_handInspectionBlend > target ) s_handInspectionBlend = target;
    }
    else if( s_handInspectionBlend > target )
    {
        s_handInspectionBlend -= step;
        if( s_handInspectionBlend < target ) s_handInspectionBlend = target;
    }

    return s_handInspectionBlend;
}

int HandInspection_IsActive( void )
{
    return s_handInspectionRequested || s_handInspectionBlend > 0.05f;
}
