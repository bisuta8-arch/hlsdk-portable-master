#include "hud.h"
#include "hand_inspection.h"

extern cl_enginefunc_t gEngfuncs;

static int s_handInspectionRequested = 0;
static float s_handInspectionBlend = 0.0f;
static hand_inspection_mode_t s_handInspectionMode = HAND_INSPECTION_BOTH;

static const char *HandInspection_ModeName( hand_inspection_mode_t mode )
{
    switch( mode )
    {
    case HAND_INSPECTION_LEFT:     return "left hand";
    case HAND_INSPECTION_RIGHT:    return "right hand";
    case HAND_INSPECTION_FINGERS:  return "fingers";
    case HAND_INSPECTION_SLEEVES:  return "sleeves";
    case HAND_INSPECTION_BOTH:
    default:                       return "both hands";
    }
}

void HandInspection_Toggle( void )
{
    s_handInspectionRequested = !s_handInspectionRequested;

    if( s_handInspectionRequested )
        gEngfuncs.Con_Printf( "Hand inspection: enabled (%s)\\n", HandInspection_ModeName( s_handInspectionMode ) );
    else
        gEngfuncs.Con_Printf( "Hand inspection: disabled\\n" );
}

void HandInspection_SetMode( hand_inspection_mode_t mode )
{
    if( mode < HAND_INSPECTION_BOTH || mode > HAND_INSPECTION_SLEEVES )
        mode = HAND_INSPECTION_BOTH;

    s_handInspectionMode = mode;
    s_handInspectionRequested = 1;
    gEngfuncs.Con_Printf( "Hand inspection: %s\\n", HandInspection_ModeName( s_handInspectionMode ) );
}

hand_inspection_mode_t HandInspection_GetMode( void )
{
    return s_handInspectionMode;
}

void HandInspection_Reset( void )
{
    s_handInspectionRequested = 0;
    s_handInspectionBlend = 0.0f;
    s_handInspectionMode = HAND_INSPECTION_BOTH;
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
