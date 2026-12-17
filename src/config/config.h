#pragma once

#include <stdint.h>

// =============================================================
// Application Configuration
// =============================================================

// --- Display ---
#define SCREEN_WIDTH       240
#define SCREEN_HEIGHT      240
#define SCREEN_RADIUS      120   // Round display

// GC9A01 Memory Access Control (command 0x36) — controls mirror/rotate + BGR/RGB.
// If the mascot/text appear mirrored or rotated on your physical panel, this is
// the only thing that fixes it (panel COG orientation varies by manufacturing batch;
// wiring/pin numbers are not the cause). Try other values, reflash, and see which
// one produces upright, non-mirrored output:
//   0x08 (current)      no mirror/rotate, BGR order
//   0x48                mirror X
//   0x88                mirror Y
//   0xC8                mirror X+Y (180° rotate)
//   0x28 / 0x68 / 0xA8 / 0xE8   row/column exchange (90°/270° rotate variants)
// If colors look wrong (e.g. red/blue swapped) even after the mascot color fix,
// try clearing the BGR bit instead: 0x00, 0x40, 0x80, 0xC0, ...
#define DISPLAY_MADCTL     0x48

// --- Sprite ---
#define SPRITE_WIDTH       128
#define SPRITE_HEIGHT      128
#define SPRITE_FRAMES      8     // Frames per animation
#define SPRITE_BPP         2     // Bytes per pixel (RGB565)
#define SPRITE_FRAME_BYTES (SPRITE_WIDTH * SPRITE_HEIGHT * SPRITE_BPP)  // 32768

// Sprite position (centered horizontally, center vertically)
#define SPRITE_X           ((SCREEN_WIDTH  - SPRITE_WIDTH)  / 2)   // 56
#define SPRITE_Y           75

// --- Animation Timing ---
#define ANIM_TICK_MS       16    // ~60 Hz animation tick
#define ANIM_QUEUE_SIZE    8     // Max queued animations

// Auto-blink timing (randomized between min and max)
#define BLINK_MIN_MS       3000
#define BLINK_MAX_MS       7000

// Random idle event timing
#define IDLE_EVENT_MIN_MS  15000
#define IDLE_EVENT_MAX_MS  30000

// Auto-blink / idle-event timing while an active loop (THINKING/READING/
// WORKING/COMPILING) is the base animation — slower than true idle so the
// micro-animations don't distract from the primary loop.
#define ACTIVE_BLINK_MIN_MS       4000
#define ACTIVE_BLINK_MAX_MS       9000
#define ACTIVE_IDLE_EVENT_MIN_MS  20000
#define ACTIVE_IDLE_EVENT_MAX_MS  40000

// --- State Machine Timing ---
#define LOGIC_TICK_MS      500   // State evaluation interval
#define IDLE_TIMEOUT_MS    300000  // 5 minutes → yawning → sleeping
// Just past one ANIM_YAWNING cycle (8*140=1120ms) plus room for the queued
// ANIM_SURPRISED (8*100=800ms) on the wake path — was 5000ms, which left the
// mascot sitting on its now-finished-and-fallen-back-to-sleeping-loop
// animation for ~4s while the state itself hadn't moved on yet.
#define YAWN_DURATION_MS   2200

// One-shot forced interjection during a long THINKING/COMPILING stay, so a
// slow response doesn't read as the mascot being frozen.
#define STATE_ESCALATION_MS 8000

// How many ERROR/RATE_LIMITED entries in a row (without a clean IDLE or
// ANSWER_FINISHED in between) before the mascot switches to ANIM_ANGRY
// instead of its normal ANIM_ERROR/ANIM_OVERLOADED loop.
#define ERROR_ANGER_THRESHOLD 3

// --- Token Thresholds (Usage Percentage) ---
#define TOKEN_CRITICAL_PCT  95    // >= 95% → ENDING / OVERLOADED
#define TOKEN_LOW_PCT       80    // >= 80% → SAD / ENDING
#define TOKEN_WARNING_PCT   50    // >= 50% → LOW_TOKENS
#define TOKEN_GOOD_PCT      20    // <= 20% → Normal
#define TOKEN_GREAT_PCT      5    // <= 5%  → COOL (random trigger)

// --- API Polling ---
#define API_POLL_NORMAL_MS   5000   // Normal polling interval
#define API_POLL_ACTIVE_MS   2000   // While Claude is active
// g_app_data.activity only updates when this poll fires, and waking up out
// of STATE_SLEEPING depends on seeing fresh activity — so this is directly
// how long a real wake-up can take to even be noticed. Use the ACTIVE tier,
// not NORMAL: this endpoint is the local daemon, not the rate-limited
// Anthropic API, so there's no cost to polling it fast even while asleep,
// and "wake up when I come back" is exactly the moment latency matters most.
#define API_POLL_SLEEP_MS    API_POLL_ACTIVE_MS
#define API_TIMEOUT_MS       3000   // HTTP request timeout
#define API_STALE_MS         30000  // If no fresh data for 30s → offline

// --- WiFi ---
#define WIFI_RETRY_DELAY_MS  10000  // Retry WiFi connection every 10s
#define WIFI_MAX_RETRIES     0      // 0 = infinite retries

// How many consecutive failed connection attempts (with saved/fallback
// credentials that keep not working) before giving up and dropping back
// into the setup portal automatically, instead of retrying forever with
// no way for the user to fix it short of a manual reflash.
#define WIFI_SETUP_FALLBACK_RETRIES 3

// --- Display Backlight ---
#define BL_PWM_CHANNEL       0
#define BL_PWM_FREQ          5000   // 5 kHz PWM
#define BL_PWM_RESOLUTION    8      // 8-bit (0-255)
#define BL_BRIGHTNESS_FULL   255
#define BL_BRIGHTNESS_DIM    76     // ~30% for sleeping state
#define BL_BRIGHTNESS_OFF    0

// --- FreeRTOS Task Stack Sizes ---
#define STACK_WIFI_TASK      4096
#define STACK_API_TASK       8192
#define STACK_LOGIC_TASK     4096
#define STACK_ANIM_TASK      4096
#define STACK_DISPLAY_TASK   8192

// --- FreeRTOS Task Priorities (higher = more important) ---
#define PRIO_WIFI_TASK       3
#define PRIO_API_TASK        2
#define PRIO_LOGIC_TASK      4
#define PRIO_ANIM_TASK       5
#define PRIO_DISPLAY_TASK    6

// --- Core Pinning ---
// ESP32-C3 is single-core — pinning to core 1 would never run (no such core).
#define CORE_NETWORK         tskNO_AFFINITY   // WiFi + API tasks
#define CORE_RENDER          tskNO_AFFINITY   // Logic + Animation + Display tasks

// --- UI Layout ---
// Top of the screen, above the mascot (which starts at SPRITE_Y=75):
//   y=12..25  "7D 15%"            weekly usage, scale 2
//   y=32..59  "5H" + "9%"         label scale 2, session usage scale 4
//   y=65..68  usage bar
#define GAUGE_CENTER_X       120
#define GAUGE_CENTER_Y       120
// The fill/animation math still works in arc degrees (270° sweep), mapped
// linearly onto the bar's width.
#define GAUGE_ARC_START_DEG  225.0f
#define GAUGE_ARC_END_DEG    495.0f
#define GAUGE_ARC_SWEEP_DEG  270.0f

// Usage bar
#define GAUGE_BAR_W          110
#define GAUGE_BAR_H          4
#define GAUGE_BAR_X          ((SCREEN_WIDTH - GAUGE_BAR_W) / 2)   // 65
#define GAUGE_BAR_Y          65

// Top texts
// At y=12 the visible circle is ~104px wide, enough for "7D 100%" (82px) at scale 2.
#define WEEKLY_BADGE_Y       12
#define WEEKLY_BADGE_SCALE   2
// Session percentage (scale 4, 28px tall) with its "5H" label (scale 2)
// on the left, bottom-aligned with the digits.
#define PCT_TEXT_Y           32
#define PCT_TEXT_SCALE       4
#define PCT_LABEL_SCALE      2
#define PCT_LABEL_GAP        8

// Bottom texts
// Mascot bottom edge is SPRITE_Y+SPRITE_HEIGHT-1 = 202. Timer/notification
// must start below that with a few px of margin so the mascot's frequent
// per-animation-frame redraw never erases them.
#define TIMER_TEXT_Y         206
#define NOTIF_TEXT_Y         216

// WiFi icon
#define WIFI_ICON_X          20
#define WIFI_ICON_Y          16
#define WIFI_ICON_SIZE       12

// --- Colors (RGB565) ---
#define COLOR_BLACK          0x0000
#define COLOR_WHITE          0xFFFF
#define COLOR_BG             COLOR_BLACK   // Main background

// Gauge colors
#define COLOR_GAUGE_BG       0x18E3   // Dark gray #1A1A1A approx
#define COLOR_GAUGE_GREEN    0x3E08   // Bright green
#define COLOR_GAUGE_ORANGE   0xFC00   // Orange
#define COLOR_GAUGE_RED      0xC800   // Red
#define COLOR_GAUGE_YELLOW   0xFE00   // Yellow

// Text colors
#define COLOR_TEXT_PRIMARY   0xFFFF   // White
#define COLOR_TEXT_SECONDARY 0x7BEF   // Light gray
#define COLOR_TEXT_DIM       0x4208   // Dim gray
#define COLOR_TEXT_LABEL     0x9CF3   // Light gray, readable labels

// WiFi icon colors
#define COLOR_WIFI_OK        0x3E08   // Green
#define COLOR_WIFI_OFF       0xC800   // Red
#define COLOR_WIFI_CONN      0xFE00   // Yellow (connecting)

// RGB565 helper macro
#define RGB565(r, g, b)  (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))
