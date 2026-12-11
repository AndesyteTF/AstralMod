#include "input/input.hpp"
#include "runtime/assert.hpp"
#include "math/math.hpp"
#include "render/render.hpp"

#include "gui/gui.hpp"

#include "gui/indicator.hpp"

constexpr i32 INDICATOR_PADDING{ 6 };
constexpr i32 INDICATOR_WELL_PADDING{ 5 };
constexpr i32 INDICATOR_WELL_GAP{ 4 };
constexpr i32 INDICATOR_SHADOW_SPREAD{ 14 };
constexpr i32 INDICATOR_SHADOW_DROP{ 3 };
constexpr i32 INDICATOR_GRID{ INDICATOR_MARGIN };

constexpr float   INDICATOR_FILL_GLIDE{ 140.0f };
constexpr u32     INDICATOR_PULSE_PERIOD{ 2000 };
constexpr u8      INDICATOR_PULSE_FLOOR{ 199 };
constexpr u8      INDICATOR_RULE_PEAK{ 130 };
constexpr color_t INDICATOR_TITLE_RULE{ 24, 94, 106, 170 };
constexpr i32     NEXTGEN_INDICATOR_RADIUS{ 4 };
constexpr u8      NEXTGEN_INDICATOR_FILL_ALPHA{ 72 };

constexpr usize INDICATOR_CARD_LIMIT{ 24 };

static const indicator_card_t *s_dragged{ };
static const indicator_card_t *s_cards[ INDICATOR_CARD_LIMIT ]{ };

ASTRAL_FORCE_INLINE i32 tiny_text_y( i32 top, i32 height )
{
    return top + ( height - TINY_FONT_INK_HEIGHT ) / 2 - TINY_FONT_INK_TOP;
}

static void drive_drag( indicator_card_t &card, rect_t bounds )
{
    const point_t mouse{ g_input.mouse( ) };

    if ( s_dragged != &card )
    {
        if ( s_dragged || g_gui.dragging( ) || !g_input.pressed( VK_LBUTTON ) || !g_gui.hit_test( bounds ) )
        {
            return;
        }

        card.m_grab = point_t{ mouse.x - bounds.left, mouse.y - bounds.top };
        s_dragged   = &card;
    }

    card.m_at = point_t{ mouse.x - card.m_grab.x, mouse.y - card.m_grab.y };

    if ( !g_input.down( VK_LBUTTON ) )
    {
        s_dragged = nullptr;
    }
}

static void enlist( const indicator_card_t &card )
{
    for ( const indicator_card_t *slot : s_cards )
    {
        if ( slot == &card )
        {
            return;
        }
    }

    for ( const indicator_card_t *&slot : s_cards )
    {
        if ( !slot )
        {
            slot = &card;
            return;
        }
    }

    Assert( false ); // more cards than INDICATOR_CARD_LIMIT
}

ASTRAL_FORCE_INLINE i32 snap_to_grid( i32 value )
{
    return ( value + INDICATOR_GRID / 2 ) / INDICATOR_GRID * INDICATOR_GRID;
}

static void separate( indicator_card_t &card, i32 screen_width, i32 screen_height )
{
    for ( const indicator_card_t *other : s_cards )
    {
        if ( !other || other == &card )
        {
            continue;
        }

        const i32 dx{ card.m_at.x - other->m_at.x };
        const i32 dy{ card.m_at.y - other->m_at.y };

        if ( dx <= -card.m_width || dx >= other->m_width || dy <= -card.m_height || dy >= other->m_height )
        {
            continue;
        }

        const i32  push_x{ dx < 0 ? other->m_at.x - card.m_width : other->m_at.x + other->m_width };
        const i32  push_y{ dy < 0 ? other->m_at.y - card.m_height : other->m_at.y + other->m_height };
        const i32  depth_x{ math::smaller( card.m_at.x + card.m_width, other->m_at.x + other->m_width ) -
                           math::bigger( card.m_at.x, other->m_at.x ) };
        const i32  depth_y{ math::smaller( card.m_at.y + card.m_height, other->m_at.y + other->m_height ) -
                           math::bigger( card.m_at.y, other->m_at.y ) };
        const bool fits_x{ push_x >= 0 && push_x <= screen_width - card.m_width };
        const bool fits_y{ push_y >= 0 && push_y <= screen_height - card.m_height };

        if ( fits_x && ( depth_x <= depth_y || !fits_y ) )
        {
            card.m_at.x = push_x;
        } else if ( fits_y )
        {
            card.m_at.y = push_y;
        }
    }
}

void hide_indicator( indicator_card_t &card )
{
    if ( s_dragged == &card )
    {
        s_dragged = nullptr;
    }

    for ( const indicator_card_t *&slot : s_cards )
    {
        if ( slot == &card )
        {
            slot = nullptr;
        }
    }

    card.m_enter = 0;
    card.m_hover = 0;
    card.m_fill  = 0.0f;
}

u32 step_indicator( indicator_card_t &card, float fill, i32 screen_width, i32 screen_height,
                    i32 width, i32 height, bool visible )
{
    card.m_width  = width;
    card.m_height = height;
    const u32 delta{ gui::animation_delta( card.m_tick ) };

    gui::step_mix( card.m_enter, visible, delta, CONTENT_ENTER_DURATION );
    card.m_fill = gui::approach_float( card.m_fill, fill, delta, INDICATOR_FILL_GLIDE );

    enlist( card );

    const rect_t anchor{ card.m_at.x, card.m_at.y, card.m_at.x + width, card.m_at.y + height };

    if ( visible && card.m_enter == 255 )
    {
        drive_drag( card, anchor );
    }

    const bool hovered{ s_dragged == &card ||
                        ( g_gui.can_interact( ) && !g_gui.dragging( ) && g_gui.hit_test( anchor ) ) };

    gui::step_mix( card.m_hover, hovered, delta, WIDGET_HOVER_DURATION );

    if ( s_dragged == &card && g_theme.m_snap_indicators )
    {
        card.m_at = point_t{ snap_to_grid( card.m_at.x ), snap_to_grid( card.m_at.y ) };
    }

    card.m_at.x = math::clamp( card.m_at.x, 0, screen_width - width );
    card.m_at.y = math::clamp( card.m_at.y, 0, screen_height - height );

    separate( card, screen_width, screen_height );

    return delta;
}

indicator_frame_t draw_indicator_frame( const indicator_card_t &card, const char *title,
                                        color_t title_color, bool filled )
{
    const u8  enter{ gui::eased_out( card.m_enter ) };
    const i32 rise{ CONTENT_ENTER_RISE - CONTENT_ENTER_RISE * enter / 255 };
    const u8  glow{ gui::eased_mix( card.m_hover ) };

    const rect_t bounds{ card.m_at.x, card.m_at.y + rise, card.m_at.x + card.m_width,
                         card.m_at.y + rise + card.m_height };

    if ( g_theme.m_ateris_indicators )
    {
        const i32 title_top{ bounds.top + 2 };
        const i32 title_y{ tiny_text_y( title_top, INDICATOR_TITLE_HEIGHT ) };
        const i32 title_bottom{ title_top + INDICATOR_TITLE_HEIGHT };
        if ( g_theme.m_original_ateris_indicators )
        {
            if ( filled )
                g_render.box( bounds, gui::with_alpha( g_theme.m_ateris_background, enter ), true );
            g_render.box( rect_t{ bounds.left, bounds.top, bounds.right - 1, bounds.bottom - 1 },
                          gui::with_alpha( g_theme.m_ateris_border, enter ) );
            g_render.line( point_t{ bounds.left + 1, title_bottom }, point_t{ bounds.right - 2, title_bottom },
                           gui::with_alpha( g_theme.m_ateris_border, enter ) );
        }
        else if ( filled )
            gui::draw_ateris_chrome( bounds, enter );
        else
            g_render.box( rect_t{ bounds.left, bounds.top, bounds.right - 1, bounds.bottom - 1 },
                          gui::with_alpha( g_theme.m_ateris_border, enter ) );
        g_render.text( MENU_FONT_TINY( ), point_t{ bounds.left + 1 + INDICATOR_PADDING, title_y },
                       gui::with_alpha( g_theme.m_original_ateris_indicators ? title_color : g_theme.m_ateris_fade_end, enter ),
                       title );
        return indicator_frame_t{ enter,
            rect_t{ bounds.left + 1 + INDICATOR_PADDING, title_bottom + 1,
                    bounds.right - 1 - INDICATOR_PADDING, bounds.bottom - 1 - INDICATOR_RULE_DEPTH },
            point_t{ bounds.right - 1 - INDICATOR_PADDING, title_y } };
    }

    color_t shadow{ g_theme.m_shadow };
    shadow.a = static_cast< u8 >( ( static_cast< u32 >( shadow.a ) * enter + 127u ) / 255u );
    gui::draw_drop_shadow( bounds, INDICATOR_SHADOW_SPREAD, INDICATOR_SHADOW_DROP, shadow );

    if ( filled )
    {
        if ( g_theme.m_nextgen_indicators )
            gui::fill_rounded_box( bounds, g_gui.scaled( NEXTGEN_INDICATOR_RADIUS ),
                                   gui::with_alpha( color_t{ 34, 37, 47, 255 }, enter ) );
        else
            g_render.box( bounds, gui::with_alpha( CARD_BACKGROUND, enter ), true );
    }
    const color_t outline{ gui::with_alpha(
        g_theme.m_nextgen_indicators
            ? gui::mix_color( color_t{ 19, 21, 28, 255 }, g_theme.m_accent, glow / 3 )
            : gui::mix_color( CARD_BORDER, g_theme.m_accent, glow ),
        enter ) };
    if ( g_theme.m_nextgen_indicators )
        gui::stroke_rounded_box( bounds, g_gui.scaled( NEXTGEN_INDICATOR_RADIUS ), outline );
    else
        g_render.box( rect_t{ bounds.left, bounds.top, bounds.right - 1, bounds.bottom - 1 }, outline );

    const rect_t title_row{ bounds.left + 1, bounds.top + 1, bounds.right - 1,
                            bounds.top + 1 + INDICATOR_TITLE_HEIGHT };
    const i32    title_y{ tiny_text_y( title_row.top, INDICATOR_TITLE_HEIGHT ) };

    if ( g_theme.m_nextgen_indicators )
    {
        const i32 radius{ g_gui.scaled( NEXTGEN_INDICATOR_RADIUS ) };
        gui::fill_rounded_horizontal_gradient(
            rect_t{ bounds.left, bounds.top, bounds.right, title_row.bottom + radius }, radius,
            gui::with_alpha( g_theme.m_accent, enter ),
            gui::with_alpha( g_theme.m_accent_end, enter ), false );
        g_render.box( rect_t{ bounds.left + 1, title_row.bottom, bounds.right - 1,
                              title_row.bottom + radius },
                      gui::with_alpha( color_t{ 34, 37, 47, 255 }, enter ), true );
        const i32 title_room{ gui::estimate_tiny_text_width( title ) + g_gui.scaled( INDICATOR_PADDING * 2 ) };
        gui::draw_nextgen_header_effect( title_row,
                                         static_cast< float >( gui::clock( ) % 1000000ull ) * 0.001f,
                                         enter, title_room, g_gui.scaled( 4 ) );
        gui::stroke_rounded_box( bounds, radius, outline );
    } else
    {
        g_render.box( title_row, gui::with_alpha( CARD_TITLE_BACKGROUND, enter ), true );
        g_render.box( rect_t{ title_row.left, title_row.bottom, title_row.right,
                             title_row.bottom + 1 },
                      gui::with_alpha( INDICATOR_TITLE_RULE, enter ), true );

        gui::draw_falloff_band(
            rect_t{ title_row.left, title_row.bottom + 1, title_row.right,
                    title_row.bottom + 1 + INDICATOR_RULE_DEPTH },
            true,
            gui::with_alpha( gui::with_alpha( SCROLL_SHADOW, INDICATOR_RULE_PEAK ), enter ) );
    }

    g_render.text( MENU_FONT_TINY( ),
                   point_t{ title_row.left + INDICATOR_PADDING, title_y },
                   gui::with_alpha( g_theme.m_nextgen_indicators ? color_t{ 255, 255, 255 } : title_color, enter ),
                   title, false, render::text_align::left );

    return indicator_frame_t{ enter,
                              rect_t{ bounds.left + 1 + INDICATOR_PADDING,
                                      title_row.bottom + 1 +
                                          ( g_theme.m_nextgen_indicators ? 0 : INDICATOR_RULE_DEPTH ),
                                      bounds.right - 1 - INDICATOR_PADDING,
                                      bounds.bottom - 1 - INDICATOR_RULE_DEPTH },
                              point_t{ title_row.right - INDICATOR_PADDING, title_y } };
}

indicator_layout_t draw_indicator( const indicator_card_t &card, const char *title, color_t wash, color_t edge )
{
    const indicator_frame_t frame{ draw_indicator_frame( card, title ) };
    const u8                enter{ frame.m_enter };

    const rect_t well{ frame.m_content };

    draw_indicator_well( well, enter );

    const rect_t inner{ well.left + 1, well.top + 1, well.right - 1, well.bottom - 1 };
    const i32    washed{ static_cast< i32 >( card.m_fill * static_cast< float >( inner.right - inner.left ) +
                                             0.5f ) };
    const i32    fill_edge{ math::smaller( inner.left + washed, inner.right - 1 ) };

    if ( g_theme.m_nextgen_indicators || g_theme.m_ateris_indicators )
        draw_indicator_fill( well, card.m_fill, enter );
    else
    {
        g_render.box( rect_t{ inner.left, inner.top, inner.left + washed, inner.bottom },
                      gui::with_alpha( wash, enter ), true );
        g_render.box( rect_t{ fill_edge, inner.top, fill_edge + 1, inner.bottom },
                      gui::with_alpha( edge, enter ), true );
    }

    const i32 glyph_left{ inner.left + INDICATOR_WELL_PADDING };

    return indicator_layout_t{ enter, frame.m_state,
                               point_t{ glyph_left, inner.top + ( inner.bottom - inner.top - MENU_ICON_SIZE ) / 2 },
                               point_t{ glyph_left + MENU_ICON_SIZE + INDICATOR_WELL_GAP,
                                        tiny_text_y( inner.top, inner.bottom - inner.top ) } };
}

u8 indicator_glyph_alpha( u8 ready )
{
    const u8 wave{ static_cast< u8 >( 255 - gui::pulse( gui::clock( ), INDICATOR_PULSE_PERIOD ) ) };
    return gui::mix_channel( 255, gui::mix_channel( 255, INDICATOR_PULSE_FLOOR, wave ), ready );
}

void draw_indicator_well( rect_t well, u8 enter )
{
    if ( g_theme.m_nextgen_indicators )
    {
        gui::fill_rounded_box( well, g_gui.scaled( 2 ), gui::with_alpha( CONTROL_BACKGROUND, enter ) );
        gui::stroke_rounded_box( well, g_gui.scaled( 2 ), gui::with_alpha( CONTROL_BORDER, enter ) );
    } else
    {
        g_render.box( well, gui::with_alpha( g_theme.m_ateris_indicators ? g_theme.m_ateris_background : CONTROL_BACKGROUND, enter ), true );
        g_render.box( rect_t{ well.left, well.top, well.right - 1, well.bottom - 1 },
                      gui::with_alpha( g_theme.m_ateris_indicators ? g_theme.m_ateris_border : CONTROL_BORDER, enter ) );
    }
}

void draw_indicator_stripe( rect_t well, u8 enter, color_t stripe )
{
    if ( g_theme.m_original_ateris_indicators ) return;
    g_render.box( rect_t{ well.left + 1, well.top + 1, well.left + 2, well.bottom - 1 },
                  gui::with_alpha( stripe, enter ), true );
}

void draw_indicator_fill( rect_t well, float fill, u8 enter )
{
    const rect_t inner{ well.left + 1, well.top + 1, well.right - 1, well.bottom - 1 };
    const i32 width{ static_cast< i32 >( math::clamp( fill, 0.0f, 1.0f ) *
                                         static_cast< float >( inner.right - inner.left ) + 0.5f ) };
    if ( width <= 0 ) return;

    if ( g_theme.m_original_ateris_indicators )
    {
        const i32 top{ math::bigger( inner.top, inner.bottom - g_gui.scaled( 3 ) ) };
        g_render.box( rect_t{ inner.left, top, inner.left + width, inner.bottom },
                      gui::with_alpha( g_theme.m_ateris_fade_end, enter ), true );
        return;
    }

    if ( g_theme.m_ateris_indicators )
    {
        g_render.gradient( rect_t{ inner.left, inner.top, inner.left + width, inner.bottom },
                           gui::with_alpha( g_theme.m_ateris_fade_start, enter ),
                           gui::with_alpha( g_theme.m_ateris_fade_end, enter ), false );
        return;
    }

    const u8 alpha{ static_cast< u8 >( static_cast< u32 >( NEXTGEN_INDICATOR_FILL_ALPHA ) *
                                       enter / 255u ) };
    gui::fill_horizontal_gradient( rect_t{ inner.left, inner.top, inner.left + width, inner.bottom },
                                   gui::with_alpha( g_theme.m_accent, alpha ),
                                   gui::with_alpha( g_theme.m_accent_end, alpha ), false );
}

void draw_ateris_indicator_meter( rect_t bounds, float progress, u8 opacity )
{
    const i32 left{ bounds.left };
    const i32 right{ bounds.right };
    const i32 top{ bounds.top };
    const i32 height{ bounds.bottom - top };
    if ( height <= 2 || right <= left || !opacity ) return;

    const float x1{ static_cast< float >( left ) - 0.5f };
    const float x2{ static_cast< float >( right ) - 0.5f };
    const float y1{ static_cast< float >( top ) - 0.5f };
    const float y2{ static_cast< float >( bounds.bottom ) - 0.5f };
    const vec2 track_shape[]{ { x1 - height, y1 }, { x2, y1 }, { x2 + height, y2 }, { x1, y2 } };
    const color_t track{ gui::with_alpha( color_t{ 39, 35, 37, 200 }, opacity ) };
    const color_t track_ink[]{ track, track, track, track };
    g_render.polygon( track_shape, track_ink, 4 );

    const i32 fill{ static_cast< i32 >( math::clamp( progress, 0.0f, 1.0f ) * ( right - left ) + 0.5f ) };
    if ( fill <= 0 ) return;
    const color_t first{ gui::with_alpha( g_theme.m_ateris_fade_start, opacity ) };
    const color_t last{ gui::with_alpha( g_theme.m_ateris_fade_end, opacity ) };
    const float fill_right{ x1 + fill };
    const float tip{ fill == right - left ? static_cast< float >( height - 2 ) : 0.0f };
    const vec2 fill_shape[]{ { x1 - height + 2, y1 + 1 }, { fill_right, y1 + 1 },
                             { fill_right + tip, y2 - 1 }, { x1, y2 - 1 } };
    const color_t fill_ink[]{ first, last, last, first };
    g_render.polygon( fill_shape, fill_ink, 4 );
}

i32 indicator_text_y( rect_t well )
{
    return tiny_text_y( well.top, well.bottom - well.top );
}
