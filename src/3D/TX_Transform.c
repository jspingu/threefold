#include <TX/ECS.h>
#include <TX/TX_ECS.h>
#include <TX/TX_3D.h>
#include <TX/Math/linalg.h>
#include <TX/Math/stride.h>

SD_CALL sd_vec2 SD_VARIANT(TX_ProjectParallel)(ECS_Handle *self, sd_vec3 pos, sd_vec2 midpoint) {
    TX_ParallelProjector *parallel_projector = ECS_GetComponent(self, TX_3D.ParallelProjector);
    sd_vec2 projected = sd_vec2_mlsa(sd_vxy(pos), sd_vec2_set(parallel_projector->slope.x, parallel_projector->slope.y), sd_vz(pos));
    return sd_vec2_mla(midpoint, projected, sd_vec2_set(parallel_projector->scale.x, -parallel_projector->scale.y));
}

SD_CALL sd_vec2 SD_VARIANT(TX_ProjectPerspective)(ECS_Handle *self, sd_vec3 pos, sd_vec2 midpoint) {
    TX_PerspectiveFOV *perspective_fov = ECS_GetComponent(self, TX_3D.PerspectiveFOV);

    sd_vec2 normalized = sd_vec2_create(sd_vx(pos), sd_float_negate(sd_vy(pos)));
            normalized = sd_vec2_muls(normalized, sd_float_rcp(sd_float_mul(sd_vz(pos), sd_float_set(perspective_fov->tan_half_fov))));

    return sd_vec2_mlsa(midpoint, normalized, sd_vx(midpoint));
}

#ifndef SD_SRC_VARIANT

xform3 TX_GetTransform(ECS_Handle *self) {
    mat3x3 *basis = ECS_GetComponent(self, TX_3D.Basis);
    vec3 *position = ECS_GetComponent(self, TX_3D.Position);

    return (xform3) {
        basis ? *basis : mat3x3_identity,
        position ? *position : vec3_zero
    };
}

void TX_PropagateTransform(ECS_Handle *self, xform3 lhs) {
    TX_TransformCompositor *compose = ECS_GetComponent(self, TX_3D.TransformCompositor);
    
    if (!compose)
        return;

    xform3 composed = (*compose)(self, lhs);
    ECS_ProcessEntitySystemGroup(self, TX_SystemGroups.Transform, composed);
    ECS_ForEachChild(self, c, TX_PropagateTransform(c, composed); );
}

xform3 TX_ComposeTransformDefault(ECS_Handle *self, xform3 lhs) {
    return xform3_apply(lhs, TX_GetTransform(self));
}

xform3 TX_ComposeTransformBillboard(ECS_Handle *self, xform3 lhs) {
    xform3 local = TX_GetTransform(self);

    return (xform3) {
        local.basis,
        vec3_add(lhs.translation, mat3x3_mul(lhs.basis, local.translation))
    };
}

xform3 TX_ComposeTransformCubemap(ECS_Handle *self, xform3 lhs) {
    xform3 local = TX_GetTransform(self);

    return (xform3) {
        mat3x3_mul(lhs.basis, local.basis),
        local.translation
    };
}

xform3 TX_ComposeTransformAbsolute(ECS_Handle *self, xform3 lhs) {
    (void)lhs;
    return TX_GetTransform(self);
}

void TX_SetPerspectiveFOV(ECS_Handle *self, float fov) {
    TX_PerspectiveFOV *perspective_fov = ECS_GetComponent(self, TX_3D.PerspectiveFOV);
    perspective_fov->fov = fov;
    perspective_fov->tan_half_fov = SDL_tanf(fov / 2);
}

void TX_InitPerspectiveFOV(void *component, void *args) {
    TX_PerspectiveFOV *perspective_fov = component;
    float *fov = args;

    perspective_fov->fov = *fov;
    perspective_fov->tan_half_fov = SDL_tanf(*fov / 2);
}

#endif /* SD_SRC_VARIANT */
