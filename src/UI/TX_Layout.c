#include <TX/ECS.h>
#include <TX/TX_ECS.h>
#include <TX/TX_3D.h>
#include <TX/TX_Bitmap.h>
#include <TX/TX_Shade.h>
#include <TX/Collections/List.h>
#include <TX/Math/linalg.h>
#include <TX/Math/stride.h>

#include "TX_UI_c.h"

static bool LayoutRequiresIsolation(TX_Layout *layout) {
    return layout->opacity < 1 ||
           layout->border > 0 ||
           layout->border_radius > 0;
}

static void TX_RenderLayout(ECS_Handle *self, ECS_Handle *root_layout, ECS_Handle *backdrop) {
    TX_Layout *layout = ECS_GetComponent(self, TX_UI.Layout);
    bool isolated = LayoutRequiresIsolation(layout);

    if (isolated) {
        TX_Canvas *backdrop_canvas = ECS_GetComponent(backdrop, TX_Bitmap.Canvas);
        TX_Canvas *self_canvas = ECS_GetComponent(self, TX_Bitmap.Canvas);

        layout->backward_state->color = backdrop_canvas->color;
        layout->backward_state->canvas_width = backdrop_canvas->width;
        layout->backward_state->canvas_height = backdrop_canvas->height;
        layout->backward_state->canvas_pitch = backdrop_canvas->pitch;

        layout->forward_state->color = self_canvas->color,
        layout->forward_state->canvas_width = self_canvas->width,
        layout->forward_state->canvas_height = self_canvas->height,
        layout->forward_state->canvas_pitch = self_canvas->pitch,

        TX_RenderWorld(root_layout, self, self, &(size_t) { TX_LAYOUT_COMPOSITE_BACKWARD });
        List_ForEach(layout->children, child, TX_RenderLayout(child, root_layout, self); );
        TX_RenderWorld(root_layout, self, backdrop, &(size_t) { TX_LAYOUT_COMPOSITE_FORWARD });
    }
    else {
        if (self == root_layout)
            TX_RenderWorld(root_layout, self, backdrop, &(size_t) { TX_LAYOUT_COMPOSITE_BACKWARD });

        List_ForEach(layout->children, child, TX_RenderLayout(child, root_layout, backdrop); );
    }
}

void TX_RenderRootLayout(ECS_Handle *self) {
    ECS_Handle *backdrop = ECS_GetAncestorWithComponent(self, TX_Bitmap.Canvas, false);
    TX_RenderLayout(self, self, backdrop);
}

void TX_ComputeLayout(ECS_Handle *self) {
    TX_Layout *layout = ECS_GetComponent(self, TX_UI.Layout);

    if (layout->parent) {
        TX_Layout *parent_layout = ECS_GetComponent(layout->parent, TX_UI.Layout);
        TX_PropagateLayout(layout->parent, parent_layout->world, parent_layout->pos, parent_layout->dim, parent_layout->bbox);
    }
    else {
        ECS_Handle *backdrop = ECS_GetAncestorWithComponent(self, TX_Bitmap.Canvas, false);
        TX_Canvas *backdrop_canvas = ECS_GetComponent(backdrop, TX_Bitmap.Canvas);

        TX_PropagateLayout(self, layout->world, layout->pos, layout->dim, (TX_CanvasBBox) {
            .left = 0,
            .right = backdrop_canvas->width,
            .top = 0,
            .bottom = backdrop_canvas->height
        });
    }
}

void TX_ResizeLayout(ECS_Handle *self, vec2 dim) {
    TX_Layout *layout = ECS_GetComponent(self, TX_UI.Layout);
    layout->dim = dim;
    TX_ComputeLayout(self);
}

void TX_PropagateLayout(ECS_Handle *self, ECS_Handle *world, vec2 pos, vec2 dim, TX_CanvasBBox backdrop_bbox) {
    TX_Layout *layout = ECS_GetComponent(self, TX_UI.Layout);
    layout->world = world;
    layout->pos = pos;
    layout->dim = dim;

    /* Screen space coordinate of the layout's center */
    vec2 ss = {
        .x = (float)(backdrop_bbox.left + backdrop_bbox.right) / 2 + pos.x,
        .y = (float)(backdrop_bbox.bottom + backdrop_bbox.top) / 2 - pos.y
    };

    vec2 half_dim = vec2_div(dim, 2);
    vec2 top_left = vec2_sub(ss, half_dim);
    vec2 bottom_right = vec2_add(ss, half_dim);
    layout->bbox = TX_ComputeRasterBounds(top_left.x, bottom_right.x, top_left.y, bottom_right.y);

    bool isolated = LayoutRequiresIsolation(layout);
    TX_ShaderCall *shader_pipeline = SDL_malloc(sizeof(TX_ShaderCall) * (layout->nshaders + isolated + 1));
    ECS_Handle *child_world = isolated ? self : world;
    TX_CanvasBBox child_backdrop_bbox = isolated ? layout->bbox : backdrop_bbox;

    /* World space coordinate of the layout's center, relative to its children's backdrop */
    vec2 pivot = isolated ? (vec2) {
        .x = ss.x - (float)(layout->bbox.left + layout->bbox.right) / 2,
        .y = (float)(layout->bbox.bottom + layout->bbox.top) / 2 - ss.y
    } : pos;

    if (layout->rect) {
        TX_FreeWorldGeometry(layout->forward_rect);
        TX_FreeWorldGeometry(layout->backward_rect);
        TX_FreeMesh(layout->rect);
    }

    layout->rect = TX_CreateRectMesh(dim.x, dim.y);
    layout->backward_rect = TX_RegisterGeometry(child_world, layout->rect);
    layout->forward_rect = TX_RegisterGeometry(child_world, layout->rect);
    TX_SetGeometryTransform(layout->backward_rect, (xform3) { mat3x3_identity, { .x = pivot.x, .y = pivot.y } });
    TX_SetGeometryTransform(layout->forward_rect, (xform3) { mat3x3_identity, { .x = pos.x, .y = pos.y } });

    if (isolated) {
        float unit = SDL_max(dim.x, dim.y);
        *shader_pipeline = (TX_ShaderCall) { SD_SELECT(TX_ShadeLayoutBackward), layout->backward_state };

        /* Sample the backdrop canvas for the backward composite pass */
        *layout->backward_state = (TX_LayoutComposite) {
            .unit = unit,
            .top_left = vec2_sub(top_left, (vec2) {
                .x = backdrop_bbox.left,
                .y = backdrop_bbox.top
            }),
        };

        /* Sample the layout's own canvas for the forward composite pass */
        *layout->forward_state = (TX_LayoutComposite) {
            .half_dim = half_dim,
            .unit = unit,
            .opacity = layout->opacity,
            .border_radius = layout->border_radius,
            .border = layout->border,
            .border_r = layout->border_r,
            .border_g = layout->border_g,
            .border_b = layout->border_b,
            .top_left = vec2_sub(top_left, (vec2) {
                .x = layout->bbox.left,
                .y = layout->bbox.top
            }),
        };

        TX_ResizeCanvas(self, (vec2) {
            .x = layout->bbox.right - layout->bbox.left,
            .y = layout->bbox.bottom - layout->bbox.top
        });

        TX_InstanceWorldGeometry(layout->forward_rect, (TX_ShaderCall []) {
            { SD_SELECT(TX_ShadeLayoutForward), layout->forward_state }, {}
        }, TX_LAYOUT_COMPOSITE_FORWARD, 0);
    }

    if (isolated || layout->nshaders) {
        for (size_t i = 0; i < layout->nshaders; ++i)
            shader_pipeline[i + isolated] = *ECS_GetComponent(self, layout->shader_pipeline[i]);

        shader_pipeline[layout->nshaders + isolated] = (TX_ShaderCall) {};
        TX_InstanceWorldGeometry(layout->backward_rect, shader_pipeline, TX_LAYOUT_COMPOSITE_BACKWARD, 0);
    }

    SDL_free(shader_pipeline);

    /* Broadcast layout change to matching systems */
    ECS_ProcessEntitySystemGroup(self, TX_SystemGroups.Layout, child_world, pivot, dim);

    /* Accumulate flow length and grow portions */
    TX_LayoutFlow flow = layout->flow;
    TX_LayoutFlow perp = !flow;
    float flow_whole = 0;
    float flow_length = layout->gap.xy[flow] * (List_Length(layout->children) - 1);

    List_ForEach(layout->children, child, {
        TX_Layout *child_layout = ECS_GetComponent(child, TX_UI.Layout);

        if (child_layout->grow.xy[flow])
            flow_whole += child_layout->grow.xy[flow];
        else
            flow_length += child_layout->dim.xy[flow];
    });

    float flow_rem = SDL_max(dim.xy[flow] - layout->pad.xy[flow] * 2 - flow_length, 0);

    if (flow_whole)
        flow_length += flow_rem;

    /* Select starting position in the flow axis based on alignment */
    float flow_start = pivot.xy[flow] + (float [3]) {
        layout->pad.xy[flow] - dim.xy[flow] / 2,               // TX_LAYOUT_ALIGN_START
        -flow_length / 2,                                      // TX_LAYOUT_ALIGN_CENTER
        dim.xy[flow] / 2 - layout->pad.xy[flow] - flow_length  // TX_LAYOUT_ALIGN_END
    }[layout->align[flow]];

    /* If the flow axis is vertical, iterate child layouts in reverse so they are arranged from top to bottom (negative y is down) */
    bool rev = flow == TX_LAYOUT_FLOW_VERTICAL;
    size_t nchild_layouts = List_Length(layout->children);
    
    for (size_t i = rev ? nchild_layouts : 0; (rev && i > 0) || (!rev && i < nchild_layouts); i += rev ? -1 : 1) {
        ECS_Handle *child = List_Get(layout->children, i - rev);
        TX_Layout *child_layout = ECS_GetComponent(child, TX_UI.Layout);
        float perp_length = child_layout->grow.xy[perp] ? dim.xy[perp] - layout->pad.xy[perp] * 2 : child_layout->dim.xy[perp];
        vec2 child_pos, child_dim;

        /* Select starting position in the perpendicular axis based on alignment */
        float perp_start = pivot.xy[perp] + (float [3]) {
            layout->pad.xy[perp] - dim.xy[perp] / 2,               // TX_LAYOUT_ALIGN_START
            -perp_length / 2,                                      // TX_LAYOUT_ALIGN_CENTER
            dim.xy[perp] / 2 - layout->pad.xy[perp] - perp_length  // TX_LAYOUT_ALIGN_END
        }[layout->align[perp]];

        child_dim.xy[flow] = child_layout->grow.xy[flow] ? flow_rem * child_layout->grow.xy[flow] / flow_whole : child_layout->dim.xy[flow];
        child_dim.xy[perp] = perp_length;
        child_pos.xy[flow] = flow_start + child_dim.xy[flow] / 2;
        child_pos.xy[perp] = perp_start + perp_length / 2;
        flow_start += child_dim.xy[flow] + layout->gap.xy[flow];
        TX_PropagateLayout(child, child_world, child_pos, child_dim, child_backdrop_bbox);
    }
}

void TX_AttachLayout(ECS_Handle *self, ECS_Component(void) *component) {
    TX_Layout *layout = ECS_GetComponent(self, component);
    layout->parent = ECS_GetAncestorWithComponent(self, component, false);

    if (layout->parent) {
        TX_Layout *parent_layout = ECS_GetComponent(layout->parent, component);
        List_Push(parent_layout->children, self);
    }
    else
        layout->world = self;

    TX_ComputeLayout(self);
}

void TX_DetachLayout(ECS_Handle *self, ECS_Component(void) *component) {
    TX_Layout *layout = ECS_GetComponent(self, component);

    if (layout->parent) {
        TX_Layout *parent_layout = ECS_GetComponent(layout->parent, component);
        List_RemoveWhere(parent_layout->children, child_layout, child_layout == self);
    }

    TX_ComputeLayout(self);
    TX_FreeWorldGeometry(layout->forward_rect);
    TX_FreeWorldGeometry(layout->backward_rect);
    TX_FreeMesh(layout->rect);
}

void TX_InitLayout(void *component, void *args) {
    TX_Layout *layout = component;
    TX_LayoutArgs *layout_args = args;
    layout->pos = vec2_zero;
    layout->dim = layout_args->dim;
    layout->grow = layout_args->grow;
    layout->pad = layout_args->pad;
    layout->gap = layout_args->gap;
    layout->flow = layout_args->flow;
    layout->opacity = layout_args->opacity;
    layout->border = layout_args->border;
    layout->border_r = layout_args->border_r;
    layout->border_g = layout_args->border_g;
    layout->border_b = layout_args->border_b;
    layout->border_radius = layout_args->border_radius;
    layout->rect = nullptr;
    SDL_copyp(&layout->align, &layout_args->align);

    layout->children = List_Create(ECS_Handle *);
    layout->backward_state = SDL_malloc(sizeof(TX_LayoutComposite));
    layout->forward_state = SDL_malloc(sizeof(TX_LayoutComposite));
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
    SDL_free(layout->forward_state);
    SDL_free(layout->backward_state);
    List_Free(layout->children);
}
