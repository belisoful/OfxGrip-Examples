# OfxGrip Examples

OpenFX plug-ins on [OfxGrip](https://github.com/belisoful/OfxGrip). Each example is one short source file that starts with what it shows.

- `Native` has one example for each base class of OfxGrip's native layer. The table below lists them.
- `FxGrip` has the examples of `FxGrip-Examples`, each on the FxGrip adapter and as a native effect.
- `AEGrip` has the examples of `AEGrip-Examples`, each on the AEGrip adapter and written for OfxGrip's own interface. [Below](#the-ports-of-aegrip-examples) is where to find both.
- `Features` has one example for each group of features that the others do not show.
- `Resolve` has the four samples that DaVinci Resolve installs, written as native effects.

[Results.md](Results.md) says which ports run and where. [Gaps.md](Gaps.md) lists what they showed OfxGrip to lack. [Features.md](Features.md) names the example for each part of OfxGrip.

| Example | Base class | What it does |
| --- | --- | --- |
| [Exposure](Native/Exposure/Exposure.cpp) | `FilterEffect` | Brightens or darkens in stops, with a mask and a mix |
| [Ramp](Native/Ramp/Ramp.cpp) | `GeneratorEffect` | Blends two colors from bottom to top |
| [Wipe](Native/Wipe/Wipe.cpp) | `TransitionEffect` | Moves a soft edge across the frame |
| [Speed](Native/Speed/Speed.cpp) | `RetimerEffect` | Plays a clip faster or slower, and blends frames |
| [Move](Native/Move/Move.cpp) | `TransformEffect` | Moves, turns, and scales, with on-screen handles |
| [Vignette](Native/Vignette/Vignette.cpp) | `KernelImageEffect` | Darkens the corners with a Slang kernel |
| [Models](Native/Models/Models.cpp): Soft Focus | `InferenceImageEffect` | Blurs through an inference backend |
| [Models](Native/Models/Models.cpp): Clouds | `InferenceImageGenerator` | Makes an image from a seed |
| [Models](Native/Models/Models.cpp): Light Leak | `InferenceSequenceEffect` | Makes a clip once and adds it to the source |
| [Snow](Native/Snow/Snow.cpp) | `SpaceImageEffect` | Draws particles in front of the source, with a camera and lights |
| [VectorScale](Native/VectorScale/VectorScale.cpp) | `MultiPlaneEffect` | Scales motion and disparity planes |
| [Product](Features/Product/Product.cpp) | `FilterEffect` | Has a trial license, menus, and an upgrade from version 1 |
| [Bounce](Features/Bounce/Bounce.cpp) | `SpaceImageEffect` | Saves the steps of a simulation in the project |
| [Trail](Features/Trail/Trail.cpp) | `FilterEffect` | Averages the frames of a shutter, in chosen channels |
| [Grade](Features/Grade/Grade.cpp) | the adapter's `KernelEffect` | Has levels, curves, presets with a browser, and editors in a window |
| [Cutout](Features/Cutout/Cutout.cpp) | the adapter's `Effect` | Keeps the inside of a path drawn in the viewer |
| [Follow](Features/Follow/Follow.cpp) | the adapter's `Effect` | Tracks an object and darkens the rest |
| [Remote](Features/Remote/Remote.cpp) | the adapter's `Effect` | Takes presets from a companion app |
| [Title](Features/Title/Title.cpp) | the adapter's `Effect` | Draws a text on a point, with a fade at a click |

The backends in Models are small functions in place of a model, so the example needs no weights.

## The ports of AEGrip-Examples

`AEGrip-Examples` has 54 effects. Each is here in two versions that share their kernels:

- `AEGrip/<group>/<name>/Adapter` keeps AEGrip's interface and runs on OfxGrip's AEGrip adapter. A host shows these effects in the group "OfxGrip Examples/AEGrip".
- The direct version is written for OfxGrip's own interface and uses no adapter. Its folder depends on the group:

| Group | What the effects are | Direct version |
| --- | --- | --- |
| `AEGrip/Adobe` | The 18 samples of the After Effects SDK | The `Native` folder beside the adapter's |
| `AEGrip/OfxGrip` | The 23 examples of this repository that AEGrip also has | `Native`, `Features`, or `Resolve`. Cutout, Follow, Grade, Remote, and Title in `Features` use the FxGrip adapter, so their direct versions are in `AEGrip/OfxGrip/<name>/Native` |
| `AEGrip/FxGrip` | The 13 effects of `FxGrip-Examples` | `FxGrip/<name>/Native`. FxDynamicBrightness and FxSimpleScale are in FxDynamicRegistration, and the three time codes are in FxTimeCodeGenerator |

The files of `FxGrip-Examples` are in `FxGrip` in the same two versions: `Adapter` runs on the FxGrip adapter, and `Native` uses none.

## Requirements

- CMake 3.24 or later, Ninja, and a C++20 compiler
- A checkout of OfxGrip next to this folder, or `-DOFXGRIP_DIR=/path/to/OfxGrip`. It needs commit `a293bd2` of `main` or a later one

## Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests load each bundle in OfxGrip's mini host and check what it renders.

The bundles are in the folders `Native`, `FxGrip`, `AEGrip`, `Resolve`, and `Features` of `build`. `-DEXAMPLES_BUILD_PORTS=OFF` builds `Native` alone. A host reads them from its OpenFX folder: `/Library/OFX/Plugins` on macOS, `C:\Program Files\Common Files\OFX\Plugins` on Windows, and `/usr/OFX/Plugins` on Linux.

## Change a kernel

The files `slangc` generates are beside the kernel, so a build does not need it. After a change to a `.slang`, such as `VignetteKernel.slang`, run this with `slangc` on the path:

```bash
../OfxGrip/scripts/ofxgrip-slang.sh --entry vignette --targets metal,cpp,cuda,spirv Native/Vignette/VignetteKernel.slang
```

A CUDA render uses `VignetteKernel.ptx`, which is also beside the kernel. After a change, make it again with NVIDIA's `nvcc` 12.8 (`--nvcc`). A newer `nvcc` writes files that older drivers refuse.

`<kernel>.cl` is the kernel in OpenCL C, written by hand. Change it with the `.slang`. An effect whose kernels all have one renders OpenCL frames.

A `Resources` folder of a port goes into both of its bundles. It holds string tables, such as `de.lproj/Localizable.strings`.

A kernel has another name than the plug-in's source file, because the generated C++ is `<kernel>.cpp`.

## License

MIT. See [LICENSE](LICENSE).
