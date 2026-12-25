// Harvest Moon 64 host functions (patches/syms.ld and the generator's reimplemented
// libultra calls) for the 3DS: the desktop's src/game/recomp_api.cpp without
// its launcher configuration.
#include <chrono>
#include <cmath>
#include <cstdio>

#include "recomp.h"
#include "librecomp/helpers.hpp"
#include "librecomp/overlays.hpp"
#include "ultramodern/ultramodern.hpp"

extern "C" void recomp_update_inputs(uint8_t*, recomp_context*) {}

extern "C" void sqrtf_recomp(uint8_t*, recomp_context* ctx) {
    ctx->f0.fl = sqrtf(ctx->f12.fl);
}

extern "C" void recomp_puts(uint8_t* rdram, recomp_context* ctx) {
    PTR(char) cur_str = _arg<0, PTR(char)>(rdram, ctx);
    u32 length = _arg<1, u32>(rdram, ctx);
    for (u32 i = 0; i < length; i++) fputc(MEM_B(i, (gpr)cur_str), stderr);
}

extern "C" void recomp_exit(uint8_t*, recomp_context*) { ultramodern::quit(); }

extern "C" void recomp_get_gyro_deltas(uint8_t* rdram, recomp_context* ctx) {
    *_arg<0, float*>(rdram, ctx) = 0.0f; *_arg<1, float*>(rdram, ctx) = 0.0f;
}
extern "C" void recomp_get_mouse_deltas(uint8_t* rdram, recomp_context* ctx) {
    *_arg<0, float*>(rdram, ctx) = 0.0f; *_arg<1, float*>(rdram, ctx) = 0.0f;
}
extern "C" void recomp_powf(uint8_t* rdram, recomp_context* ctx) {
    float a = _arg<0, float>(rdram, ctx);
    float b = ctx->f14.fl;
    _return(ctx, std::pow(a, b));
}
extern "C" void recomp_get_target_framerate(uint8_t* rdram, recomp_context* ctx) {
    int frame_divisor = _arg<0, u32>(rdram, ctx);
    _return(ctx, 60 / (frame_divisor ? frame_divisor : 1));
}
extern "C" void recomp_get_window_resolution(uint8_t* rdram, recomp_context* ctx) {
    gpr width_out = _arg<0, PTR(u32)>(rdram, ctx);
    gpr height_out = _arg<1, PTR(u32)>(rdram, ctx);
    MEM_W(0, width_out) = 320u;     // the 4:3 picture: no widescreen stretch
    MEM_W(0, height_out) = 240u;
}
// The 4:3 picture: the matrix patch keeps the game's own aspect ratio.
extern "C" void recomp_get_target_aspect_ratio(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, _arg<0, float>(rdram, ctx));
}
extern "C" void recomp_get_targeting_mode(uint8_t*, recomp_context* ctx) { _return(ctx, 0); }
extern "C" void recomp_get_bgm_volume(uint8_t*, recomp_context* ctx) { _return(ctx, 1.0f); }
extern "C" void recomp_get_sfx_volume(uint8_t*, recomp_context* ctx) { _return(ctx, 1.0f); }
extern "C" void recomp_get_voice_volume(uint8_t*, recomp_context* ctx) { _return(ctx, 1.0f); }
extern "C" void recomp_get_low_health_beeps_enabled(uint8_t*, recomp_context* ctx) { _return(ctx, (u32)1); }
extern "C" void recomp_time_us(uint8_t*, recomp_context* ctx) {
    _return(ctx, static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(ultramodern::time_since_start()).count()));
}
extern "C" void recomp_get_film_grain_enabled(uint8_t*, recomp_context* ctx) { _return(ctx, (s32)0); }
extern "C" void recomp_load_overlays(uint8_t* rdram, recomp_context* ctx) {
    u32 rom = _arg<0, u32>(rdram, ctx);
    PTR(void) ram = _arg<1, PTR(void)>(rdram, ctx);
    u32 size = _arg<2, u32>(rdram, ctx);
    load_overlays(rom, ram, size);
}
extern "C" void recomp_high_precision_fb_enabled(uint8_t*, recomp_context* ctx) { _return(ctx, (s32)0); }
extern "C" void recomp_get_resolution_scale(uint8_t*, recomp_context* ctx) { _return(ctx, 1.0f); }
extern "C" void recomp_get_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    *_arg<0, s32*>(rdram, ctx) = 0; *_arg<1, s32*>(rdram, ctx) = 0;
}
extern "C" void recomp_get_radio_comm_box_mode(uint8_t*, recomp_context* ctx) { _return<s32>(ctx, 0); }
extern "C" void recomp_get_analog_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    *_arg<0, s32*>(rdram, ctx) = 0; *_arg<1, s32*>(rdram, ctx) = 0;
}
extern "C" void recomp_get_invert_y_axis_mode(uint8_t*, recomp_context* ctx) { _return<s32>(ctx, 0); }
extern "C" void recomp_get_camera_inputs(uint8_t* rdram, recomp_context* ctx) {
    *_arg<0, float*>(rdram, ctx) = 0.0f; *_arg<1, float*>(rdram, ctx) = 0.0f;
}
extern "C" void recomp_set_right_analog_suppressed(uint8_t*, recomp_context*) {}
extern "C" void rmonPrintf_recomp(uint8_t*, recomp_context*) {}
extern "C" void bzero_recomp(uint8_t* rdram, recomp_context* ctx) {
    gpr ptr = _arg<0, PTR(void)>(rdram, ctx);
    u32 size = _arg<1, u32>(rdram, ctx);
    for (u32 i = 0; i < size; i++) MEM_B(i, ptr) = 0;
}
extern "C" void recomp_get_pending_warp(uint8_t*, recomp_context* ctx) { _return(ctx, (u32)0xFFFF); }
extern "C" void recomp_get_pending_set_time(uint8_t*, recomp_context* ctx) { _return(ctx, (u32)0xFFFF); }

extern "C" void __osPfsSelectBank_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 11;
}

extern "C" void __osContRamRead_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 11;
}

extern "C" void __osContRamWrite_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 11;
}

extern "C" void __osViGetCurrentContext_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
}

extern "C" void __osViSwapContext_recomp(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void __osTimerInterrupt_recomp(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void __osGetCause_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
}

extern "C" void __rmonRCPrunning_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
}

extern "C" void __rmonReadWordAt_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
}

extern "C" void __rmonWriteWordTo_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
}

extern "C" void __rmonStepRCP_recomp(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void __rmonGetThreadStatus_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
}

extern "C" void __rmonSendReply_recomp(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void __rmonSendFault_recomp(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void recomp_get_music_volume(uint8_t*, recomp_context* ctx) { _return(ctx, 1.0f); }
extern "C" void recomp_get_ambience_volume(uint8_t*, recomp_context* ctx) { _return(ctx, 1.0f); }
extern "C" void recomp_run_ui_callbacks(uint8_t*, recomp_context*) {}

// 2x speed (GameDesc::on_vi_speed): the main loop's patch runs a step's logic
// twice while it is on (patches/main.c). The music has its own thread and
// keeps its tempo.
#include <atomic>
static std::atomic<bool> g_fast{ false };
void hm64_on_vi_speed(uint8_t*, bool fast) { g_fast.store(fast, std::memory_order_relaxed); }
extern "C" void recomp_hm64_fast(uint8_t*, recomp_context* ctx) { _return(ctx, (s32)(g_fast.load(std::memory_order_relaxed) ? 1 : 0)); }

// Lists the renderer has finished with (patches/main.c waits for the older of
// two frames in flight before the logic writes into its sprite buffers).
extern std::atomic_uint32_t ultramodern_gfx_lists_done;
extern "C" void recomp_hm64_lists_done(uint8_t*, recomp_context* ctx) { _return(ctx, (s32)ultramodern_gfx_lists_done.load()); }
