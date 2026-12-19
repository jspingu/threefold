#ifndef TX_UI_C_H
#define TX_UI_C_H

#include <SDL3/SDL.h>
#include <TX/ECS.h>
#include <TX/TX_UI.h>
#include <TX/Math/linalg.h>

typedef struct TX_InputState {
    bool (*prev)[SDL_SCANCODE_COUNT];
    bool (*curr)[SDL_SCANCODE_COUNT];
    vec2 mouse_motion;
    vec2 wheel_motion;
} TX_InputState;

typedef struct TX_Layout {
    ECS_Handle *parent;
    ECS_Handle *world;
    List(ECS_Handle *) *children;

    /* Backward composite pass */
    TX_WorldGeometry *backward_rect;
    TX_LayoutComposite *backward_state;

    /* Forward composite pass */
    TX_WorldGeometry *forward_rect;
    TX_LayoutComposite *forward_state;

    TX_Mesh *rect;
    ECS_Component(TX_ShaderCall) **shader_pipeline;
    size_t nshaders;

    /* Position relative to backdrop */
    vec2 pos;

    /* Screen space bounding box */
    TX_CanvasBBox bbox;

    vec2 dim, grow;
    vec2 pad, gap;
    TX_LayoutFlow flow;
    TX_LayoutAlign align[2];

    /* Decoration */
    float opacity;
    float border;
    float border_r, border_g, border_b;
    float border_radius;
} TX_Layout;

void TX_NotifyInputState(ECS_Handle *e, SDL_Event *ev);
void TX_AdvanceInputState(ECS_Handle *e);

void TX_InitInputState(void *component, void *args);
void TX_FreeInputState(void *component);

void TX_RenderRootLayout(ECS_Handle *self);

void TX_AttachLayout(ECS_Handle *self, ECS_Component(void) *component);
void TX_DetachLayout(ECS_Handle *self, ECS_Component(void) *component);
void TX_InitLayout(void *component, void *args);
void TX_FreeLayout(void *component);

void TX_ArrangeText(ECS_Handle *self, ECS_Handle *world, vec2 pos, vec2 dim);

void TX_AttachText(ECS_Handle *self, ECS_Component(void) *component);
void TX_DetachText(ECS_Handle *self, ECS_Component(void) *component);
void TX_InitText(void *component, void *args);
void TX_FreeText(void *component);

void TX_RegisterUIToECS(ECS *ecs);

#endif /* TX_UI_C_H */
