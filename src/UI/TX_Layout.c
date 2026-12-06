#include <TX/ECS.h>
#include <TX/TX_ECS.h>
#include <TX/TX_3D.h>
#include <TX/TX_Bitmap.h>
#include <TX/TX_Shade.h>
#include <TX/Collections/List.h>
#include <TX/Math/linalg.h>
#include <TX/Math/stride.h>

#include "TX_UI_c.h"

enum LayoutRenderBatch {
    LAYOUT_CLEAR,
    LAYOUT_FILL
};

static TX_Color transparent_color = {};

void TX_ResizeLayout(ECS_Handle *self, vec2 dim) {
    TX_Layout *layout = ECS_GetComponent(self, TX_UI.Layout);
    layout->dim = dim;

    if (layout->parent_layout) {
        TX_Layout *parent_layout = ECS_GetComponent(layout->parent_layout, TX_UI.Layout);
        TX_PropagateLayout(layout->parent_layout, parent_layout->pos, parent_layout->dim);
    }
    else
        TX_PropagateLayout(self, layout->pos, layout->dim);
}

void TX_PropagateLayout(ECS_Handle *self, vec2 pos, vec2 dim) {
    TX_Layout *layout = ECS_GetComponent(self, TX_UI.Layout);
    layout->pos = pos;
    layout->dim = dim;

    /* Broadcast layout change to matching systems */
    ECS_ProcessEntitySystemGroup(self, TX_SystemGroups.Layout, pos, dim);

    /* Compute bounding box with top-left rounding to match rasterized rectangle bounds */
    float left = SDL_ceilf(pos.x - dim.x / 2 - 0.5);
    float right = SDL_ceilf(pos.x + dim.x / 2 - 0.5);
    float bottom = SDL_floorf(pos.y - dim.y / 2 + 0.5);
    float top = SDL_floorf(pos.y + dim.y / 2 + 0.5);

    // needs an overhaul, made some wrong design decisions
    // trying to emulate web style ui, which has some kind of mixture of back-to-front and front-to-back compositing
    // eg. stacked divs with transparent backgrounds will blend back-to-front, and at the same time, setting opacity on one
    // of them will have that blended result be blended front-to-back with the background

    /* Resize internal canvas and rectangle */
    TX_ResizeCanvas(self, (vec2) { .x = right - left, .y = top - bottom });

    TX_Canvas *canvas = ECS_GetComponent(self, TX_Bitmap.Canvas);
    TX_ShaderCall *composite = ECS_GetComponent(self, TX_Shade.LayoutComposite);
    TX_LayoutComposite *composite_state = composite->state;
    composite_state->width = canvas->width;
    composite_state->height = canvas->height;
    composite_state->pitch = canvas->pitch;
    composite_state->unit = SDL_max(canvas->width, canvas->height);

    if (layout->rect) {
        TX_FreeWorldGeometry(layout->fill_geometry);
        TX_FreeWorldGeometry(layout->clear_geometry);
        TX_FreeMesh(layout->rect);
    }

    layout->rect = TX_CreateRectMesh(dim.x, dim.y);
    layout->clear_geometry = TX_RegisterGeometry(self, layout->rect);
    layout->fill_geometry = TX_RegisterGeometry(layout->world, layout->rect);
    TX_SetGeometryTransform(layout->clear_geometry, (xform3) { mat3x3_identity, vec3_zero });
    TX_SetGeometryTransform(layout->fill_geometry, (xform3) { mat3x3_identity, { .x = pos.x, .y = pos.y } });

    TX_InstanceWorldGeometry(layout->clear_geometry, (TX_ShaderCall []) {
        { SD_SELECT(TX_ShadeColor), &transparent_color }, {}
    }, LAYOUT_CLEAR, 0);

    /* Setup layout composite shader pipeline */
    TX_ShaderCall *shader_pipeline = SDL_malloc(sizeof(TX_ShaderCall) * (layout->nshaders + 1));

    for (size_t i = 0; i < layout->nshaders; i++) {
        TX_ShaderCall *shader = ECS_GetComponent(self, layout->shader_pipeline[i]);
        shader_pipeline[i] = *shader;
    }
    
    shader_pipeline[layout->nshaders] = (TX_ShaderCall) {};
    TX_InstanceWorldGeometry(layout->fill_geometry, shader_pipeline, LAYOUT_FILL, 0);
    SDL_free(shader_pipeline);

    /* Accumulate flow length and grow portions */
    TX_LayoutFlow flow = layout->flow;
    TX_LayoutFlow perp = !flow;
    float flow_whole = 0;
    float flow_length = layout->gap.xy[flow] * (List_Length(layout->child_layouts) - 1);

    List_ForEach(layout->child_layouts, child, {
        TX_Layout *child_layout = ECS_GetComponent(child, TX_UI.Layout);

        if (child_layout->grow.xy[flow])
            flow_whole += child_layout->grow.xy[flow];
        else
            flow_length += child_layout->dim.xy[flow];
    });

    float flow_rem = SDL_max(dim.xy[flow] - layout->pad.xy[flow] * 2 - flow_length, 0);

    if (flow_whole)
        flow_length += flow_rem;

    /* The midpoint of the rectangle relative to the midpoint of its bounding box */
    vec2 center = vec2_sub(pos, (vec2) {
        .x = (left + right) / 2,
        .y = (bottom + top) / 2
    });

    /* Select starting position in the flow axis based on alignment */
    float flow_start = center.xy[flow] + (float [3]) {
        layout->pad.xy[flow] - dim.xy[flow] / 2,               // TX_LAYOUT_ALIGN_START
        -flow_length / 2,                                      // TX_LAYOUT_ALIGN_CENTER
        dim.xy[flow] / 2 - layout->pad.xy[flow] - flow_length  // TX_LAYOUT_ALIGN_END
    }[layout->align[flow]];

    /* If the flow axis is vertical, iterate child layouts in reverse so they are arranged from top to bottom (negative y is down) */
    bool rev = flow == TX_LAYOUT_FLOW_VERTICAL;
    size_t nchild_layouts = List_Length(layout->child_layouts);
    
    for (size_t i = rev ? nchild_layouts : 0; (rev && i > 0) || (!rev && i < nchild_layouts); i += rev ? -1 : 1) {
        ECS_Handle *child = List_Get(layout->child_layouts, i - rev);
        TX_Layout *child_layout = ECS_GetComponent(child, TX_UI.Layout);
        float perp_length = child_layout->grow.xy[perp] ? dim.xy[perp] - layout->pad.xy[perp] * 2 : child_layout->dim.xy[perp];
        vec2 child_pos, child_dim;

        /* Select starting position in the perpendicular axis based on alignment */
        float perp_start = center.xy[perp] + (float [3]) {
            layout->pad.xy[perp] - dim.xy[perp] / 2,               // TX_LAYOUT_ALIGN_START
            -perp_length / 2,                                      // TX_LAYOUT_ALIGN_CENTER
            dim.xy[perp] / 2 - layout->pad.xy[perp] - perp_length  // TX_LAYOUT_ALIGN_END
        }[layout->align[perp]];

        child_dim.xy[flow] = child_layout->grow.xy[flow] ? flow_rem * child_layout->grow.xy[flow] / flow_whole : child_layout->dim.xy[flow];
        child_dim.xy[perp] = perp_length;
        child_pos.xy[flow] = flow_start + child_dim.xy[flow] / 2;
        child_pos.xy[perp] = perp_start + perp_length / 2;
        flow_start += child_dim.xy[flow] + layout->gap.xy[flow];
        TX_PropagateLayout(child, child_pos, child_dim);
    }
}

void TX_AttachLayout(ECS_Handle *self, ECS_Component(void) *component) {
    TX_Layout *layout = ECS_GetComponent(self, component);
    ECS_Handle *parent = ECS_GetAncestorWithComponent(self, component, false);
    layout->world = ECS_GetAncestorWithComponent(self, TX_3D.World, false);

    if (parent) {
        TX_Layout *parent_layout = ECS_GetComponent(parent, component);
        List_Push(parent_layout->child_layouts, self);
    }

    TX_ResizeLayout(self, layout->dim);
}

void TX_DetachLayout(ECS_Handle *self, ECS_Component(void) *component) {
    TX_Layout *layout = ECS_GetComponent(self, component);
    /* layout->clear_geometry is registered to this entity, don't free it here. Leave it to FreeWorld */
    TX_FreeWorldGeometry(layout->fill_geometry);
    TX_FreeMesh(layout->rect);

    if (layout->parent_layout) {
        TX_Layout *parent_layout = ECS_GetComponent(layout->parent_layout, component);
        List_RemoveWhere(parent_layout->child_layouts, child, child == self);
        TX_PropagateLayout(layout->parent_layout, parent_layout->pos, parent_layout->dim);
    }
}

void TX_InitLayout(void *component, void *args) {
    TX_Layout *layout = component, *layout_args = args;
    SDL_memcpy(layout, args, sizeof(TX_Layout));
    layout->child_layouts = List_Create(ECS_Handle *);
    layout->nshaders = 0;

    while(layout_args->shader_pipeline[layout->nshaders])
        layout->nshaders += 1;

    layout->shader_pipeline = SDL_memcpy(
        SDL_malloc(sizeof(ECS_Component(TX_ShaderCall) *) * layout->nshaders),
        layout_args->shader_pipeline,
        sizeof(ECS_Component(TX_ShaderCall) *) * layout->nshaders
    );
}

void TX_FreeLayout(void *component) {
    TX_Layout *layout = component;
    SDL_free(layout->shader_pipeline);
    List_Free(layout->child_layouts);
}
