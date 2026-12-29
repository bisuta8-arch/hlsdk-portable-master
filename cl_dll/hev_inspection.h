#pragma once

// Soulness HEV suit inspection state.
// This module organizes inspection targets and transition state. It does not
// create model animations; those require suitable HEV viewmodel assets.

typedef enum hev_inspection_section_e
{
    HEV_INSPECTION_OVERVIEW = 0,
    HEV_INSPECTION_HELMET,
    HEV_INSPECTION_CHEST,
    HEV_INSPECTION_ARMS,
    HEV_INSPECTION_GLOVES,
    HEV_INSPECTION_LEGS,
    HEV_INSPECTION_BOOTS,
    HEV_INSPECTION_SECTION_COUNT
} hev_inspection_section_t;

void HEVInspection_Toggle( void );
void HEVInspection_SetSection( hev_inspection_section_t section );
hev_inspection_section_t HEVInspection_GetSection( void );
void HEVInspection_Reset( void );
float HEVInspection_Update( float frametime );
int HEVInspection_IsActive( void );
