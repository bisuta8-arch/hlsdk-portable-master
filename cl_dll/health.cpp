/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//
// Health.cpp
//
// implementation of CHudHealth class
//

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include <string.h>

#include "mobility_int.h"

DECLARE_MESSAGE( m_Health, Health )
DECLARE_MESSAGE( m_Health, Damage )

#define PAIN_NAME "sprites/%d_pain.spr"
#define DAMAGE_NAME "sprites/%d_dmg.spr"

int giDmgHeight, giDmgWidth;

// -----------------------------------------------------------------------------
// Immersive player heartbeat
// Uses the existing GoldSrc client sound API; no engine-side audio changes are
// required. Provide player/heartbeat.wav (or set cl_heartbeat_sound).
// -----------------------------------------------------------------------------
static float g_flHeartbeatNextBeat = 0.0f;
static float g_flHeartbeatDamageUntil = 0.0f;
static float g_flPainEffectUntil = 0.0f;
static float g_flPainEffectStrength = 0.0f;

static void HUD_HeartbeatReset( void )
{
	g_flHeartbeatNextBeat = 0.0f;
	g_flHeartbeatDamageUntil = 0.0f;
	g_flPainEffectUntil = 0.0f;
	g_flPainEffectStrength = 0.0f;
}

static void HUD_HeartbeatPlaySound( const char *sound, float volume, float bpm )
{
	// Xash3D exposes pitch-controlled playback through its extended client API.
	// Keep the classic GoldSrc sound call as the compatibility fallback.
	if( IsXashFWGS() && gEngfuncs.pfnPlaySoundByNameAtPitch )
	{
		int pitch = (int)( 100.0f + ( bpm - 62.0f ) * 0.35f );
		if( pitch < 90 ) pitch = 90;
		if( pitch > 130 ) pitch = 130;
		gEngfuncs.pfnPlaySoundByNameAtPitch( sound, volume, pitch );
	}
	else
	{
		PlaySound( sound, volume );
	}
}

static void HUD_HeartbeatThink( int playerHealth )
{
	if( gEngfuncs.pfnGetCvarFloat( "cl_heartbeat" ) < 0.5f ||
		!( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) ) ||
		playerHealth <= 0 )
	{
		g_flHeartbeatNextBeat = 0.0f;
		return;
	}

	float now = gHUD.m_flTime;
	float health = (float)playerHealth;
	if( health > 100.0f ) health = 100.0f;
	if( health < 0.0f ) health = 0.0f;

	float minHealth = gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_min_health" );
	if( minHealth < 1.0f ) minHealth = 1.0f;
	if( minHealth > 100.0f ) minHealth = 100.0f;

	// A calm 62 BPM rises smoothly as health falls, with a stronger critical
	// response below the configurable threshold.
	float bpm = 62.0f + ( 100.0f - health ) * 0.62f;
	if( health <= minHealth )
		bpm += 18.0f;
	if( gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_damage_boost" ) >= 0.5f &&
		now < g_flHeartbeatDamageUntil )
		bpm += 32.0f;
	if( bpm > 150.0f ) bpm = 150.0f;
	if( bpm < 55.0f ) bpm = 55.0f;

	float interval = 60.0f / bpm;
	if( g_flHeartbeatNextBeat <= 0.0f )
		g_flHeartbeatNextBeat = now + 0.15f;

	if( now >= g_flHeartbeatNextBeat )
	{
		const char *sound = gEngfuncs.pfnGetCvarString( "cl_heartbeat_sound" );
		float volume = gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_volume" );
		if( volume < 0.0f ) volume = 0.0f;
		if( volume > 1.0f ) volume = 1.0f;
		float severity = ( 100.0f - health ) / 100.0f;
		volume *= 0.55f + severity * 0.45f;

		if( sound && sound[0] )
			HUD_HeartbeatPlaySound( sound, volume, bpm );
		g_flHeartbeatNextBeat = now + interval;
	}
}

static void HUD_HeartbeatDrawPulse( float flTime )
{
	float painFade = 0.0f;
	if( gEngfuncs.pfnGetCvarFloat( "cl_pain_effect" ) >= 0.5f &&
		flTime < g_flPainEffectUntil )
	{
		float duration = 0.85f;
		painFade = ( g_flPainEffectUntil - flTime ) / duration;
		if( painFade < 0.0f ) painFade = 0.0f;
		if( painFade > 1.0f ) painFade = 1.0f;
		painFade = painFade * painFade;
	}

	// The damage flash is independent of the HEV suit and heartbeat toggle.
	if( painFade > 0.0f )
	{
		float painScale = gEngfuncs.pfnGetCvarFloat( "cl_pain_intensity" );
		if( painScale < 0.0f ) painScale = 0.0f;
		if( painScale > 1.5f ) painScale = 1.5f;
		int flashAlpha = (int)( painFade * g_flPainEffectStrength * painScale * 34.0f );
		if( flashAlpha > 48 ) flashAlpha = 48;
		if( flashAlpha > 0 )
			FillRGBA( 0, 0, ScreenWidth, ScreenHeight, 150, 8, 14, flashAlpha );
	}

	if( gEngfuncs.pfnGetCvarFloat( "cl_heartbeat" ) < 0.5f ||
		gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_hud" ) < 0.5f ||
		!( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) ) ||
		gHUD.m_Health.m_iHealth <= 0 )
		return;

	float health = (float)gHUD.m_Health.m_iHealth;
	if( health > 100.0f ) health = 100.0f;
	float bpm = 62.0f + ( 100.0f - health ) * 0.62f;
	float minHealth = gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_min_health" );
	if( health <= minHealth )
		bpm += 18.0f;
	if( gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_damage_boost" ) >= 0.5f &&
		gHUD.m_flTime < g_flHeartbeatDamageUntil )
		bpm += 32.0f;
	if( bpm > 150.0f ) bpm = 150.0f;

	float pulse = 0.5f + 0.5f * sin( flTime * bpm * 6.2831853f / 60.0f );
	float severity = ( 100.0f - health ) / 100.0f;
	int alpha = (int)( ( 18.0f + severity * 62.0f ) * ( 0.25f + pulse * 0.75f ) );
	if( alpha > 100 ) alpha = 100;

	// A brief impact response is layered over the heartbeat vignette.
	alpha += (int)( painFade * g_flPainEffectStrength * 34.0f );
	if( alpha > 120 ) alpha = 120;

	int thickness = ScreenWidth / 22;
	if( thickness < 10 ) thickness = 10;
	if( thickness > 56 ) thickness = 56;

	FillRGBA( 0, 0, ScreenWidth, thickness, 210, 12, 20, alpha );
	FillRGBA( 0, ScreenHeight - thickness, ScreenWidth, thickness, 210, 12, 20, alpha );
	FillRGBA( 0, thickness, thickness, ScreenHeight - thickness * 2, 210, 12, 20, alpha );
	FillRGBA( ScreenWidth - thickness, thickness, thickness, ScreenHeight - thickness * 2, 210, 12, 20, alpha );
}

int giDmgFlags[NUM_DMG_TYPES] =
{
	DMG_POISON,
	DMG_ACID,
	DMG_FREEZE|DMG_SLOWFREEZE,
	DMG_DROWN,
	DMG_BURN|DMG_SLOWBURN,
	DMG_NERVEGAS, 
	DMG_RADIATION,
	DMG_SHOCK,
	DMG_CALTROP,
	DMG_TRANQ,
	DMG_CONCUSS,
	DMG_HALLUC
};

int CHudHealth::Init( void )
{
	HOOK_MESSAGE( Health );
	HOOK_MESSAGE( Damage );
	// Configurable immersive heartbeat. The sound is supplied by the game/mod.
	gEngfuncs.pfnRegisterVariable( "cl_heartbeat", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_heartbeat_volume", "0.65", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_heartbeat_min_health", "25", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_heartbeat_damage_boost", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_heartbeat_hud", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_heartbeat_sound", "player/heartbeat.wav", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_pain_effect", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_pain_intensity", "0.8", FCVAR_ARCHIVE );
	m_iHealth = 100;
	m_fFade = 0;
	m_iFlags = 0;
	m_bitsDamage = 0;
	m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 0;
	giDmgHeight = 0;
	giDmgWidth = 0;

	memset( m_dmg, 0, sizeof(DAMAGE_IMAGE) * NUM_DMG_TYPES );

	gHUD.AddHudElem( this );
	return 1;
}

void CHudHealth::Reset( void )
{
	HUD_HeartbeatReset();
	// make sure the pain compass is cleared when the player respawns
	m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 0;

	// force all the flashing damage icons to expire
	m_bitsDamage = 0;
	for( int i = 0; i < NUM_DMG_TYPES; i++ )
	{
		m_dmg[i].fExpire = 0;
	}
}

int CHudHealth::VidInit( void )
{
	m_hSprite = 0;

	m_HUD_dmg_bio = gHUD.GetSpriteIndex( "dmg_bio" ) + 1;
	m_HUD_cross = gHUD.GetSpriteIndex( "cross" );

	giDmgHeight = gHUD.GetSpriteRect( m_HUD_dmg_bio ).right - gHUD.GetSpriteRect( m_HUD_dmg_bio ).left;
	giDmgWidth = gHUD.GetSpriteRect( m_HUD_dmg_bio ).bottom - gHUD.GetSpriteRect( m_HUD_dmg_bio ).top;

	return 1;
}

int CHudHealth::MsgFunc_Health( const char *pszName, int iSize, void *pbuf )
{
	// TODO: update local health data
	BEGIN_READ( pbuf, iSize );
	int x = READ_BYTE();

	m_iFlags |= HUD_ACTIVE;

	// Only update the fade if we've changed health
	if( x != m_iHealth )
	{
		m_fFade = FADE_TIME;
		m_iHealth = x;
	}

	return 1;
}

int CHudHealth::MsgFunc_Damage( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int armor = READ_BYTE();	// armor
	int damageTaken = READ_BYTE();	// health
	long bitsDamage = READ_LONG(); // damage bits

	vec3_t vecFrom;

	for( int i = 0; i < 3; i++ )
		vecFrom[i] = READ_COORD();

	UpdateTiles( gHUD.m_flTime, bitsDamage );

	// Actually took damage?
	if( damageTaken > 0 )
	{
		g_flHeartbeatDamageUntil = gHUD.m_flTime + 3.0f;
		float strength = (float)damageTaken / 35.0f;
		if( strength < 0.35f ) strength = 0.35f;
		if( strength > 1.0f ) strength = 1.0f;
		g_flPainEffectStrength = strength;
		g_flPainEffectUntil = gHUD.m_flTime + 0.85f;
	}
	if( damageTaken > 0 || armor > 0 )
	{
		CalcDamageDirection( vecFrom );

                if( gMobileEngfuncs && damageTaken > 0 )
                {
			float time = damageTaken * 4.0f;

			if( time > 200.0f )
				time = 200.0f;
			gMobileEngfuncs->pfnVibrate( time, 0 );
                }
	}

	return 1;
}

// Returns back a color from the
// Green <-> Yellow <-> Red ramp
void CHudHealth::GetPainColor( int &r, int &g, int &b )
{
#if 0
	int iHealth = m_iHealth;

	if( iHealth > 25 )
		iHealth -= 25;
	else if( iHealth < 0 )
		iHealth = 0;

	g = iHealth * 255 / 100;
	r = 255 - g;
	b = 0;
#else
	if( m_iHealth > 25 )
	{
		UnpackRGB( r, g, b, RGB_YELLOWISH );
	}
	else
	{
		r = 250;
		g = 0;
		b = 0;
	}
#endif
}

int CHudHealth::Draw( float flTime )
{
	HUD_HeartbeatThink( m_iHealth );
	HUD_HeartbeatDrawPulse( flTime );
	int r, g, b;
	int a = 0, x, y;
	int HealthWidth;

	if( ( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH ) || gEngfuncs.IsSpectateOnly() )
		return 1;

	if( !m_hSprite )
		m_hSprite = LoadSprite( PAIN_NAME );

	// Has health changed? Flash the health #
	if( m_fFade )
	{
		m_fFade -= ( (float)gHUD.m_flTimeDelta * 20.0f );
		if( m_fFade <= 0 )
		{
			a = MIN_ALPHA;
			m_fFade = 0;
		}

		// Fade the health number back to dim
		a = MIN_ALPHA + ( m_fFade / FADE_TIME ) * 128;
	}
	else
		a = MIN_ALPHA;

	// If health is getting low, make it bright red
	if( m_iHealth <= 15 )
		a = 255;

	GetPainColor( r, g, b );

	// Let the health indicator subtly pulse with the heartbeat. The effect
	// strengthens as health falls and remains independent of screen resolution.
	if( gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_hud" ) >= 0.5f &&
		( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) ) && m_iHealth > 0 )
	{
		float health = (float)m_iHealth;
		if( health > 100.0f ) health = 100.0f;
		float bpm = 62.0f + ( 100.0f - health ) * 0.62f;
		if( health <= gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_min_health" ) )
			bpm += 18.0f;
		if( gEngfuncs.pfnGetCvarFloat( "cl_heartbeat_damage_boost" ) >= 0.5f &&
			gHUD.m_flTime < g_flHeartbeatDamageUntil )
			bpm += 32.0f;
		if( bpm > 150.0f ) bpm = 150.0f;
		float pulse = 0.5f + 0.5f * sin( flTime * bpm * 6.2831853f / 60.0f );
		float strength = ( 100.0f - health ) / 100.0f;
		float alphaScale = 1.0f - strength * 0.12f + strength * pulse * 0.22f;
		a = (int)( (float)a * alphaScale );
		if( a > 255 ) a = 255;
		if( health <= 25.0f )
		{
			r = (int)( (float)r * ( 0.85f + pulse * 0.15f ) );
			g = (int)( (float)g * ( 0.70f + pulse * 0.30f ) );
		}
	}

	ScaleColors( r, g, b, a );

	// Only draw health if we have the suit.
	if( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) )
	{
		HealthWidth = gHUD.GetSpriteRect( gHUD.m_HUD_number_0 ).right - gHUD.GetSpriteRect( gHUD.m_HUD_number_0 ).left;
		int CrossWidth = gHUD.GetSpriteRect( m_HUD_cross ).right - gHUD.GetSpriteRect( m_HUD_cross ).left;

		y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;
		x = CrossWidth / 2;

		SPR_Set( gHUD.GetSprite( m_HUD_cross ), r, g, b );
		SPR_DrawAdditive( 0, x, y, &gHUD.GetSpriteRect( m_HUD_cross ) );

		x = CrossWidth + HealthWidth / 2;

		x = gHUD.DrawHudNumber( x, y + gHUD.m_iHudNumbersYOffset, DHN_3DIGITS | DHN_DRAWZERO, m_iHealth, r, g, b );

		x += HealthWidth / 2;

		int iHeight = gHUD.m_iFontHeight;
		int iWidth = HealthWidth / 10;
		UnpackRGB( r, g, b, RGB_YELLOWISH );
		FillRGBA( x, y + gHUD.m_iHudNumbersYOffset, iWidth, iHeight, r, g, b, a );
	}

	DrawDamage( flTime );
	return DrawPain( flTime );
}

void CHudHealth::CalcDamageDirection( vec3_t vecFrom )
{
	vec3_t forward, right, up;
	float side, front;
	vec3_t vecOrigin, vecAngles;

	if( !vecFrom[0] && !vecFrom[1] && !vecFrom[2] )
	{
		m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 0;
		return;
	}

	memcpy( vecOrigin, gHUD.m_vecOrigin, sizeof(vec3_t) );
	memcpy( vecAngles, gHUD.m_vecAngles, sizeof(vec3_t) );

	VectorSubtract( vecFrom, vecOrigin, vecFrom );

	float flDistToTarget = vecFrom.Length();

	vecFrom = vecFrom.Normalize();
	AngleVectors( vecAngles, forward, right, up );

	front = DotProduct( vecFrom, right );
	side = DotProduct( vecFrom, forward );

	if( flDistToTarget <= 50 )
	{
		m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 1;
	}
	else 
	{
		if( side > 0.0f )
		{
			if( side > 0.3f )
				m_fAttackFront = Q_max( m_fAttackFront, side );
		}
		else
		{
			float f = fabs( side );
			if( f > 0.3f )
				m_fAttackRear = Q_max( m_fAttackRear, f );
		}

		if( front > 0.0f )
		{
			if( front > 0.3f )
				m_fAttackRight = Q_max( m_fAttackRight, front );
		}
		else
		{
			float f = fabs( front );
			if( f > 0.3f )
				m_fAttackLeft = Q_max( m_fAttackLeft, f );
		}
	}
}

int CHudHealth::DrawPain( float flTime )
{
	if( !( m_fAttackFront || m_fAttackRear || m_fAttackLeft || m_fAttackRight) )
		return 1;

	int r, g, b;
	int x, y, a, shade;

	// TODO:  get the shift value of the health
	a = 255;	// max brightness until then

	float fFade = gHUD.m_flTimeDelta * 2;

	// SPR_Draw top
	if( m_fAttackFront > 0.4f )
	{
		GetPainColor( r, g, b );
		shade = a * Q_max( m_fAttackFront, 0.5f );
		ScaleColors( r, g, b, shade );
		SPR_Set( m_hSprite, r, g, b );

		x = ScreenWidth / 2 - SPR_Width( m_hSprite, 0 ) / 2;
		y = ScreenHeight / 2 - SPR_Height( m_hSprite, 0 ) * 3;
		SPR_DrawAdditive( 0, x, y, NULL );
		m_fAttackFront = Q_max( 0, m_fAttackFront - fFade );
	} else
		m_fAttackFront = 0;

	if( m_fAttackRight > 0.4f )
	{
		GetPainColor( r, g, b );
		shade = a * Q_max( m_fAttackRight, 0.5f );
		ScaleColors( r, g, b, shade );
		SPR_Set( m_hSprite, r, g, b );

		x = ScreenWidth / 2 + SPR_Width( m_hSprite, 1 ) * 2;
		y = ScreenHeight / 2 - SPR_Height( m_hSprite,1 ) / 2;
		SPR_DrawAdditive( 1, x, y, NULL );
		m_fAttackRight = Q_max( 0, m_fAttackRight - fFade );
	}
	else
		m_fAttackRight = 0;

	if( m_fAttackRear > 0.4f )
	{
		GetPainColor( r, g, b );
		shade = a * Q_max( m_fAttackRear, 0.5f );
		ScaleColors( r, g, b, shade );
		SPR_Set( m_hSprite, r, g, b );

		x = ScreenWidth / 2 - SPR_Width( m_hSprite, 2 ) / 2;
		y = ScreenHeight / 2 + SPR_Height( m_hSprite, 2 ) * 2;
		SPR_DrawAdditive( 2, x, y, NULL );
		m_fAttackRear = Q_max( 0, m_fAttackRear - fFade );
	}
	else
		m_fAttackRear = 0;

	if( m_fAttackLeft > 0.4f )
	{
		GetPainColor( r, g, b );
		shade = a * Q_max( m_fAttackLeft, 0.5f );
		ScaleColors( r, g, b, shade );
		SPR_Set( m_hSprite, r, g, b );

		x = ScreenWidth / 2 - SPR_Width( m_hSprite, 3 ) * 3;
		y = ScreenHeight / 2 - SPR_Height( m_hSprite,3 ) / 2;
		SPR_DrawAdditive( 3, x, y, NULL );

		m_fAttackLeft = Q_max( 0, m_fAttackLeft - fFade );
	} else
		m_fAttackLeft = 0;

	return 1;
}

int CHudHealth::DrawDamage( float flTime )
{
	int i, r, g, b, a;
	DAMAGE_IMAGE *pdmg;

	if( !m_bitsDamage )
		return 1;

	UnpackRGB( r, g, b, RGB_YELLOWISH );

	a = (int)( fabs( sin( flTime * 2.0f ) ) * 256.0f );

	ScaleColors( r, g, b, a );

	// check for bits that should be expired
	for( i = 0; i < NUM_DMG_TYPES; i++ )
	{
		if( m_bitsDamage & giDmgFlags[i] )
		{
			pdmg = &m_dmg[i];

			// Draw all the items
			SPR_Set( gHUD.GetSprite( m_HUD_dmg_bio + i ), r, g, b );
			SPR_DrawAdditive( 0, pdmg->x, pdmg->y, &gHUD.GetSpriteRect( m_HUD_dmg_bio + i ) );

			pdmg->fExpire = Q_min( flTime + DMG_IMAGE_LIFE, pdmg->fExpire );

			if( pdmg->fExpire <= flTime		// when the time has expired
				&& a < 40 )						// and the flash is at the low point of the cycle
			{
				pdmg->fExpire = 0;

				int y = pdmg->y;
				pdmg->x = pdmg->y = 0;

				// move everyone above down
				for( int j = 0; j < NUM_DMG_TYPES; j++ )
				{
					pdmg = &m_dmg[j];
					if( ( pdmg->y ) && ( pdmg->y < y ) )
						pdmg->y += giDmgHeight;

				}

				m_bitsDamage &= ~giDmgFlags[i];  // clear the bits
			}
		}
	}

	return 1;
}

void CHudHealth::UpdateTiles( float flTime, long bitsDamage )
{	
	DAMAGE_IMAGE *pdmg;

	// Which types are new?
	long bitsOn = ~m_bitsDamage & bitsDamage;

	for( int i = 0; i < NUM_DMG_TYPES; i++ )
	{
		pdmg = &m_dmg[i];

		// Is this one already on?
		if( m_bitsDamage & giDmgFlags[i] )
		{
			pdmg->fExpire = flTime + DMG_IMAGE_LIFE; // extend the duration
			if( !pdmg->fBaseline )
				pdmg->fBaseline = flTime;
		}

		// Are we just turning it on?
		if( bitsOn & giDmgFlags[i] )
		{
			// put this one at the bottom
			pdmg->x = giDmgWidth / 8;
			pdmg->y = ScreenHeight - giDmgHeight * 2;
			pdmg->fExpire=flTime + DMG_IMAGE_LIFE;

			// move everyone else up
			for( int j = 0; j < NUM_DMG_TYPES; j++ )
			{
				if( j == i )
					continue;

				pdmg = &m_dmg[j];
				if( pdmg->y )
					pdmg->y -= giDmgHeight;
			}
			// pdmg = &m_dmg[i];
		}
	}

	// damage bits are only turned on here;  they are turned off when the draw time has expired (in DrawDamage())
	m_bitsDamage |= bitsDamage;
}
