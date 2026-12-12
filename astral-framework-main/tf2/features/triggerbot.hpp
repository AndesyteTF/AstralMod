#pragma once

#include "link.hpp"

// Fires the current weapon the moment the crosshair covers a valid enemy.
// Runs after prediction, before crits, so the crit system can still act on our
// attack bits. With no key bound it stays active the whole time, like airblast.
class triggerbot
{
public:
    void run( );

private:
    bool player_allowed( C_TFPlayer *player ) const;
    bool hitbox_allowed( i32 hitbox ) const;
    bool over_player( const vec3 &from, const vec3 &end ) const;
    bool over_building( const vec3 &from, const vec3 &end ) const;

    // humanized delay
    double m_target_seen_time{ 0.0 };
    i32    m_delay_sample_ms{ -1 };
    bool   m_had_target{ false };

    // afterburst
    double m_afterburst_until{ 0.0 };
    i32    m_afterburst_sample_ms{ -1 };
};

extern triggerbot g_triggerbot;
