#include "gauge_renderer.h"
#include "gc9a01.h"
#include "../config/config.h"
#include "../utils/debug.h"
#include "../state/app_state.h"

#include <math.h>

// =============================================================
// Gauge Renderer Implementation
// =============================================================

// Line buffer for one row of the bar
static uint16_t _line_buf[GAUGE_BAR_W];

// Dynamic state
static GaugeRenderer::gauge_mode_t _current_mode = GaugeRenderer::GAUGE_MODE_NORMAL;
static uint32_t _anim_ticks = 0;
static uint32_t _last_tick_ms = 0;

void GaugeRenderer::init() {
    LOG_DISP("Gauge renderer initialized (bar %dx%d at %d,%d)",
             GAUGE_BAR_W, GAUGE_BAR_H, GAUGE_BAR_X, GAUGE_BAR_Y);
}

uint16_t GaugeRenderer::get_color(float percentage) {
    // Same thresholds as _render_percentage()'s number color and the
    // SAD/LOW_TOKENS state transitions, so arc/number/mascot mood agree.
    if (percentage >= (g_app_data.tokens.low_pct / 100.0f)) return COLOR_GAUGE_RED;
    if (percentage >= (g_app_data.tokens.warning_pct / 100.0f)) return COLOR_GAUGE_YELLOW;
    if (_current_mode == GaugeRenderer::GAUGE_MODE_CYBERPUNK) {
        // Solid cyan for cool state
        return 0x07FF; // Cyan
    }

    return COLOR_GAUGE_GREEN;
}

void GaugeRenderer::set_mode(GaugeRenderer::gauge_mode_t mode) {
    _current_mode = mode;
    _anim_ticks = 0;
}

bool GaugeRenderer::tick() {
    if (_current_mode == GAUGE_MODE_NORMAL || _current_mode == GAUGE_MODE_OFF) return false;
    
    uint32_t now = millis();
    if (now - _last_tick_ms > 30) { // ~33fps animation tick
        _anim_ticks++;
        _last_tick_ms = now;
        return true;
    }
    return false;
}

void GaugeRenderer::render_full(float percentage) {
    if (_current_mode == GAUGE_MODE_OFF) return;

    // Default normal values
    float fill_start = GAUGE_ARC_START_DEG;
    float fill_end = GAUGE_ARC_START_DEG + (GAUGE_ARC_SWEEP_DEG * percentage);
    uint16_t fill_color = get_color(percentage);
    
    // Override for dynamic modes
    if (_current_mode == GAUGE_MODE_LOADING) {
        float offset = fmod(_anim_ticks * 4.0f, GAUGE_ARC_SWEEP_DEG);
        fill_start = GAUGE_ARC_START_DEG + offset;
        fill_end = fill_start + 45.0f; // 45 degree spinner
        fill_color = COLOR_GAUGE_YELLOW;
    } else if (_current_mode == GAUGE_MODE_RADAR) {
        float offset = fmod(_anim_ticks * 8.0f, GAUGE_ARC_SWEEP_DEG);
        fill_start = GAUGE_ARC_START_DEG;
        fill_end = GAUGE_ARC_START_DEG + offset;
        fill_color = COLOR_GAUGE_ORANGE;
    } else if (_current_mode == GAUGE_MODE_PULSE_BLUE) {
        fill_end = GAUGE_ARC_END_DEG; // Full arc
        // Pulse brightness (simple toggling or wave)
        float wave = (sin(_anim_ticks * 0.1f) + 1.0f) * 0.5f;
        uint8_t b = 15 + (uint8_t)(wave * 16.0f); // 15 to 31 in 5-bit blue
        fill_color = b; // Pure blue
    } else if (_current_mode == GAUGE_MODE_PULSE_GREEN) {
        fill_end = GAUGE_ARC_END_DEG; // Full arc
        // Flash and fade
        if (_anim_ticks > 20) fill_end = GAUGE_ARC_START_DEG; // disappear after 600ms
        fill_color = COLOR_GAUGE_GREEN;
    } else if (_current_mode == GAUGE_MODE_BREATHING) {
        float wave = (sin(_anim_ticks * 0.05f) + 1.0f) * 0.5f; // 0.0 to 1.0 slowly
        // Dim the fill_color slightly (scale 50% to 100%)
        uint16_t c = fill_color;
        uint8_t r = (c >> 11) & 0x1F;
        uint8_t g = (c >> 5) & 0x3F;
        uint8_t b = c & 0x1F;
        
        float scale = 0.5f + (wave * 0.5f);
        r = (uint8_t)(r * scale);
        g = (uint8_t)(g * scale);
        b = (uint8_t)(b * scale);
        
        fill_color = (r << 11) | (g << 5) | b;
    }
    
    // Horizontal bar under the percentage. The fill range above is computed
    // in arc degrees (as for the former ring) and maps linearly onto the
    // bar's width, so every animated mode keeps working unchanged.
    for (int16_t i = 0; i < GAUGE_BAR_W; i++) {
        float angle = GAUGE_ARC_START_DEG + GAUGE_ARC_SWEEP_DEG * (i + 0.5f) / GAUGE_BAR_W;
        bool in_fill;
        if (fill_end > GAUGE_ARC_END_DEG) {
            // Loading spinner wrapping around the end
            float wrapped_end = GAUGE_ARC_START_DEG + (fill_end - GAUGE_ARC_END_DEG);
            in_fill = (angle >= fill_start) || (angle <= wrapped_end);
        } else {
            in_fill = (angle >= fill_start && angle <= fill_end);
        }
        _line_buf[i] = in_fill ? fill_color : COLOR_GAUGE_BG;
    }
    for (int16_t row = 0; row < GAUGE_BAR_H; row++) {
        GC9A01::set_window(GAUGE_BAR_X, GAUGE_BAR_Y + row,
                           GAUGE_BAR_X + GAUGE_BAR_W - 1, GAUGE_BAR_Y + row);
        GC9A01::push_pixels(_line_buf, GAUGE_BAR_W);
    }
}

void GaugeRenderer::render(float percentage, float prev_pct) {
    if (prev_pct < 0.0f) {
        // Full render
        render_full(percentage);
        return;
    }
    
    // Optimization: only redraw the changed portion of the arc
    // For simplicity in v1, do a full redraw — the arc is only ~20px wide
    // and only redraws when token % changes (~every 5s)
    render_full(percentage);
}
