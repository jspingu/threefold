#include <TX/TX_Shade.h>
#include <TX/Math/stride.h>

SD_CALL sd_vec4 SD_VARIANT(TX_ShadeBackground)(void *state, sd_vec4 col, TX_ShaderParams *fragment) {
    (void)state, (void)col;
    return *fragment->bg;
}

SD_CALL sd_vec4 SD_VARIANT(TX_ShadeBlend)(void *state, sd_vec4 col, TX_ShaderParams *fragment) {
    (void)state;   
    sd_vec3 blend = sd_vec3_blends(sd_vxyz(*fragment->bg), sd_vxyz(col), sd_vw(col));
    return sd_vec4_create(blend, sd_vw(col));
}

SD_CALL sd_vec4 SD_VARIANT(TX_ShadeLayoutComposite)(void *state, sd_vec4 col, TX_ShaderParams *fragment) {
    TX_LayoutComposite *composite = state;

    sd_vec2 uts = sd_vec2_muls(*fragment->ts, sd_float_set(composite->unit));
            uts = sd_vec2_clamp(uts, sd_vec2_zero(), sd_vec2_set(composite->width - 1, composite->height - 1));

    sd_int idx = sd_int_mla(sd_float_toi(sd_vx(uts)), sd_float_toi(sd_vy(uts)), sd_int_set(composite->pitch));
    sd_vec4 sample = sd_vec4_gather_strided(composite->color, idx);
    sd_vec3 blend = sd_vec3_blends(sd_vxyz(col), sd_vxyz(sample), sd_vw(sample));
    return sd_vec4_create(blend, sd_vw(col));
}

#ifndef SD_SRC_VARIANT

void TX_InitBackground(void *component, void *args) {
    (void)args;
    TX_ShaderCall *shader = component;
    shader->callback = SD_SELECT(TX_ShadeBackground);
}

void TX_InitBlend(void *component, void *args) {
    (void)args;
    TX_ShaderCall *shader = component;
    shader->callback = SD_SELECT(TX_ShadeBlend);
}

void TX_InitLayoutComposite(void *component, void *args) {
    (void)args;
    TX_ShaderCall *shader = component;
    shader->callback = SD_SELECT(TX_ShadeLayoutComposite);
    shader->state = SDL_malloc(sizeof(TX_LayoutComposite));
}

#endif
