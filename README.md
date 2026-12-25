# Quick Start

## Requirements

- GCC-compatible C23 compiler
- Make
- pkg-config
- SDL3

## Clone, Build, & Run

```bash
git clone https://github.com/jspingu/threefold.git
cd threefold
make
build/release/threefold
```

Press `Esc` to toggle control. Look around with the mouse, move with WASD, Shift, and Space. Scroll the mouse wheel to change the field of view.

## Emscripten

Emscripten builds are supported. Install [emsdk](https://emscripten.org/docs/getting_started/downloads.html) and ensure the SDK tools are in your PATH.

First build the SDL3 port:

```bash
embuilder build sdl3
```

Then build and run:

```bash
emmake make
emrun build/release/threefold.html
```

Relaxed SIMD is required. You may encounter issues on Safari, where [support for this feature is still experimental](https://webassembly.org/features/).

## Vectorization Options

By default, vectorized function variants are built for all supported SIMD extensions on the target architecture and called through dynamic dispatch.

To build a tailored binary with static dispatch instead:

```bash
CFLAGS="-march=native" VECTORIZATION="static" make
```

### Supported extensions

x86
- SSE2
- AVX2
- AVX512F

ARM
- NEON (v7)
- SVE

RISC-V
- RVV (V)

WASM
- SIMD128 (relaxed)

### AArch64

Currently, runtime SVE detection relies on `__builtin_cpu_supports("sve")`, which seems to only be available on Clang. Set `CC=clang` if targeting AArch64 with dynamic dispatch and GCC builds fail with `error: implicit declaration of function ‘__builtin_cpu_supports’`.

```bash
CC=clang make
```

# Showcase

<img width="1920" height="1200" alt="scene" src="https://github.com/user-attachments/assets/e4eea128-feef-4281-ace7-1747fe843431" />

Software-rendered scene — [Utah teapot](https://users.cs.utah.edu/~dejohnso/models/teapot.html) (22,855 triangles), skybox, lights, phong shading, cubemap reflections, gamma correction
