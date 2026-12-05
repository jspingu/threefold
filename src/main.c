#include <SDL3/SDL.h>
#include <TX/ECS.h>
#include <TX/TX_ECS.h>
#include <TX/TX_3D.h>
#include <TX/TX_Bitmap.h>
#include <TX/TX_Shade.h>
#include <TX/TX_UI.h>

#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

#include "LocalComponents.h"

#define WIDTH    960
#define HEIGHT   540
#define FPS_CAP  60

enum RenderBatches {
    Sky,
    Opaque,
    Transparent
};

static Uint64 ticks_prev;
static Uint64 ticks_freq;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
    (void)argc, (void)argv;
    ECS *ecs = ECS_Create();
    TX_RegisterToECS(ecs);
    RegisterToECS(ecs);

    ECS_Handle *root = ECS_GetRoot(ecs);

    ECS_AttachComponents(root,
        { TX_3D.RasterThreadPool, nullptr },
        { TX_Bitmap.Window, &(TX_WindowArgs) {
            .title = "threefold",
            .width = WIDTH,
            .height = HEIGHT
        }},
        { TX_Bitmap.WindowResize, &(TX_WindowResize) { .strategy = TX_WINDOW_RESIZE_EXPAND }},
        { TX_UI.InputState, nullptr },
        { TX_Bitmap.TextureBank, nullptr },
        { TX_Bitmap.CubemapBank, nullptr },
        { TX_Bitmap.Canvas, &(TX_Canvas) {}},
        { Components.GrabMouse, &(bool) {}}
    );

    ECS_AddChildren(root, 
        { /* UI world */
            ECS_Components(
                { TX_3D.World, nullptr },
                { TX_3D.ParallelProjector, &(TX_ParallelProjector) {
                    .scale = { .x = 1, .y = 1 }
                }},
                { TX_3D.Rasterizer, &(TX_Rasterizer) {
                    .project = SD_SELECT(TX_ProjectParallel),
                    .scan = SD_SELECT(TX_ScanLinear)
                }}
            ),
            ECS_Children(
                {
                    ECS_Components(
                        { TX_3D.World, nullptr },
                        { TX_3D.ParallelProjector, &(TX_ParallelProjector) {
                            .scale = { .x = 1, .y = 1 }
                        }},
                        { TX_3D.Rasterizer, &(TX_Rasterizer) {
                            .project = SD_SELECT(TX_ProjectParallel),
                            .scan = SD_SELECT(TX_ScanLinear)
                        }},
                        { TX_Bitmap.Canvas, &(TX_Canvas) {}},
                        { TX_Bitmap.WindowResize, &(TX_WindowResize) { .strategy = TX_WINDOW_RESIZE_EXPAND }},
                        { TX_Shade.Color, &(TX_Color) { .r = 0.2, .b = 0.5, .a = 0.1 }},
                        { TX_Shade.Background, nullptr },
                        { TX_Shade.LayoutComposite, nullptr },
                        { TX_UI.Layout, &(TX_Layout) {
                            .pad = { .x = 8, .y = 8 },
                            .flow = TX_LAYOUT_FLOW_HORIZONTAL,
                            .align = { TX_LAYOUT_ALIGN_START, TX_LAYOUT_ALIGN_END },
                            .shader_pipeline = (ECS_Component(TX_ShaderCall *) []) { TX_Shade.Background, TX_Shade.LayoutComposite, nullptr }
                        }}
                    ),
                    ECS_Children({
                        ECS_Components(
                            { TX_3D.World, nullptr },
                            { TX_3D.ParallelProjector, &(TX_ParallelProjector) {
                                .scale = { .x = 1, .y = 1 }
                            }},
                            { TX_3D.Rasterizer, &(TX_Rasterizer) {
                                .project = SD_SELECT(TX_ProjectParallel),
                                .scan = SD_SELECT(TX_ScanLinear)
                            }},
                            { TX_Bitmap.Canvas, &(TX_Canvas) {}},
                            { TX_Shade.LayoutComposite, nullptr },
                            { TX_UI.Layout, &(TX_Layout) {
                                .grow = { .x = 1, .y = 1 },
                                .align = { TX_LAYOUT_ALIGN_START, TX_LAYOUT_ALIGN_END },
                                .shader_pipeline = (ECS_Component(TX_ShaderCall *) []) { TX_Shade.LayoutComposite, nullptr }
                            }},
                            { TX_UI.Text, &(TX_TextArgs) {
                                .spritefont_path = "assets/txmono-9x16.png",
                                .hchars = 19,
                                .vchars = 5,
                                .align = { TX_LAYOUT_ALIGN_CENTER, TX_LAYOUT_ALIGN_END }
                            }},
                            { Components.Stats, nullptr }
                        )
                    })
                }
            )
        },
        { /* Main world */
            ECS_Components(
                { TX_3D.World, nullptr },
                { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }},
                { TX_Shade.LightEnvironment, &(TX_LightEnvironment) { .ambient = 0.08, .skybox_dir = "assets/Nalovardo" }}
            ),
            ECS_Children(
                { /* Camera */
                    ECS_Components(
                        { TX_3D.ParallelProjector, &(TX_ParallelProjector) {
                            .slope = { .x = 0, .y = 0 },
                            .scale = { .x = 0.5, .y = 0.5 }
                        }},
                        { TX_3D.PerspectiveFOV, &(float) { SDL_PI_F / 2 }},
                        { TX_3D.Rasterizer, &(TX_Rasterizer) {
                            .project = SD_SELECT(TX_ProjectPerspective),
                            .scan = SD_SELECT(TX_ScanPerspective),
                            .near = 1,
                            .render_tick = true
                        }},
                        { TX_3D.Position, &(vec3) {}},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_identity }},
                        { Components.FreeCam, &(FreeCam) {}}
                    )
                },
                { /* Teapot */
                    ECS_Components(
                        { TX_3D.Position, &(vec3) { .y = -150, .z = 600 }},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_identity }},
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Teapot, &(TX_Teapot) { .scale = 50 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetTeapotMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Color, &(TX_Color) { .r = 1.0, .g = 1.0, .b = 1.0 }},
                        { TX_Shade.Lighting, &(TX_OpticalMedium) { .reflectivity = 1.0, .specularity = 1.0, .exp = 4 }},
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Color, TX_Shade.Lighting, nullptr },
                            .render_batch = Opaque,
                            .flags = TX_RASTERIZER_CULL_BACKFACE
                                   | TX_RASTERIZER_TEST_DEPTH
                                   | TX_RASTERIZER_WRITE_DEPTH
                                   | TX_RASTERIZER_INTERPOLATE_NORMALS
                        }}
                    )})
                },
                { /* Floor */
                    ECS_Components(
                        { TX_3D.Position, &(vec3) { .y = -150, .z = 600 }},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_rotate(mat3x3_identity, vec3_i, SDL_PI_F / 2) }},
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Rect, &(TX_Rect) { .width = 2000, .height = 2000 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetRectMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Checkerboard, &(TX_Checkerboard) {
                            .tiles = 31,
                            .r1 = 0.4, .g1 = 0.4, .b1 = 0.8,
                            .r2 = 1.0, .g2 = 1.0, .b2 = 1.0,
                        }},
                        { TX_Shade.Lighting, &(TX_OpticalMedium) { .reflectivity = 0.4, .specularity = 0.4, .exp = 4 }},
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Checkerboard, TX_Shade.Lighting, nullptr },
                            .render_batch = Opaque,
                            .flags = TX_RASTERIZER_CULL_BACKFACE
                                   | TX_RASTERIZER_TEST_DEPTH
                                   | TX_RASTERIZER_WRITE_DEPTH
                        }}
                    )})
                },
                { /* Light */
                    ECS_Components(
                        { TX_3D.Position, &(vec3) { .x = -150, .y = -115, .z = 400 }},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_identity }},
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Sphere, &(TX_Sphere) { .radius = 32, .nrings = 16, .ring_precision = 16 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetSphereMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }},
                        { TX_Shade.PointLight, &(TX_PointLight) { .col = {{ 1.0, 0.8, 0.2 }}, .energy = 20000 }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Color, &(TX_Color) { .r = 1, .g = 1, .b = 1 }},
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Color, nullptr },
                            .render_batch = Opaque,
                            .flags = TX_RASTERIZER_CULL_BACKFACE
                                   | TX_RASTERIZER_TEST_DEPTH
                                   | TX_RASTERIZER_WRITE_DEPTH
                        }}
                    )})
                },
                { /* Light */
                    ECS_Components(
                        { TX_3D.Position, &(vec3) { .x = 150, .y = -115, .z = 400 }},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_identity }},
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Sphere, &(TX_Sphere) { .radius = 32, .nrings = 16, .ring_precision = 16 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetSphereMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }},
                        { TX_Shade.PointLight, &(TX_PointLight) { .col = {{ 0.2, 1.0, 0.5 }}, .energy = 20000 }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Color, &(TX_Color) { .r = 1, .g = 1, .b = 1 }},
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Color, nullptr },
                            .render_batch = Opaque,
                            .flags = TX_RASTERIZER_CULL_BACKFACE
                                   | TX_RASTERIZER_TEST_DEPTH
                                   | TX_RASTERIZER_WRITE_DEPTH
                        }}
                    )})
                },
                { /* Light */
                    ECS_Components(
                        { TX_3D.Position, &(vec3) { .x = -150, .y = -115, .z = 800 }},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_identity }},
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Sphere, &(TX_Sphere) { .radius = 32, .nrings = 16, .ring_precision = 16 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetSphereMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }},
                        { TX_Shade.PointLight, &(TX_PointLight) { .col = {{ 1.0, 0.2, 0.1 }}, .energy = 20000 }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Color, &(TX_Color) { .r = 1, .g = 1, .b = 1 }},
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Color, nullptr },
                            .render_batch = Opaque,
                            .flags = TX_RASTERIZER_CULL_BACKFACE
                                   | TX_RASTERIZER_TEST_DEPTH
                                   | TX_RASTERIZER_WRITE_DEPTH
                        }}
                    )})
                },
                { /* Light */
                    ECS_Components(
                        { TX_3D.Position, &(vec3) { .x = 150, .y = -115, .z = 800 }},
                        { TX_3D.Basis, (mat3x3 []) { mat3x3_identity }},
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Sphere, &(TX_Sphere) { .radius = 32, .nrings = 16, .ring_precision = 16 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetSphereMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformDefault }},
                        { TX_Shade.PointLight, &(TX_PointLight) { .col = {{ 0.9, 0.2, 1.0 }}, .energy = 20000 }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Color, &(TX_Color) { .r = 1, .g = 1, .b = 1 }},
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Color, nullptr },
                            .render_batch = Opaque,
                            .flags = TX_RASTERIZER_CULL_BACKFACE
                                   | TX_RASTERIZER_TEST_DEPTH
                                   | TX_RASTERIZER_WRITE_DEPTH
                        }}
                    )})
                },
                { /* Skybox */
                    ECS_Components(
                        { TX_3D.MeshPrimitive, nullptr },
                        { TX_3D.Cubemap, &(TX_Cubemap) { .scale = 100 }},
                        { TX_3D.Model, &(TX_ModelArgs) { .get_mesh = TX_GetCubemapMesh }},
                        { TX_3D.TransformCompositor, &(TX_TransformCompositor) { TX_ComposeTransformCubemap }}
                    ),
                    ECS_Children({ECS_Components(
                        { TX_Shade.Sky, nullptr },
                        { TX_3D.ModelInstance, &(TX_ModelInstanceArgs) {
                            .shader_pipeline = (ECS_Component(TX_ShaderCall) *[]) { TX_Shade.Sky, nullptr },
                            .render_batch = Sky
                        }}
                    )})
                }
            )
        }
    );

    ECS_Update(ecs);

    ticks_prev = SDL_GetPerformanceCounter();
    ticks_freq = SDL_GetPerformanceFrequency();
    *appstate = ecs;
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    ECS *ecs = appstate;
    Uint64 ticks_frame = ticks_freq / FPS_CAP;
    Uint64 ticks_curr = SDL_GetPerformanceCounter();
    Uint64 ticks_delta = ticks_curr - ticks_prev;

    if (ticks_delta < ticks_frame) {
        Uint64 ticks_rem = ticks_frame - ticks_delta;
        SDL_Delay(ticks_rem * 1000 / ticks_freq);

        do ticks_curr = SDL_GetPerformanceCounter();
        while (ticks_curr - ticks_prev < ticks_frame);
    }

    double delta = (double)(ticks_curr - ticks_prev) / ticks_freq;
    ticks_prev = ticks_curr;

    ECS_ProcessSystemGroup(TX_SystemGroups.Update, delta);
    ECS_Update(ecs);
    ECS_ProcessSystemGroup(TX_SystemGroups.PostUpdate);
    ECS_ProcessSystemGroupReverse(TX_SystemGroups.Render);
    ECS_ProcessSystemGroup(TX_SystemGroups.RenderPresent);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    (void)appstate;

    switch (event->type) {
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;

        default:
            ECS_ProcessSystemGroup(TX_SystemGroups.SDLEvent, event);
            break;
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    (void)result;
    ECS *ecs = appstate;

    ECS_Free(ecs);
    SDL_Quit();
}
