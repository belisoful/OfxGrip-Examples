# Gaps

What the ports showed OfxGrip to lack. A gap closes when OfxGrip has the feature, or when the reason OpenFX cannot have it is written here.

| # | Gap | Found by | State |
| --- | --- | --- | --- |
| 1 | An effect that declares `InstanceSafe` or `Unsafe` and changes its own members in `render` depended on the host to keep the promise | Reading Resolve's samples | Filled: `EffectLock` holds one render per instance, or per plug-in. `lockMembers()` covers the other hooks |
| 2 | FxGrip's `delta` word for a slider's step was dropped without a message | FxBrightness | Filled: `delta` and `increment` are both read |
| 3 | A Slang kernel has no OpenCL build, so a kernel effect got no OpenCL frames. Resolve uses OpenCL on AMD graphics cards | FxBrightness | Filled: an author writes `<kernel>.cl` beside the `.slang`, and `OpenCLKernelBackend` declares its arguments from the kernel's layout |
| 4 | A native effect had no Color Space menu, which the adapter adds. Resolve names no color space it can use, so a native color-managed effect had none | FxBrightness | Filled: the `ColorSpaceMenu` block |
| 5 | FxGrip words a manifest or a kernel can use and OfxGrip ignores without a message: `colorspace` of a color, `gradientsamples`, `gradientdepth`, `gradientdepthtype`, `selectorobject` | Reading the FxGrip examples | Filled: a color may be stated in its color space, a gradient has as many samples as the kernel asks for, and the log names each word nothing reads |
| 6 | A kernel's CUDA build needs a `.ptx`, which only a machine with `nvcc` makes. The ports had none | FxBrightness | Filled: every kernel has one, made with `nvcc` 12.8 on the Windows machine |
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
| 42 | Only the FxGrip adapter had the instance channel, so a direct version could not talk to a companion app | Remote | Filled: the `Channel` block |
| 43 | Only the FxGrip adapter had object tracking | Follow | Filled: the `TrackerPass` block |
| 44 | A native effect wrote keyframes one at a time | Title, Grade | Filled: `ParamSet::setKeys` writes a list in one step, and `writeKeys` replaces the ones there are |
| 45 | A native effect had no parameter for a path, no handle that draws a new one, and no way to turn it into a mask | Cutout, PathMaster | Filled: `addPath`, `PathPartOption::Drawing`, and `pathCoverage` |
| 46 | A native effect that computes with straight colors had to convert each pixel by hand | Convolutrix, SmartyPants, Shifter | Filled: `FramePixels.hpp` reads and writes `PixelF` at any depth, and the resampler reads straight colors |
| 47 | No handle drew an ellipse | CircleUI | Filled: `EllipsePart` |
| 48 | A menu could not run an action and return to its first entry | Grade | Filled: the `ActionMenu` block |
| 49 | A native effect had no value that lives with an instance and that a render may read | PathMaster | Filled: `InstanceValue` |
| 50 | A percent slider, and a region that grows by pixels, each took several lines | Several | Filled: `addPercent` and `grownByPixels` |
| 51 | A renamed control's old menu entries could not be mapped to the new ones | Resizer | Filled: `SchemaRenames::values` |
| 52 | The adapter gave a kernel one layer. It took no second layer, other frame, picture of the effect, or placement | FxPictureInPicture, TemporalBlur, the time codes | Filled: `KernelRun` has `layers`, `pictures`, and `placements` |
| 53 | The adapter handed each kernel straight colors, so a kernel written for premultiplied ones drew a wrong edge | The FxGrip group | Filled: `KernelAlpha::Premultiplied` |
| 54 | The adapter dropped a path parameter, because OpenFX has none | Cutout, PathMaster | Filled: the user draws the path in the viewer. A switch "Edit" beside it shows the handles |
| 55 | The adapter could not write keyframes, move the playhead, or list the other instances | Title, FxDynamicBrightness, FxSimpleColorCorrector | Filled: `setKeys`, `editKeys`, `movePlayhead`, and `effectStarts`, which sees the instances of its own process |
| 56 | The adapter had no font menu and no color picker | The time codes, ColorBox | Filled: `FontMenu`, and `pickColor` with the system's panel on macOS and its dialog on Windows |
| 57 | The mini host sent tiles to an effect that states it takes none, so Soft Focus and Clouds drew their whole picture into each tile | Soft Focus, Clouds | Filled. A real host sends none |
| 58 | Vignette had no OpenCL kernel | Vignette | Filled in this repository |
| 59 | Resolve draws a filled rectangle or polygon of the overlay as its outline, so a control in the viewer had no background and a shape's body no tint | Grade, ColorBox, HistoGrid, FxShape | Filled: OfxGrip fills them with lines, one for each screen pixel (Q-RESOLVE-060) |
| 60 | The adapter skipped the rules that hide controls when the host refused another change of the panel, such as new names in a menu | Supervisor | Filled: each part of the panel is updated by itself, and a problem that stays is logged once |
| 61 | The switch that shows a control in the viewer had no name of its own: "Show Control" | FxSimpleColorCorrector | Filled: "Show Hue/Saturation Control", also in a translated panel |
| 62 | A simulation started at time zero, although a clip can start hours later | Snow | Filled: `SpaceStage::sourceStart`, and `startSimulationAtSource` for an engine of the effect's own |
| 63 | Resolve replaces the text of an error message with its own, so a failed Track showed no reason on the Edit page | Follow, live in Resolve on Windows | Filled: OfxGrip sends an error text as a plain message there |
| 64 | Resolve gave a generator an 8-bit output, although the effect lists 32-bit float | Fx3DBox, live in Resolve | Filled: a generator states its deepest depth there |
| 65 | On Resolve's Edit page an effect that asked for the current time got 0, so the direct version of HistoGrid measured the clip's first frame | HistoGrid, live in Resolve on Windows | Filled: `currentTime` gives the time of the last change there |

## Not in OpenFX

OfxGrip cannot add these, because the host decides them.

- **A place in the host's 3D space** (Fx3DBox). An effect gets a camera of its own.
- **A view among the host's controls** (FxSimpleColorCorrector). The plug-in's window shows it.
- **The easing of a keyframe** (FxDynamicRegistration).
- **A divider in a menu** (FxDynamicRegistration).
- **A menu of the host's own masks** (Cutout, PathMaster). The user draws the path in the viewer.
- **A control of the effect among the host's** (ColorBox, ColorGrid, HistoGrid, Grade). A button opens the control in the plug-in's window. OpenFX has such controls as an option, which Resolve does not offer, and OfxGrip does not use it.
- **The composition's camera, lights, and background** (Fx3DBox, Snow). The effect declares its own.
- **The host application's menu commands and messages between effects**. An AEGrip effect that uses them compiles, and they do nothing.
- **New entries for a menu that is already shown**, on a host with fixed menus such as Resolve.
- **The timeline's start timecode and drop-frame counting** (FxTimeCodeGenerator).
- **An instance's place on the timeline** (FxSimpleColorCorrector). Next and Previous use the time range each instance states.
- **The host's undo from a plug-in's window** (FxSimpleColorCorrector). An undo key the window does not use goes on to the host. Resolve's Undo command takes back a window's edit. The key itself is not checked.

The presets control, tags, the instance channel, and telemetry are in the FxGrip adapter only. That is a decision of `Docs/Layering.md`, because they depend on FxGrip's numeric IDs and file format.
