# Features

The parts of OfxGrip an author uses, and the examples that prove each in the mini host. The list follows `Docs/Parity.md` and the public headers of OfxGrip. [Results.md](Results.md) says what ran in a live host.

`FxGrip/` names stand for both ports. Each example of `AEGrip` also runs on the AEGrip adapter.

## Base classes

| Part | Example |
| --- | --- |
| `FilterEffect` | Exposure, Trail |
| `GeneratorEffect`, which adds the `GeneratorExtent` block | Ramp |
| `TransitionEffect` | Wipe, Resolve's DissolveTransition |
| `RetimerEffect` | Speed |
| `TransformEffect` | Move |
| `MultiPlaneEffect` | VectorScale |
| `KernelImageEffect` | Vignette, every native port with a kernel |
| `KernelImageGenerator` | FxGradientCheckerboard, Fx3DBox |
| `KernelTransitionEffect` | None. OfxGrip's own tests cover it |
| `InferenceImageEffect`, `InferenceImageGenerator`, `InferenceSequenceEffect` | Models |
| `SpaceImageEffect` | Snow, Bounce |
| The FxGrip adapter's `Effect` | Cutout, Follow, Remote |
| The FxGrip adapter's `KernelEffect` | Every adapter port in `FxGrip`, Grade |
| The AEGrip adapter's `Effect` | All of `AEGrip/*/*/Adapter`. Skeleton is the smallest |
| The FxGrip adapter's `SpaceEffect` and inference effects | None. They share `SpaceStage`, `InferencePass`, and `InferenceClip` with the native classes |

## Blocks

| Part | Example |
| --- | --- |
| `MaskMix`, `Unpremultiply` | Exposure |
| `ChannelSelect`, `Shutter` | Trail |
| `ColorSpaceMenu`, color management | FxBrightness |
| `FontMenu` | FxTimeCodeGenerator, whose kernel declares a font |
| `TransformParameters` | Move |
| `ActionMenu` | `AEGrip/OfxGrip/Grade` |
| `Channel` | `AEGrip/OfxGrip/Remote` |
| `TrackerPass` | `AEGrip/OfxGrip/Follow` |
| `InstanceValue` | `AEGrip/Adobe/PathMaster` |
| `SchemaRenames::values` | `AEGrip/Adobe/Resizer` |
| Pixels as straight colors (`FramePixels.hpp`) | Most of `AEGrip/Adobe` |

## Kernels

| Part | Example |
| --- | --- |
| One source on the CPU, Metal, and OpenCL | FxBrightness |
| CUDA frames | Every kernel has a `.ptx`. The tests render each on CUDA where the machine has an NVIDIA card |
| Values the effect computes | Resolve's Gain, Fx3DBox |
| Other frames of the source | FxTemporalBlur, Resolve's TemporalBlur |
| A second image, placed | FxPictureInPicture |
| A drawing outside the source | FxShape |
| A gradient, curves | FxGradientCheckerboard, Grade |
| An image the effect draws | FxTimeCodeGenerator |

## Controls, overlay, and window

| Part | Example |
| --- | --- |
| Rules that show and enable a control | Resolve's Gain, FxGradientCheckerboard |
| Click and change actions | FxSimpleColorCorrector, FxGradientCheckerboard |
| Custom values that blend between keyframes | FxSimpleColorCorrector |
| Handles in the viewer | FxShape, Move |
| A path drawn in the viewer | Cutout, `AEGrip/Adobe/PathMaster` |
| An ellipse as a handle | `AEGrip/Adobe/CircleUI` |
| The plug-in's window | FxSimpleColorCorrector, `AEGrip/Adobe/ColorBox`, `AEGrip/Adobe/HistoGrid` |
| The gradient, curves, histogram, and tracker editors | FxGradientCheckerboard, Grade, Follow. A test drives the gradient editor without its window. No test opens a window |
| `LiveImageView`, `MediaView` | None. OfxGrip's Views Probe shows both |

## Features around a render

| Part | Example |
| --- | --- |
| `Licensing` with the watermark | Product, with the `trial` provider |
| `Versioning` and an older major version | Product |
| `About`, `Debug` | Product |
| `Localization` | FxSimpleColorCorrector |
| `InstanceTracker` | FxSimpleColorCorrector |
| `Analysis` | FxBrightnessAnalysis |
| Object tracking | Follow, on the Mac |
| `PhysicsBake` | Bounce |
| `SceneCapture`: camera and lights | Fx3DBox, Snow |
| Presets | Grade |
| Preset animations (`setKeyframeValues`, `removeKeyframes`) | Title |
| Text on a point (`textArea`, `drawText`) | Title |
| The preset browser (`TileBrowser`) | Grade. No test opens the window |
| The instance channel, telemetry, the manifest check | Remote |
| Effects that make a list of effects at load | FxDynamicRegistration |
| Effects that change members in a render | None. OfxGrip's `EffectLockTests` cover it |

## Not covered

- The stores: FxFactory and StoreKit need a registered product.
- The C and Rust interfaces: `OfxGrip/rust/examples/gain-rs` is their example.
- The SceneKit engine (`makeSceneKitEngine`), `CompressedImage`, and the disk caches: OfxGrip's own tests cover them.
