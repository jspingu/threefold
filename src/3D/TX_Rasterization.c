#include <SDL3/SDL.h>
#include <TX/ECS.h>
#include <TX/TX_Bitmap.h>
#include <TX/Collections/List.h>
#include <TX/Math/linalg.h>
#include <TX/Math/stride.h>

#include "TX_3D_c.h"

static inline void swap(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

/* 
 * Vectorized top-left rounding function for rasterization
 * Computes ceil(f - 0.5), valid for -0.5 < f < 8388609
 */
static inline sd_int vectorized_roundtl(sd_float f) {
    sd_float trunc = sd_float_trunc(f);
    sd_float next = sd_float_add(trunc, sd_float_one());
    sd_float next_dulp = sd_int_asf(sd_int_sub(sd_float_asi(next), sd_int_set(1)));
    sd_float mid = sd_float_add(trunc, sd_float_set(0.5));
    sd_float disp = sd_float_sub(next_dulp, mid);
    return sd_float_toi(sd_float_add(f, disp));
}

static inline int roundtl(float f) {
    return SDL_ceilf(f - 0.5);
}

static int PlanarDisplacementSign(const vec3 to[3], const vec3 from[3]) {
    vec3 nrml = vec3_cross(vec3_sub(from[1], from[0]), vec3_sub(from[2], from[0]));
    float dp_point = vec3_dot(nrml, from[0]);
    int pos = 0, neg = 0;

    for (int i = 0; i < 3; ++i) {
        float dp = vec3_dot(nrml, to[i]) - dp_point;

        if (dp > 0)
            pos = 1;
        else if (dp < 0)
            neg = -1;
    }

    return pos + neg;
}

static int CompareTriangles(const void *a, const void *b) {
    const TX_TriangleDraw *tri_a = a;
    const TX_TriangleDraw *tri_b = b;

    int disp_a = PlanarDisplacementSign(tri_a->vs_verts, tri_b->vs_verts);
    int disp_b = PlanarDisplacementSign(tri_b->vs_verts, tri_a->vs_verts);

    if (disp_a != disp_b)
        return disp_a ? disp_a : -disp_b;

    float z_a = (tri_a->vs_verts[0].z + tri_a->vs_verts[1].z + tri_a->vs_verts[2].z) / 3;
    float z_b = (tri_b->vs_verts[0].z + tri_b->vs_verts[1].z + tri_b->vs_verts[2].z) / 3;
    return z_a < z_b ? 1 : z_a > z_b ? -1 : 0;
}

void SD_VARIANT(TX_ScanLinear)(ECS_Handle *self, TX_Canvas *canvas, TX_CanvasTile tile, TX_TriangleDraw *triangle, int triangle_bounds[2]) {
    xform3 scalar_vs2ws_xform = TX_GetTransform(self);

    sd_vec3 vs2ws_xform_i = sd_vec3_set(scalar_vs2ws_xform.basis.x.x, scalar_vs2ws_xform.basis.x.y, scalar_vs2ws_xform.basis.x.z);
    sd_vec3 vs2ws_xform_j = sd_vec3_set(scalar_vs2ws_xform.basis.y.x, scalar_vs2ws_xform.basis.y.y, scalar_vs2ws_xform.basis.y.z);
    sd_vec3 vs2ws_xform_k = sd_vec3_set(scalar_vs2ws_xform.basis.z.x, scalar_vs2ws_xform.basis.z.y, scalar_vs2ws_xform.basis.z.z);

    sd_vec2 origin = sd_vec2_set(triangle->ss_verts[0].x ,triangle->ss_verts[0].y);
    sd_vec2 ab = sd_vec2_sub(sd_vec2_set(triangle->ss_verts[1].x, triangle->ss_verts[1].y), origin);
    sd_vec2 ac = sd_vec2_sub(sd_vec2_set(triangle->ss_verts[2].x, triangle->ss_verts[2].y), origin);

    sd_float inv_disc = sd_float_rcp(sd_float_sub(sd_float_mul(sd_vx(ab), sd_vy(ac)), sd_float_mul(sd_vy(ab), sd_vx(ac))));

    sd_vec2 inv_xform_i = sd_vec2_muls(sd_vec2_create(sd_vy(ac), sd_float_negate(sd_vy(ab))), inv_disc);
    sd_vec2 inv_xform_j = sd_vec2_muls(sd_vec2_create(sd_float_negate(sd_vx(ac)), sd_vx(ab)), inv_disc);

    sd_vec3 origin_vs = sd_vec3_set(triangle->vs_verts[0].x, triangle->vs_verts[0].y, triangle->vs_verts[0].z);
    sd_vec3 ab_vs = sd_vec3_sub(sd_vec3_set(triangle->vs_verts[1].x, triangle->vs_verts[1].y, triangle->vs_verts[1].z), origin_vs);
    sd_vec3 ac_vs = sd_vec3_sub(sd_vec3_set(triangle->vs_verts[2].x, triangle->vs_verts[2].y, triangle->vs_verts[2].z), origin_vs);

    sd_vec3 vs_xform_i = sd_vec3_mlsa(sd_vec3_muls(ab_vs, sd_vx(inv_xform_i)), ac_vs, sd_vy(inv_xform_i));
    sd_vec3 vs_xform_j = sd_vec3_mlsa(sd_vec3_muls(ab_vs, sd_vx(inv_xform_j)), ac_vs, sd_vy(inv_xform_j));

    sd_vec3 origin_nrml = sd_vec3_set(triangle->vs_nrmls[0].x, triangle->vs_nrmls[0].y, triangle->vs_nrmls[0].z);
    sd_vec3 ab_nrml = sd_vec3_sub(sd_vec3_set(triangle->vs_nrmls[1].x, triangle->vs_nrmls[1].y, triangle->vs_nrmls[1].z), origin_nrml);
    sd_vec3 ac_nrml = sd_vec3_sub(sd_vec3_set(triangle->vs_nrmls[2].x, triangle->vs_nrmls[2].y, triangle->vs_nrmls[2].z), origin_nrml);

    sd_vec3 nrml_xform_i = sd_vec3_mlsa(sd_vec3_muls(ab_nrml, sd_vx(inv_xform_i)), ac_nrml, sd_vy(inv_xform_i));
    sd_vec3 nrml_xform_j = sd_vec3_mlsa(sd_vec3_muls(ab_nrml, sd_vx(inv_xform_j)), ac_nrml, sd_vy(inv_xform_j));

    sd_vec2 origin_ts = sd_vec2_set(triangle->ts_verts[0].x, triangle->ts_verts[0].y);
    sd_vec2 ab_ts = sd_vec2_sub(sd_vec2_set(triangle->ts_verts[1].x, triangle->ts_verts[1].y), origin_ts);
    sd_vec2 ac_ts = sd_vec2_sub(sd_vec2_set(triangle->ts_verts[2].x, triangle->ts_verts[2].y), origin_ts);
    
    sd_vec2 ts_xform_i = sd_vec2_mlsa(sd_vec2_muls(ab_ts, sd_vx(inv_xform_i)), ac_ts, sd_vy(inv_xform_i));
    sd_vec2 ts_xform_j = sd_vec2_mlsa(sd_vec2_muls(ab_ts, sd_vx(inv_xform_j)), ac_ts, sd_vy(inv_xform_j));

    vec3 scalar_nrml = vec3_cross(vec3_sub(triangle->vs_verts[1], triangle->vs_verts[0]), vec3_sub(triangle->vs_verts[2], triangle->vs_verts[0]));
    sd_vec3 nrml = sd_vec3_set(scalar_nrml.x, scalar_nrml.y, scalar_nrml.z);

    for (int i = triangle_bounds[0]; i < triangle_bounds[1]; ++i) {
        int base = i * sd_bounding_length(canvas->width);

        int left = sd_int_loads(tile.scanlines[0], i - tile.top);
        int right = sd_int_loads(tile.scanlines[1], i - tile.top);
        int sd_left = sd_qot(left);
        int sd_right = sd_bounding_length(right);

        for (int j = sd_left; j < sd_right; ++j) {
            sd_vec2 ss = sd_vec2_create(
                sd_float_add(sd_float_range(), sd_float_set(j * sd_length() + 0.5)),
                sd_float_set(i + 0.5)
            );

            sd_vec2 relative = sd_vec2_sub(ss, origin);

            sd_vec3 fragment_vs = sd_vec3_mlsa(origin_vs, vs_xform_i, sd_vx(relative));
                    fragment_vs = sd_vec3_mlsa(fragment_vs, vs_xform_j, sd_vy(relative));

            sd_float inv_z = sd_float_rcp(sd_vz(fragment_vs));
            sd_vec3 fragment_nrml;

            if (triangle->flags & TX_RASTERIZER_INTERPOLATE_NORMALS) {
                fragment_nrml = sd_vec3_mlsa(origin_nrml, nrml_xform_i, sd_vx(relative));
                fragment_nrml = sd_vec3_mlsa(fragment_nrml, nrml_xform_j, sd_vy(relative));
            } else fragment_nrml = nrml;

            fragment_nrml = sd_vec3_normalize(fragment_nrml);

            sd_vec2 fragment_ts = sd_vec2_mlsa(origin_ts, ts_xform_i, sd_vx(relative));
                    fragment_ts = sd_vec2_mlsa(fragment_ts, ts_xform_j, sd_vy(relative));

            sd_vec4 col;
            sd_vec3 bg = sd_vec3_load(canvas->color, base + j);
            sd_vec3 fragment_bg = bg;
            sd_float bg_z = sd_float_load(canvas->depth, base + j);
            sd_mask mask = sd_float_between(sd_vx(ss), sd_float_set(left), sd_float_set(right));

            TX_ShaderParams fragment = {
                .bg = &fragment_bg,
                .vs = &fragment_vs,
                .nrml = &fragment_nrml,
                .ts = &fragment_ts,
                .vs2ws_xform = { &vs2ws_xform_i, &vs2ws_xform_j, &vs2ws_xform_k }
            };

            for (TX_ShaderCall *shader = triangle->shader_pipeline; shader->callback; ++shader)
                col = shader->callback(shader->state, col, &fragment);

            if (triangle->flags & TX_RASTERIZER_ALPHA_SCISSOR)
                mask = sd_mask_and(mask, sd_float_gt(sd_vw(col), sd_float_zero()));

            if (triangle->flags & TX_RASTERIZER_TEST_DEPTH)
                mask = sd_mask_and(mask, sd_float_gt(inv_z, bg_z));

            if (triangle->flags & TX_RASTERIZER_WRITE_DEPTH)
                sd_float_store(canvas->depth, base + j, sd_float_sel(mask, inv_z, bg_z));

            sd_vec3_store(canvas->color, base + j, sd_vec3_sel(mask, sd_vxyz(col), bg));
        }
    }
}

void SD_VARIANT(TX_ScanPerspective)(ECS_Handle *self, TX_Canvas *canvas, TX_CanvasTile tile, TX_TriangleDraw *triangle, int triangle_bounds[2]) {
    TX_PerspectiveFOV *perspective_fov = ECS_GetComponent(self, TX_3D.PerspectiveFOV);
    xform3 scalar_vs2ws_xform = TX_GetTransform(self);

    sd_vec3 vs2ws_xform_i = sd_vec3_set(scalar_vs2ws_xform.basis.x.x, scalar_vs2ws_xform.basis.x.y, scalar_vs2ws_xform.basis.x.z);
    sd_vec3 vs2ws_xform_j = sd_vec3_set(scalar_vs2ws_xform.basis.y.x, scalar_vs2ws_xform.basis.y.y, scalar_vs2ws_xform.basis.y.z);
    sd_vec3 vs2ws_xform_k = sd_vec3_set(scalar_vs2ws_xform.basis.z.x, scalar_vs2ws_xform.basis.z.y, scalar_vs2ws_xform.basis.z.z);

    sd_vec3 origin = sd_vec3_set(triangle->vs_verts[0].x, triangle->vs_verts[0].y, triangle->vs_verts[0].z);
    sd_vec3 ab = sd_vec3_sub(sd_vec3_set(triangle->vs_verts[1].x, triangle->vs_verts[1].y, triangle->vs_verts[1].z), origin);
    sd_vec3 ac = sd_vec3_sub(sd_vec3_set(triangle->vs_verts[2].x, triangle->vs_verts[2].y, triangle->vs_verts[2].z), origin);

    sd_vec3 nrml = sd_vec3_cross(ab, ac);
    sd_float inv_nrml_disp = sd_float_rcp(sd_vec3_dot(origin, nrml));

    sd_vec3 perp_ab = sd_vec3_cross(nrml, ab);
    sd_vec3 perp_ac = sd_vec3_cross(ac, nrml);

    sd_float inv_pgram_area = sd_float_rcp(sd_vec3_dot(ab, perp_ac));

    sd_vec2 inv_xform_i = sd_vec2_muls(sd_vec2_create(sd_vx(perp_ac), sd_vx(perp_ab)), inv_pgram_area);
    sd_vec2 inv_xform_j = sd_vec2_muls(sd_vec2_create(sd_vy(perp_ac), sd_vy(perp_ab)), inv_pgram_area);
    sd_vec2 inv_xform_k = sd_vec2_muls(sd_vec2_create(sd_vz(perp_ac), sd_vz(perp_ab)), inv_pgram_area);

    sd_vec3 origin_nrml = sd_vec3_set(triangle->vs_nrmls[0].x, triangle->vs_nrmls[0].y, triangle->vs_nrmls[0].z);
    sd_vec3 ab_nrml = sd_vec3_sub(sd_vec3_set(triangle->vs_nrmls[1].x, triangle->vs_nrmls[1].y, triangle->vs_nrmls[1].z), origin_nrml);
    sd_vec3 ac_nrml = sd_vec3_sub(sd_vec3_set(triangle->vs_nrmls[2].x, triangle->vs_nrmls[2].y, triangle->vs_nrmls[2].z), origin_nrml);

    sd_vec3 nrml_xform_i = sd_vec3_mlsa(sd_vec3_muls(ab_nrml, sd_vx(inv_xform_i)), ac_nrml, sd_vy(inv_xform_i));
    sd_vec3 nrml_xform_j = sd_vec3_mlsa(sd_vec3_muls(ab_nrml, sd_vx(inv_xform_j)), ac_nrml, sd_vy(inv_xform_j));
    sd_vec3 nrml_xform_k = sd_vec3_mlsa(sd_vec3_muls(ab_nrml, sd_vx(inv_xform_k)), ac_nrml, sd_vy(inv_xform_k));

    sd_vec2 origin_ts = sd_vec2_set(triangle->ts_verts[0].x, triangle->ts_verts[0].y);
    sd_vec2 ab_ts = sd_vec2_sub(sd_vec2_set(triangle->ts_verts[1].x, triangle->ts_verts[1].y), origin_ts);
    sd_vec2 ac_ts = sd_vec2_sub(sd_vec2_set(triangle->ts_verts[2].x, triangle->ts_verts[2].y), origin_ts);

    sd_vec2 ts_xform_i = sd_vec2_mlsa(sd_vec2_muls(ab_ts, sd_vx(inv_xform_i)), ac_ts, sd_vy(inv_xform_i));
    sd_vec2 ts_xform_j = sd_vec2_mlsa(sd_vec2_muls(ab_ts, sd_vx(inv_xform_j)), ac_ts, sd_vy(inv_xform_j));
    sd_vec2 ts_xform_k = sd_vec2_mlsa(sd_vec2_muls(ab_ts, sd_vx(inv_xform_k)), ac_ts, sd_vy(inv_xform_k));

    sd_vec2 midpoint = sd_vec2_set(canvas->width * 0.5, canvas->height * 0.5);
    sd_float normalize_ss = sd_float_mul(sd_float_set(perspective_fov->tan_half_fov), sd_float_rcp(sd_vx(midpoint)));

    for (int i = triangle_bounds[0]; i < triangle_bounds[1]; ++i) {
        int base = i * sd_bounding_length(canvas->width);
        
        int left = sd_int_loads(tile.scanlines[0], i - tile.top);
        int right = sd_int_loads(tile.scanlines[1], i - tile.top);
        int sd_left = sd_qot(left);
        int sd_right = sd_bounding_length(right);

        for (int j = sd_left; j < sd_right; ++j) {
            sd_float fragment_x = sd_float_add(sd_float_range(), sd_float_set(j * sd_length() + 0.5));
            sd_float fragment_y = sd_float_set(i + 0.5);

            sd_vec2 proj_plane = sd_vec2_muls(sd_vec2_sub(
                sd_vec2_create(fragment_x, sd_vy(midpoint)),
                sd_vec2_create(sd_vx(midpoint), fragment_y)
            ), normalize_ss);

            sd_vec3 ray = sd_vec3_create(proj_plane, sd_float_one());
            sd_float inv_z = sd_float_mul(sd_vec3_dot(ray, nrml), inv_nrml_disp);
            sd_float fragment_z = sd_float_rcp(inv_z);
            sd_vec3 fragment_vs = sd_vec3_muls(ray, fragment_z);
            sd_vec3 relative = sd_vec3_sub(fragment_vs, origin);
            sd_vec3 fragment_nrml;

            if (triangle->flags & TX_RASTERIZER_INTERPOLATE_NORMALS) {
                fragment_nrml = sd_vec3_mlsa(origin_nrml, nrml_xform_i, sd_vx(relative));
                fragment_nrml = sd_vec3_mlsa(fragment_nrml, nrml_xform_j, sd_vy(relative));
                fragment_nrml = sd_vec3_mlsa(fragment_nrml, nrml_xform_k, sd_vz(relative));
            } else fragment_nrml = nrml;

            fragment_nrml = sd_vec3_normalize(fragment_nrml);

            sd_vec2 fragment_ts = sd_vec2_mlsa(origin_ts, ts_xform_i, sd_vx(relative));
                    fragment_ts = sd_vec2_mlsa(fragment_ts, ts_xform_j, sd_vy(relative));
                    fragment_ts = sd_vec2_mlsa(fragment_ts, ts_xform_k, sd_vz(relative));

            sd_vec4 col;
            sd_vec3 bg = sd_vec3_load(canvas->color, base + j);
            sd_vec3 fragment_bg = bg;
            sd_float bg_z = sd_float_load(canvas->depth, base + j);
            sd_mask mask = sd_float_between(fragment_x, sd_float_set(left), sd_float_set(right));

            TX_ShaderParams fragment = {
                .bg = &fragment_bg,
                .vs = &fragment_vs,
                .nrml = &fragment_nrml,
                .ts = &fragment_ts,
                .vs2ws_xform = { &vs2ws_xform_i, &vs2ws_xform_j, &vs2ws_xform_k }
            };

            for (TX_ShaderCall *shader = triangle->shader_pipeline; shader->callback; ++shader)
                col = shader->callback(shader->state, col, &fragment);

            if (triangle->flags & TX_RASTERIZER_ALPHA_SCISSOR)
                mask = sd_mask_and(mask, sd_float_gt(sd_vw(col), sd_float_zero()));

            if (triangle->flags & TX_RASTERIZER_TEST_DEPTH)
                mask = sd_mask_and(mask, sd_float_gt(inv_z, bg_z));

            if (triangle->flags & TX_RASTERIZER_WRITE_DEPTH)
                sd_float_store(canvas->depth, base + j, sd_float_sel(mask, inv_z, bg_z));

            sd_vec3_store(canvas->color, base + j, sd_vec3_sel(mask, sd_vxyz(col), bg));
        }
    }
}

static void Span(TX_CanvasTile tile, TX_TriangleDraw *triangle, int triangle_bounds[2]) {
    /* Sort by ascending y */
    vec2 *ss = triangle->ss_verts;
    int idxs[] = { 0, 1, 2 };

    if (ss[idxs[0]].y > ss[idxs[1]].y) swap(&idxs[0], &idxs[1]);
    if (ss[idxs[1]].y > ss[idxs[2]].y) swap(&idxs[1], &idxs[2]);
    if (ss[idxs[0]].y > ss[idxs[1]].y) swap(&idxs[0], &idxs[1]);

    /* True if long edge is left edge */
    bool le_left = ((idxs[0] + 2) % 3 == idxs[2]);
    size_t sd_top = sd_qot(triangle_bounds[0]);
    size_t sd_bottom = sd_bounding_length(triangle_bounds[1]);

    sd_float grad01 = sd_float_set((ss[idxs[1]].x - ss[idxs[0]].x) / (ss[idxs[1]].y - ss[idxs[0]].y));
    sd_float grad12 = sd_float_set((ss[idxs[2]].x - ss[idxs[1]].x) / (ss[idxs[2]].y - ss[idxs[1]].y));
    sd_float grad02 = sd_float_set((ss[idxs[2]].x - ss[idxs[0]].x) / (ss[idxs[2]].y - ss[idxs[0]].y));
    sd_float x0 = sd_float_set(ss[idxs[0]].x), y0 = sd_float_set(ss[idxs[0]].y);
    sd_float x1 = sd_float_set(ss[idxs[1]].x), y1 = sd_float_set(ss[idxs[1]].y);
    sd_float tl = sd_float_set(tile.left), tr = sd_float_set(tile.right);

    for (size_t i = sd_top; i < sd_bottom; ++i) {
        sd_float y = sd_float_add(sd_float_range(), sd_float_set(i * sd_length() + 0.5));
        sd_float disp0 = sd_float_sub(y, y0);
        sd_float disp1 = sd_float_sub(y, y1);
        sd_float x01 = sd_float_mla(x0, grad01, disp0);
        sd_float x12 = sd_float_mla(x1, grad12, disp1);
        sd_float x02 = sd_float_mla(x0, grad02, disp0);

        /*
         * This must be a less-than comparison, or there will be a NaN edge case when y == y1 on a top horizontal edge
         * Top-left rounding guarantees that y != y1 for bottom horizontal edges, so this should be safe
         */
        sd_mask lt1 = sd_float_lt(y, y1);
        sd_float srt = sd_float_sel(lt1, x01, x12);
        sd_int left = vectorized_roundtl(sd_float_clamp(le_left ? x02 : srt, tl, tr));
        sd_int right = vectorized_roundtl(sd_float_clamp(le_left ? srt : x02, tl, tr));

        sd_int_store(tile.scanlines[0], i - sd_qot(tile.top), left);
        sd_int_store(tile.scanlines[1], i - sd_qot(tile.top), right);
    }
}

static void RenderToCanvasTile(TX_RasterWorkerData *wd, TX_CanvasTile tile) {
    size_t sd_width = sd_bounding_length(wd->canvas->width);

    /* Reset depth */
    if (wd->rasterizer->reset_depth)
        for (int i = tile.top; i < tile.bottom; ++i)
            for (size_t j = sd_qot(tile.left); j < sd_bounding_length(tile.right); ++j)
                sd_float_store(wd->canvas->depth, i * sd_width + j, sd_float_zero());

    /* Draw queued triangles for this tile */
    List_ForEach(tile.triangle_idxs, i, {
        TX_TriangleDraw *triangle = List_GetAddress(wd->rasterizer->triangles, i);

        int triangle_bounds[2] = {
            SDL_max(triangle->top, tile.top),
            SDL_min(triangle->bottom, tile.bottom)
        };

        Span(tile, triangle, triangle_bounds);
        wd->rasterizer->scan(wd->entity, wd->canvas, tile, triangle, triangle_bounds);
    });
}

static void QueueFlagBatchTriangles(ECS_Handle *self, TX_Canvas *canvas, TX_FlagBatch *fb) {
    TX_Rasterizer *rasterizer = ECS_GetComponent(self, TX_3D.Rasterizer);

    List_ForEach(fb->instances, instance, {
        TX_MeshFace *faces = instance->geometry->mesh->faces;
        size_t nfaces = instance->geometry->mesh->nfaces;

        for (size_t i = 0; i < nfaces; ++i) {
            vec3 vs_verts[3];

            SDL_memcpy(vs_verts, &(sd_vec3_scalar [3]) {
                sd_vec3_loads(instance->geometry->vs_verts, faces[i].idx_verts[0]),
                sd_vec3_loads(instance->geometry->vs_verts, faces[i].idx_verts[1]),
                sd_vec3_loads(instance->geometry->vs_verts, faces[i].idx_verts[2])
            }, sizeof(vec3 [3]));

            /* Perform near plane clipping */
            vec2 ss_verts[3];
            vec2 clipped[4];
            int nclipped = 0;

            SDL_memcpy(ss_verts, (sd_vec2_scalar [3]) {
                sd_vec2_loads(instance->geometry->ss_verts, faces[i].idx_verts[0]),
                sd_vec2_loads(instance->geometry->ss_verts, faces[i].idx_verts[1]),
                sd_vec2_loads(instance->geometry->ss_verts, faces[i].idx_verts[2]),
            }, sizeof(vec2 [3]));

            for (int j = 0; j < 3; ++j) {
                vec3 curr = vs_verts[j];
                vec3 next = vs_verts[(j + 1) % 3];
                float near = rasterizer->near;

                if (curr.z >= rasterizer->near)
                    clipped[nclipped++] = ss_verts[j];

                if ((curr.z < near && next.z > near) || (curr.z > near && next.z < near)) {
                    vec3 disp = vec3_sub(next, curr);
                    vec3 intersect = vec3_add(curr, vec3_mul(disp, (rasterizer->near - curr.z) / disp.z));

                    sd_vec2 projected = rasterizer->project(self,
                        sd_vec3_set(intersect.x, intersect.y, rasterizer->near),
                        sd_vec2_set(canvas->width * 0.5, canvas->height * 0.5)
                    );

                    sd_vec2_scalar projected_scalar = sd_vec2_first(projected);
                    SDL_memcpy(clipped + nclipped++, &projected_scalar, sizeof(vec2));
                }
            }

            /* Triangle fan clipped verticies */
            for (int j = 1; j < nclipped - 1; ++j) {
                bool verts_cw = vec2_dot(
                    vec2_orthogonal(vec2_sub(clipped[j], clipped[0])),
                    vec2_sub(clipped[j + 1], clipped[0])
                ) > 0;

                if (fb->flags & TX_RASTERIZER_CULL_BACKFACE && !verts_cw)
                    continue;

                int bbox_left   = roundtl(SDL_min(clipped[0].x, SDL_min(clipped[j].x, clipped[j + 1].x)));
                int bbox_right  = roundtl(SDL_max(clipped[0].x, SDL_max(clipped[j].x, clipped[j + 1].x)));
                int bbox_top    = roundtl(SDL_min(clipped[0].y, SDL_min(clipped[j].y, clipped[j + 1].y)));
                int bbox_bottom = roundtl(SDL_max(clipped[0].y, SDL_max(clipped[j].y, clipped[j + 1].y)));

                TX_TriangleDraw triangle = {
                    .shader_pipeline = instance->shader_pipeline,
                    .left = bbox_left,
                    .right = bbox_right,
                    .top = bbox_top,
                    .bottom = bbox_bottom,
                    .flags = fb->flags
                };

                SDL_memcpy(triangle.vs_verts, (vec3 [3]) { vs_verts[0], vs_verts[1 + !verts_cw], vs_verts[1 + verts_cw] }, sizeof(vec3 [3]));
                SDL_memcpy(triangle.ss_verts, (vec2 [3]) { clipped[0], clipped[j + !verts_cw], clipped[j + verts_cw] }, sizeof(vec2 [3]));

                if (instance->geometry->vs_nrmls)
                    SDL_memcpy(triangle.vs_nrmls, (sd_vec3_scalar [3]) {
                        sd_vec3_loads(instance->geometry->vs_nrmls, faces[i].idx_verts[0]),
                        sd_vec3_loads(instance->geometry->vs_nrmls, faces[i].idx_verts[1 + !verts_cw]),
                        sd_vec3_loads(instance->geometry->vs_nrmls, faces[i].idx_verts[1 + verts_cw])
                    }, sizeof(vec3 [3]));

                if (instance->geometry->mesh->ts_verts)
                    SDL_memcpy(triangle.ts_verts, (vec2 [3]) {
                        instance->geometry->mesh->ts_verts[faces[i].idx_tverts[0]],
                        instance->geometry->mesh->ts_verts[faces[i].idx_tverts[1 + !verts_cw]],
                        instance->geometry->mesh->ts_verts[faces[i].idx_tverts[1 + verts_cw]]
                    }, sizeof(vec2 [3]));

                /* Queue triangle draw to rasterizer */
                List_Push(rasterizer->triangles, triangle);
            }
        }
    });
}

static void QueueRenderBatchTriangles(ECS_Handle *self, TX_Canvas *canvas, TX_RenderBatch rb) {
    static_assert(TX_RASTERIZER_SORT_TRIANGLES == TX_RASTERIZER_FLAG_COMBINATIONS >> 1, "TX_RASTERIZER_SORT_TRIANGLES must be the last flag");
    TX_Rasterizer *rasterizer = ECS_GetComponent(self, TX_3D.Rasterizer);
    size_t sort_start;

    for (int flags = 0; flags < TX_RASTERIZER_FLAG_COMBINATIONS; ++flags) {
        TX_FlagBatch *fb = rb.flag_batches[flags];

        if (flags == TX_RASTERIZER_SORT_TRIANGLES)
            sort_start = List_Length(rasterizer->triangles);

        if (fb)
            QueueFlagBatchTriangles(self, canvas, fb);
    }

    SDL_qsort(List_GetAddress(rasterizer->triangles, sort_start), List_Length(rasterizer->triangles) - sort_start, sizeof(TX_TriangleDraw), CompareTriangles);
}

int SD_VARIANT(TX_RasterWorker)(void *data) {
    TX_RasterWorkerData *wd = data;
    int tile_index;
loop:
    SDL_WaitSemaphore(wd->worker_wake);

    if (wd->exit)
        goto exit;

    while ((tile_index = SDL_AtomicIncRef(wd->tile_ref)) < wd->canvas->ntiles) {
        TX_CanvasTile tile = wd->canvas->tiles[tile_index];
        RenderToCanvasTile(wd, tile);
    }

    SDL_SignalSemaphore(wd->worker_rest);
    goto loop;
exit:
    return 0;
}

void SD_VARIANT(TX_RenderWorld)(ECS_Handle *self, ECS_Handle *world_ent, ECS_Handle *canvas_ent, size_t *render_batch) {
    TX_Rasterizer *rasterizer = ECS_GetComponent(self, TX_3D.Rasterizer);
    TX_World *world = ECS_GetComponent(world_ent, TX_3D.World);
    TX_Canvas *canvas = ECS_GetComponent(canvas_ent, TX_Bitmap.Canvas);
    TX_RasterThreadPool *pool = ECS_GetComponent(rasterizer->thread_pool, TX_3D.RasterThreadPool);

    /* Propagate world to view space transform */
    List(TX_WorldGeometry *) *geometry = world->geometry;
    xform3 cam_xform = TX_GetTransform(self);

    xform3 ws2vs_xform = {
        mat3x3_transpose(cam_xform.basis),
        vec3_mul(mat3x3_mul(mat3x3_transpose(cam_xform.basis), cam_xform.translation), -1)
    };

    TX_PropagateTransform(world_ent, ws2vs_xform);

    for (size_t i = 0; i < List_Length(geometry); ++i) {
        /* Skip geometry with no instances, or geometry that is not instanced in the specified render batch */
        TX_WorldGeometry *wg = List_Get(geometry, i);
        size_t ninstances = List_Length(wg->instances);

        if (!ninstances)
            continue;

        if (render_batch) {
            bool in_batch = false;

            for (size_t j = 0; j < List_Length(wg->instances); ++j) {
                TX_RenderInstance *instance = List_Get(wg->instances, j);

                if (instance->render_batch == *render_batch) {
                    in_batch = true;
                    break;
                }
            }

            if (!in_batch)
                continue;
        }

        /* Transform geometry to view space */
        size_t sd_count = sd_bounding_length(wg->mesh->nverts);

        sd_vec3 translation = sd_vec3_set(
            wg->xform.translation.x,
            wg->xform.translation.y,
            wg->xform.translation.z
        );

        sd_vec3 sd_xform_i = sd_vec3_set(wg->xform.basis.x.x, wg->xform.basis.x.y, wg->xform.basis.x.z);
        sd_vec3 sd_xform_j = sd_vec3_set(wg->xform.basis.y.x, wg->xform.basis.y.y, wg->xform.basis.y.z);
        sd_vec3 sd_xform_k = sd_vec3_set(wg->xform.basis.z.x, wg->xform.basis.z.y, wg->xform.basis.z.z);

        for (size_t j = 0; j < sd_count; ++j) {
            sd_vec3 ws_vert = sd_vec3_load(wg->mesh->ws_verts, j);

            sd_vec3 vs_vert = sd_vec3_mlsa(translation, sd_xform_i, sd_vx(ws_vert));
                    vs_vert = sd_vec3_mlsa(vs_vert, sd_xform_j, sd_vy(ws_vert));
                    vs_vert = sd_vec3_mlsa(vs_vert, sd_xform_k, sd_vz(ws_vert));

            sd_vec3_store(wg->vs_verts, j, vs_vert);

            if (wg->vs_nrmls) {
                sd_vec3 ws_nrml = sd_vec3_load(wg->mesh->ws_nrmls, j);

                sd_vec3 vs_nrml = sd_vec3_muls(sd_xform_i, sd_vx(ws_nrml));
                        vs_nrml = sd_vec3_mlsa(vs_nrml, sd_xform_j, sd_vy(ws_nrml));
                        vs_nrml = sd_vec3_mlsa(vs_nrml, sd_xform_k, sd_vz(ws_nrml));

                sd_vec3_store(wg->vs_nrmls, j, sd_vec3_normalize(vs_nrml));
            }

            sd_vec2_store(wg->ss_verts, j, rasterizer->project(self, vs_vert, sd_vec2_set(canvas->width * 0.5, canvas->height * 0.5)));
        }
    }

    /* Rebuild the triangle queue */
    List_Clear(rasterizer->triangles);

    for (int i = 0; i < canvas->ntiles; ++i)
        List_Clear(canvas->tiles[i].triangle_idxs);

    if (render_batch && *render_batch < List_Length(world->render_batches))
        QueueRenderBatchTriangles(self, canvas, List_Get(world->render_batches, *render_batch));
    else
        List_ForEach(world->render_batches, rb, QueueRenderBatchTriangles(self, canvas, rb); );

    /* Queue triangle draws to canvas tiles */
    int htiles = (canvas->width + canvas->tile_width - 1) / canvas->tile_width;

    for (size_t triangle_idx = 0; triangle_idx < List_Length(rasterizer->triangles); ++triangle_idx) {
        TX_TriangleDraw triangle = List_Get(rasterizer->triangles, triangle_idx);
        int tile_left = SDL_max(triangle.left, 0) / canvas->tile_width;
        int tile_top = SDL_max(triangle.top, 0) / canvas->tile_width;
        int tile_right = (SDL_min(triangle.right, canvas->width) + canvas->tile_width - 1) / canvas->tile_width;
        int tile_bottom = (SDL_min(triangle.bottom, canvas->height) + canvas->tile_width - 1) / canvas->tile_width;

        for (int i = tile_top; i < tile_bottom; ++i)
            for (int j = tile_left; j < tile_right; ++j)
                List_Push(canvas->tiles[i * htiles + j].triangle_idxs, triangle_idx);
    }

    /* Thread pool dispatch */
    int nproc = SDL_GetNumLogicalCPUCores();
    SDL_SetAtomicInt(&pool->tile, 0);

    for (int i = 0; i < nproc; ++i) {
        pool->worker_data[i].entity = self;
        pool->worker_data[i].rasterizer = rasterizer;
        pool->worker_data[i].canvas = canvas;
        pool->worker_data[i].world = world;
        pool->worker_data[i].tile_ref = &pool->tile;
    }

    for (int i = 0; i < nproc; ++i)
        SDL_SignalSemaphore(pool->worker_wake);

    for (int i = 0; i < nproc; ++i)
        SDL_WaitSemaphore(pool->worker_rest);
}

#ifndef SD_SRC_VARIANT

void TX_TickRasterizer(ECS_Handle *self) {
    TX_Rasterizer *rasterizer = ECS_GetComponent(self, TX_3D.Rasterizer);

    if (!rasterizer->render_tick)
        return;

    TX_RenderWorld(self, rasterizer->world, rasterizer->canvas, nullptr);
}

void TX_InitRasterThreadPool(void *component, void *args) {
    (void)args;
    TX_RasterThreadPool *pool = component;
    int nproc = SDL_GetNumLogicalCPUCores();
    pool->threads = SDL_malloc(sizeof(SDL_Thread *) * nproc);
    pool->worker_data = SDL_malloc(sizeof(TX_RasterWorkerData) * nproc);
    pool->worker_wake = SDL_CreateSemaphore(0);
    pool->worker_rest = SDL_CreateSemaphore(0);

    for (int i = 0; i < nproc; ++i) {
        pool->worker_data[i] = (TX_RasterWorkerData) {
            .worker_wake = pool->worker_wake,
            .worker_rest = pool->worker_rest,
            .exit = false
        };

        pool->threads[i] = SDL_CreateThread(SD_SELECT(TX_RasterWorker), "rasterworker", pool->worker_data + i);
    }
}

void TX_FreeRasterThreadPool(void *component) {
    TX_RasterThreadPool *pool = component;
    int nproc = SDL_GetNumLogicalCPUCores();

    for (int i = 0; i < nproc; ++i)
        pool->worker_data[i].exit = true;

    for (int i = 0; i < nproc; ++i)
        SDL_SignalSemaphore(pool->worker_wake);

    for (int i = 0; i < nproc; ++i)
        SDL_WaitThread(pool->threads[i], nullptr);

    SDL_DestroySemaphore(pool->worker_rest);
    SDL_DestroySemaphore(pool->worker_wake);
    SDL_free(pool->worker_data);
    SDL_free(pool->threads);
}

void TX_AttachRasterizer(ECS_Handle *self, ECS_Component(void) *component) {
    TX_Rasterizer *rasterizer = ECS_GetComponent(self, component);
    rasterizer->world = ECS_GetAncestorWithComponent(self, TX_3D.World, true);
    rasterizer->canvas = ECS_GetAncestorWithComponent(self, TX_Bitmap.Canvas, true);
    rasterizer->thread_pool = ECS_GetAncestorWithComponent(self, TX_3D.RasterThreadPool, true);
}

void TX_InitRasterizer(void *component, void *args) {
    TX_Rasterizer *rasterizer = component;
    SDL_memcpy(rasterizer, args, sizeof(TX_Rasterizer));
    rasterizer->triangles = List_Create(TX_TriangleDraw);
}

void TX_FreeRasterizer(void *component) {
    TX_Rasterizer *rasterizer = component;
    List_Free(rasterizer->triangles);
}

#endif /* SD_SRC_VARIANT */
