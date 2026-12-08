#pragma once

#include "base.hpp"

inline constexpr usize PLAYER_MARK_COUNT{ 13 };

inline const char *player_mark_label( usize mark )
{
    static const char *labels[]{
        ASTRAL_XORSTR_STATIC( "Cheater" ), ASTRAL_XORSTR_STATIC( "Suspicious" ),
        ASTRAL_XORSTR_STATIC( "Exploiter" ), ASTRAL_XORSTR_STATIC( "Racist" ),
        ASTRAL_XORSTR_STATIC( "Hostile" ), ASTRAL_XORSTR_STATIC( "Suspected cheater" ),
        ASTRAL_XORSTR_STATIC( "Blacklisted" ), ASTRAL_XORSTR_STATIC( "VAC banned" ),
        ASTRAL_XORSTR_STATIC( "Game banned" ), ASTRAL_XORSTR_STATIC( "SourceBanned" ),
        ASTRAL_XORSTR_STATIC( "Pedophilia" ), ASTRAL_XORSTR_STATIC( "UList user" ),
        ASTRAL_XORSTR_STATIC( "Zoophile/zoo jokes" )
    };
    return mark < sizeof( labels ) / sizeof( labels[ 0 ] ) ? labels[ mark ] : ASTRAL_XORSTR_STATIC( "Mark" );
}

inline color_t player_mark_color( usize mark )
{
    static constexpr color_t colors[]{
        { 255, 90, 90 }, { 255, 175, 70 }, { 235, 120, 255 }, { 255, 120, 150 }, { 235, 90, 90 }, { 255, 205, 80 }, { 175, 80, 80 }, { 235, 75, 75 }, { 235, 110, 75 }, { 255, 140, 70 }, { 200, 90, 150 }, { 120, 160, 255 }, { 180, 100, 180 }
    };
    return mark < sizeof( colors ) / sizeof( colors[ 0 ] ) ? colors[ mark ] : color_t{ 170, 170, 175 };
}
