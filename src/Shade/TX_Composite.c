#include <TX/TX_Shade.h>
#include <TX/Math/stride.h>

static inline sd_vec3 SampleCompositeCanvas(TX_LayoutComposite *composite, sd_vec2 ts) {
    sd_vec2 uts = sd_vec2_mlsa(sd_vec2_set(composite->top_left.x, composite->top_left.y), ts, sd_float_set(composite->unit));
            uts = sd_vec2_clamp(uts, sd_vec2_zero(), sd_vec2_set(composite->width - 1, composite->height - 1));

    sd_int idx = sd_int_mla(sd_float_toi(sd_vx(uts)), sd_float_toi(sd_vy(uts)), sd_int_set(composite->pitch));
    return sd_vec3_gather_strided(composite->color, idx);
}

SD_CALL sd_vec4 SD_VARIANT(TX_ShadeBlend)(void *state, sd_vec4 col, TX_ShaderParams *fragment) {
    (void)state;   
    sd_vec3 blend = sd_vec3_blends(sd_vxyz(*fragment->bg), sd_vxyz(col), sd_vw(col));
    return sd_vec4_create(blend, sd_float_one());
}

SD_CALL sd_vec4 SD_VARIANT(TX_ShadeLayoutBackward)(void *state, sd_vec4 col, TX_ShaderParams *fragment) {
    (void)col;
    TX_LayoutComposite *composite = state;
    sd_vec3 sample = SampleCompositeCanvas(composite, *fragment->ts);
    *fragment->bg = sample;
    return sd_vec4_create(sample, sd_float_one());
}

SD_CALL sd_vec4 SD_VARIANT(TX_ShadeLayoutForward)(void *state, sd_vec4 col, TX_ShaderParams *fragment) {
    (void)col;
    TX_LayoutComposite *composite = state;
    sd_vec3 sample = SampleCompositeCanvas(composite, *fragment->ts);
    sd_vec3 blended = sd_vec3_blends(*fragment->bg, sample, sd_float_set(composite->opacity));
    return sd_vec4_create(blended, sd_float_one());
}

#ifndef SD_SRC_VARIANT

void TX_InitBlend(void *component, void *args) {
    (void)args;
    TX_ShaderCall *shader = component;
    shader->callback = SD_SELECT(TX_ShadeBlend);
}

#endif
