# Gaps

What the ports showed OfxGrip to lack. A gap closes when OfxGrip has the feature, or when the reason OpenFX cannot have it is written here.

| # | Gap | Found by | State |
| --- | --- | --- | --- |
| 1 | An effect that declares `InstanceSafe` or `Unsafe` and changes its own members in `render` depended on the host to keep the promise | Reading Resolve's samples | Filled: `EffectLock` holds one render per instance, or per plug-in. `lockMembers()` covers the other hooks |
| 2 | FxGrip's `delta` word for a slider's step was dropped without a message | FxBrightness | Filled: `delta` and `increment` are both read |
| 3 | A Slang kernel has no OpenCL build, so a kernel effect got no OpenCL frames. Resolve uses OpenCL on AMD graphics cards | FxBrightness | Filled: an author writes `<kernel>.cl` beside the `.slang`, and `OpenCLKernelBackend` declares its arguments from the kernel's layout |
| 4 | A native effect had no Color Space menu, which the adapter adds. Resolve names no color space it can use, so a native color-managed effect had none | FxBrightness | Filled: the `ColorSpaceMenu` block |
| 5 | FxGrip words a manifest or a kernel can use and OfxGrip ignores without a message: `colorspace` of a color, `gradientsamples`, `gradientdepth`, `gradientdepthtype`, `selectorobject` | Reading the FxGrip examples | Filled: a color may be stated in its color space, a gradient has as many samples as the kernel asks for, and the log names each word nothing reads |
| 6 | A kernel's CUDA build needs a `.ptx`, which only a machine with `nvcc` makes. The ports had none | FxBrightness | Filled: all 16 kernels have one, made with `nvcc` 12.8 on the Windows machine |
| 7 | A native kernel effect was a filter. A native generator or transition with a kernel had to write the kernel's part of the description and the render by hand | Reading FxGradientCheckerboard and DissolveTransition | Filled: `KernelImageGenerator` and `KernelTransitionEffect` |
| 8 | A kernel could not read the source at another time, place a second image, or take a value the effect computes | FxTemporalBlur, FxPictureInPicture, Resolve's Gain | Filled by the session that brings FxGrip's features to OfxGrip: `frames`, `placements`, and `values` in a kernel's metadata |
| 9 | The memory cache of `InferencePass` ignores the source pixels, so an inference effect can show the picture of an earlier source | Soft Focus, live in Resolve | Filled on `main` by another session |
| 10 | `InferenceClip` does not save the clip it makes, so a sequence effect draws its source once a project is opened again | Light Leak, live in Resolve | Filled on `main` by another session |
| 11 | Snow's particles are plain white squares in Resolve | Snow, live in Resolve | Filled: a particle is a square, a disc, or a soft disc (`ParticleShape`). Snow draws soft discs |
| 12 | A native kernel effect ignored the rules `visibleWhen` and `enabledWhen` | FxGradientCheckerboard | Filled |
| 13 | A `selector` on a parameter other than a button did nothing | FxGradientCheckerboard | Filled: `Effect::setChangeAction` |
| 14 | A native generator with a kernel got no GPU frames | FxGradientCheckerboard | Filled |
| 15 | The mini host gave clip regions in pixels at a reduced resolution, where OpenFX has canonical coordinates | FxShape | Filled |
| 16 | An effect could not name a parameter its kernel declares | FxBrightnessAnalysis | Filled: `ParamSet::handle` |
| 17 | No call gave the mean color of an image | FxBrightnessAnalysis | Filled: `averageColor` |
| 18 | A native kernel could not declare a button | FxDynamicRegistration | Filled |
| 19 | A native effect had no font menu | FxTimeCodeGenerator | Filled: the `FontMenu` block |
| 20 | An effect could not hand its kernel an image it draws, such as text | FxTimeCodeGenerator | Filled: values of the type `imageref` |
| 21 | A native generator always had size controls | FxTimeCodeGenerator | Filled: `userPicksExtent` |
| 22 | A native effect had no window of its own | FxSimpleColorCorrector | Filled: the `EffectWindow` feature |
| 23 | The build had no way to put files such as string tables into a bundle | FxSimpleColorCorrector | Filled: `RESOURCES` |
| 24 | The names stayed English on a Mac or a PC set to another language, unless the host was started with `LANG` | FxSimpleColorCorrector | Filled on macOS and Windows. The Windows part passes OfxGrip's tests and has not run in a host |
| 25 | No call moved the playhead | FxSimpleColorCorrector | Filled: `movePlayhead`. Resolve 21 answers that it does not support it |
| 26 | A dictionary had no text form for a custom parameter | FxSimpleColorCorrector | Filled: `ValueDictionary::toText` |
| 27 | A font installed while the host runs made each new instance fail | FxTimeCodeGenerator | Filled |
| 28 | The mini host gave an instance the wrong plug-in handle, so an effect could not read its own label | FxSimpleColorCorrector | Filled |
| 29 | A control's name lost each letter outside ASCII: "Fenster öffnen" became "Fenster ??ffnen" | FxSimpleColorCorrector | Filled. Resolve shows the names right |
| 30 | The scene has no solid objects, and a kernel that draws its own had no camera to draw with | Fx3DBox | Filled: `cameraRays` gives each pixel's ray |
| 31 | The physics bake of a render was not saved, unless something else changed the instance | Bounce | Filled: the feature asks the host to save. Resolve's Fusion page answers at the next edit of the node |
| 32 | A path had no text form for its parameter | Cutout | Filled: `PathData::toText` |
| 33 | Linux had no text renderer (`TextImage`) | FxTimeCodeGenerator | Filled on `main` by another session |
| 34 | The scene kernel has no OpenCL build, so a 3D effect renders OpenCL frames on the CPU | Bounce | Filled: the kernel has one, and a 3D effect declares OpenCL |
| 35 | A window's write outside an edit scope was refused without a message, and `Value::toString` puts quotes around text, so a saved gradient or curve did not read back | FxGradientCheckerboard and Grade, live in Resolve | Filled: the log tells of the refusal, and `Value::toText` gives the plain text |
| 36 | Resolve's Fusion page states a clip range of 0 to 0, so an analysis covered one frame | FxBrightnessAnalysis and Follow, live in Resolve | Filled: the clip takes the effect's time bounds |
| 37 | An image a kernel effect computes was also declared as an input of the host | FxTimeCodeGenerator, live in Resolve | Filled |
| 38 | Resolve's Fusion page adds a key beside a parameter's first key, and sometimes loses the first key | FxDynamicRegistration, live in Resolve | Filled: the framework checks the keys and writes again |
| 39 | A font menu found no fonts while Resolve's Fusion page opened a project | FxTimeCodeGenerator, live in Resolve | Filled: the declared fonts stand in |
| 40 | Resolve's Edit page states the full frame as the region of an image well without an image, so an effect treated it as filled and drew black | FxTimeCodeGenerator, live in Resolve | Filled: a clip the host states as not connected has no region |
| 41 | Resolve shows no message whose text equals the last one, so a second pick of Credits did nothing | Product, live in Resolve | Filled: a repeated text differs by a space. On the Fusion page Resolve shows no message, and the text goes to the log |

## Not in OpenFX

OfxGrip cannot add these, because the host decides them.

- **A place in the host's 3D space** (Fx3DBox). An effect gets a camera of its own.
- **A view among the host's controls** (FxSimpleColorCorrector). The plug-in's window shows it.
- **The easing of a keyframe** (FxDynamicRegistration).
- **A divider in a menu** (FxDynamicRegistration).
- **The timeline's start timecode and drop-frame counting** (FxTimeCodeGenerator).
- **An instance's place on the timeline** (FxSimpleColorCorrector). Next and Previous use the time range each instance states.
- **The host's undo from a plug-in's window** (FxSimpleColorCorrector). An undo key the window does not use goes on to the host. Resolve's Undo command takes back a window's edit. The key itself is not checked.

The presets control, tags, the instance channel, and telemetry are in the FxGrip adapter only. That is a decision of `Docs/Layering.md`, because they depend on FxGrip's numeric IDs and file format.
