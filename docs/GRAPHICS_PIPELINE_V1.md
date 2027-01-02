# Rift Warden graphics pipeline v1

## Ownership and authority

Rift Warden owns its arena composition, camera profile and visual identity. HopeYouRise supplies reusable C17 camera/projection and rasterization primitives. Reaper validates the versioned graphics profile. The native host owns the window, render surface and eventual device presentation.

The presentation layer is not a second simulation. It may read fixed-duel state and confirmed event cues, but it cannot change health, damage, boss phase, timers, input queues or world-space root anchors. The duel remains deterministic at 120 Hz regardless of frame cadence or render quality.

## First implemented vertical slice

- A right-handed look-at matrix builder with explicit degeneracy checks.
- A perspective projection builder using Vulkan-style 0..1 clip depth and reversed-Z (near maps to 1, far maps to 0).
- A 3x3 percentage-closer shadow comparison helper over caller-owned 24-bit reversed-Z depth maps. Samples outside the map are treated as lit; bias is bounded and applied toward the light.
- A Rift Warden camera helper using a modest over-the-shoulder composition that keeps the two fixed combat anchors in view.
- A versioned profile describing the CPU reference backend, viewport budget, camera planes, GGX material lighting, ACES tone mapping and PCF filter.
- C tests for camera-space transforms, near/far reversed-Z mapping, shadow filtering and duel-anchor framing.

## Current capability boundary

HopeYouRise currently exposes a CPU 3D rasterizer, clipping, perspective interpolation, a 24-bit reversed-Z depth buffer, GGX lighting and ACES tone mapping. The new PCF helper compares a supplied depth map; it does not itself render the shadow map or create a host pass.

The current qualified backend is `hyr_cpu_reference`. Vulkan, Direct3D 12, Metal and WebGPU are not claimed as production renderer backends. GPU device lifecycle, swapchain, shader compilation, production assets and skeletal rigs remain separate gates.

## Build and test

With network access for the pinned HopeYouRise dependency:

```sh
cmake -S . -B build/graphics -DCMAKE_BUILD_TYPE=Debug -DRW_FETCH_HOPE_YOU_RISE=ON -DBUILD_TESTING=ON
cmake --build build/graphics --parallel
ctest --test-dir build/graphics --output-on-failure
```

Headless game-core tests remain available with `RW_FETCH_HOPE_YOU_RISE=OFF`; the camera integration tests are added only when the engine target is present.
