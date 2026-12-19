#include <TX/TX_Shade.h>
#include <TX/Math/stride.h>

static inline sd_vec3 SampleCompositeCanvas(TX_LayoutComposite *composite, sd_vec2 ts) {
    sd_vec2 uts = sd_vec2_mlsa(sd_vec2_set(composite->top_left.x, composite->top_left.y), ts, sd_float_set(composite->unit));
            uts = sd_vec2_clamp(uts, sd_vec2_zero(), sd_vec2_set(composite->canvas_width - 1, composite->canvas_height - 1));

    sd_int idx = sd_int_mla(sd_float_toi(sd_vx(uts)), sd_float_toi(sd_vy(uts)), sd_int_set(composite->canvas_pitch));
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
    sd_float opacity = sd_float_set(composite->opacity);
    sd_float radius = sd_float_set(composite->border_radius);
    sd_float border2x = sd_float_set(composite->border * 2);
    sd_vec3 border_color = sd_vec3_set(composite->border_r, composite->border_g, composite->border_b);
    sd_vec2 half_dim = sd_vec2_set(composite->half_dim.x, composite->half_dim.y);
    sd_vec3 sample = SampleCompositeCanvas(composite, *fragment->ts);

    sd_vec2 uts = sd_vec2_muls(*fragment->ts, sd_float_set(composite->unit));
    sd_vec2 disp = sd_vec2_sub(uts, half_dim);
    sd_vec2 mirrored = sd_vec2_sub(half_dim, sd_vec2_abs(disp));
    sd_mask quadrant = sd_mask_and(sd_float_lt(sd_vx(mirrored), radius), sd_float_lt(sd_vy(mirrored), radius));

    sd_float edge_dist = sd_float_sel(quadrant,
        sd_float_sub(radius, sd_vec2_length(sd_vec2_subs(mirrored, radius))),
        sd_float_min(sd_vx(mirrored), sd_vy(mirrored))
    );

    sd_float edge_dist2x = sd_float_add(edge_dist, edge_dist);
    sd_float border_dist2x = sd_float_sub(edge_dist2x, border2x);
    sd_float edge_falloff = sd_float_clamp(edge_dist2x, sd_float_zero(), sd_float_one());
    sd_float border_falloff = sd_float_clamp(border_dist2x, sd_float_zero(), sd_float_one());
    sd_vec3 bordered = sd_vec3_blends(border_color, sample, border_falloff);
    sd_vec3 blended = sd_vec3_blends(*fragment->bg, bordered, sd_float_mul(edge_falloff, opacity));
    return sd_vec4_create(blended, sd_float_one());
}

#ifndef SD_SRC_VARIANT

void TX_InitBlend(void *component, void *args) {
    (void)args;
    TX_ShaderCall *shader = component;
    shader->callback = SD_SELECT(TX_ShadeBlend);
}

#endif
