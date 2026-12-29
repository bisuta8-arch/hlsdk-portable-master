#include "hud.h"
#include "hev_inspection.h"

extern cl_enginefunc_t gEngfuncs;

static int s_hevInspectionRequested = 0;
static float s_hevInspectionBlend = 0.0f;
static hev_inspection_section_t s_hevInspectionSection = HEV_INSPECTION_OVERVIEW;

static const char *HEVInspection_SectionName( hev_inspection_section_t section )
{
    switch( section )
    {
    case HEV_INSPECTION_HELMET: return "helmet";
    case HEV_INSPECTION_CHEST:  return "chest";
    case HEV_INSPECTION_ARMS:   return "arms";
    case HEV_INSPECTION_GLOVES: return "gloves";
    case HEV_INSPECTION_LEGS:   return "legs";
    case HEV_INSPECTION_BOOTS:  return "boots";
    case HEV_INSPECTION_OVERVIEW:
    default:                    return "full suit";
    }
}

void HEVInspection_Toggle( void )
{
    s_hevInspectionRequested = !s_hevInspectionRequested;

    gEngfuncs.Con_Printf( "HEV inspection: %s (%s)\n",
        s_hevInspectionRequested ? "enabled" : "disabled",
        HEVInspection_SectionName( s_hevInspectionSection ) );
}

void HEVInspection_SetSection( hev_inspection_section_t section )
{
    if( section < HEV_INSPECTION_OVERVIEW || section >= HEV_INSPECTION_SECTION_COUNT )
        section = HEV_INSPECTION_OVERVIEW;

    s_hevInspectionSection = section;
    s_hevInspectionRequested = 1;
    gEngfuncs.Con_Printf( "HEV inspection target: %s\n",
        HEVInspection_SectionName( s_hevInspectionSection ) );
}

hev_inspection_section_t HEVInspection_GetSection( void )
{
    return s_hevInspectionSection;
}

void HEVInspection_Reset( void )
{
    s_hevInspectionRequested = 0;
    s_hevInspectionBlend = 0.0f;
    s_hevInspectionSection = HEV_INSPECTION_OVERVIEW;
}

float HEVInspection_Update( float frametime )
{
    const float speed = 3.0f;
    const float step = ( frametime > 0.0f ? frametime : 0.0f ) * speed;
    const float target = s_hevInspectionRequested ? 1.0f : 0.0f;

    if( s_hevInspectionBlend < target )
    {
        s_hevInspectionBlend += step;
        if( s_hevInspectionBlend > target )
            s_hevInspectionBlend = target;
    }
    else if( s_hevInspectionBlend > target )
    {
        s_hevInspectionBlend -= step;
        if( s_hevInspectionBlend < target )
            s_hevInspectionBlend = target;
    }

    return s_hevInspectionBlend;
}

int HEVInspection_IsActive( void )
{
    return s_hevInspectionRequested || s_hevInspectionBlend > 0.05f;
}
