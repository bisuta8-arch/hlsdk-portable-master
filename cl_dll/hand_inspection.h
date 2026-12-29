#pragma once

// Soulness first-person hand inspection modes.
// Model-specific poses and animations will be added once suitable viewmodel
// assets are available.
typedef enum hand_inspection_mode_e
{
    HAND_INSPECTION_BOTH = 0,
    HAND_INSPECTION_LEFT,
    HAND_INSPECTION_RIGHT,
    HAND_INSPECTION_FINGERS,
    HAND_INSPECTION_SLEEVES
} hand_inspection_mode_t;

void HandInspection_Toggle( void );
void HandInspection_SetMode( hand_inspection_mode_t mode );
hand_inspection_mode_t HandInspection_GetMode( void );
void HandInspection_Reset( void );
float HandInspection_Update( float frametime );
int HandInspection_IsActive( void );
