# Results

Each example of `FxGrip-Examples` is ported twice. The adapter port keeps the FxGrip model. The native port is written for OpenFX. Resolve's samples are native only. A port that needs a workaround adds a line to [Gaps.md](Gaps.md).

- **Mini host**: the tests render the port in OfxGrip's headless host. A pass is no proof of a live host.
- **Resolve**: a session ran the port in DaVinci Resolve 21.1.1 on the Mac, on the pages named. [In Resolve](#in-resolve) tells what was checked.
- **Same picture**: the largest difference between the two ports, over every depth, whole and tiled, at full and at half resolution.

| Example | Adapter | Native | Mini host | Same picture | Resolve | Gaps |
| --- | --- | --- | --- | --- | --- | --- |
| FxBrightness | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion, Edit, and Color | 2, 3, 4 |
| Fx3DBox | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 30 |
| FxBrightnessAnalysis | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 16, 17, 36 |
| FxDynamicRegistration | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 12, 15, 18, 38 |
| FxGradientCheckerboard | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 5, 7, 12, 13, 14, 35 |
| FxPictureInPicture | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion, Edit, and Color | 3, 8 |
| FxShape | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 8, 15 |
| FxSimpleColorCorrector | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 22 to 26, 29 |
| FxTemporalBlur | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion and Color | 3, 8 |
| FxTimeCodeGenerator | Done | Done | Pass on the CPU, Metal, and OpenCL | 0 | Pass on Fusion, Edit, and Color | 19, 20, 21, 27, 37, 39, 40 |
| Resolve: Gain | None | Done | Pass on the CPU, Metal, and OpenCL | | Pass on Fusion and Color | 3, 8 |
| Resolve: DissolveTransition | None | Done | Pass on the CPU, Metal, and OpenCL | | Pass on Fusion and Edit | |
| Resolve: TemporalBlur | None | Done | Pass on the CPU, Metal, and OpenCL | | Pass on Fusion and Color | 3, 8 |
| Resolve: RandomFrameAccess | None | Done | Pass on the CPU, Metal, and OpenCL | | Pass on Fusion and Color | 3, 8 |
| Features: Product | None | Done | Pass on the CPU | | Pass on Fusion, Edit, and Color | 28, 41 |
| Features: Bounce | None | Done | Pass on the CPU, Metal, and OpenCL | | Pass on Fusion and Color | 31 |
| Features: Trail | None | Done | Pass on the CPU | | Pass on Fusion and Color | |
| Features: Grade | Done | None | Pass on the CPU, Metal, and OpenCL | | Pass on Fusion and Color | 35 |
| Features: Cutout | Done | None | Pass on the CPU | | Pass on Fusion and Color | 32 |
| Features: Follow | Done | None | Pass on the CPU, with the Mac's Vision | | Pass on Fusion and Color | 36 |
| Features: Remote | Done | None | Pass on the CPU | | Pass on Fusion and Color | |
| Features: Title | Done | None | Pass on the CPU | | Not run | |

[Features.md](Features.md) names the example that proves each part of OfxGrip.

The nine bundles in `Native` pass their mini host tests. In DaVinci Resolve 21.1.1 on the Mac, each matched the values it computes on Fusion clips, on 2026-12-26. Snow was compared by eye. Its flakes were squares then, and are soft discs since 2026-12-27. Soft Focus and Light Leak then showed gaps 9 and 10. Wipe also wipes between two clips on the Edit page. On the Color page, every effect of the nine except Wipe matches as well, on 2026-12-27. Resolve does not offer a transition for a node.

## The ports of AEGrip-Examples

All 54 effects have both versions. They pass the mini host's tests on the Mac, on the CPU, Metal, and OpenCL, and on Linux. They ran in Resolve on the Mac (see below). On Windows with an NVIDIA RTX 5070 Ti (2026-12-29) all 201 tests pass, with OpenCL and without it. Every effect with a kernel renders its float frames on the card there, `InvertProcAmp` with its new `ProcAmpKernel.ptx` too, and an effect without a kernel renders on the CPU.

The tests compare the two versions at 8, 16, and 32 bits, whole and in tiles, at full and half resolution. They agree within the rounding of the depth, or 0.0002 on a GPU. The exceptions:

| Effect | How the versions differ |
| --- | --- |
| Snow, Bounce | Not compared pixel by pixel, because the scenes have different sizes and cameras. Each version is checked by itself |
| VectorScale | The adapter scales the layer's own colors, because AEGrip has no motion planes |
| LightLeak | Compared by the values of the clip it makes |
| Move | The cubic filter differs by up to 0.03 at the picture's edge, where its alpha leaves the range from 0 to 1. The other filters agree |
| FxSimpleScale | The adapter's kernel cuts the picture off at its edge. The direct version blends the last pixel, and averages when it makes the picture smaller |
| Product, FxDynamicBrightness | A color above white is cut off before or after the alpha. The versions agree on an opaque picture |

OpenFX counts an angle counterclockwise, and Adobe clockwise. So the same turn has the opposite sign in the adapter version's controls and in After Effects.

### These ports in Resolve

The run of 2026-12-29 used DaVinci Resolve 21.1.1 free on the Mac, on the Fusion page.

- **Pictures**: all 77 bundles load, and 79 Fusion clips, one for each port and for Title and Grade of `Features`, match the frames the mini host renders within 0.0014 (0.004 over an 8-bit background). 67 of them were compared after a save, a quit, and a restart. The Features version of Grade gives black as 0.002, in the mini host too, because its curve table holds the curve at the centers of 256 texels.
- **Controls in the viewer**: the color box, the histogram grid, Follow's and Cutout's points, and the levels and curves of Grade work in the adapter version. The panels had no background before gap 59 was filled.
- **Windows**: ColorBox, HistoGrid, and Grade open theirs in the direct version. A pick in the color box changes the picture at once.
- **Analysis**: Follow tracks the corner over 120 frames, and HistoGrid measures a frame.
- **Title**: the text takes umlauts, "Fade In and Out" writes its four keys, and "Remove Fade" takes them back.
- **Preset browser**: Grade's opens with its pictures, categories, and search. A chosen preset draws at once.
- **Panel**: Supervisor hides its advanced controls in both versions (gap 60). In the adapter version the flavors keep the declared names, because Resolve keeps a menu's first entries.
- **Half-float sources** (2026-12-29): all 79 clips match the mini host within 0.0016 with a Background of 16-bit float. Before that, Convolutrix (Adapter) was wrong along an edge. The adapter offered half floats, and six ports took them for an integer depth and cut values off at 0 and 1: Convolutrix, Paramarama, Skeleton, Portable, SmartyPants, and Noise. The adapter now offers only the depths After Effects has.
- **Depth of the generators** (2026-12-29): Fx3DBox, FxGradientCheckerboard, and FxTimeCodeGenerator in both versions, and Ramp, give Fusion 32-bit float images, on new clips and, for Fx3DBox, in a saved project too. Before that Fx3DBox gave 8-bit ones. The others were not measured then (gap 64).
- **Not checked on the Mac**: these ports on the Edit and Color pages. [On Windows](#in-resolve-on-windows) the Color page was tried.

## In Resolve

The run of 2026-12-26 used DaVinci Resolve 21.1.1 free on the Mac.

- **Pictures**: 39 Fusion clips, one or more for each port, match the frames the mini host renders. FxBrightnessAnalysis differs by at most 0.0019 after its analysis.
- **Edit page**: FxBrightness (adapter) as a filter, Time Code Generator (adapter) as a generator, and Dissolve and Wipe between two clips.
- **Color page**: 30 ports sit on the nodes of 30 clips. Each picture matches the mini host's within 0.0019. 18 of them were compared again with other values, within 0.0014. Resolve shows the untouched source where an effect's alpha is below 1, and the comparison allows for that.
- **Color page, controls**: the handles of Follow and Cutout write the place of the drop, and one Undo takes back Follow's. Start Analysis and Track run from the Settings panel. An edit in the window of Grade or FxSimpleColorCorrector draws the thumbnail at once, and the viewer follows when the playhead moves.
- **Color page, reopen**: after a save, a quit, and a restart, 28 of 29 stills are the same to the byte. The other is Grade, which was fixed in between, and it matches its saved levels within 0.0014. RandomFrameAccess was compared through a render, because Resolve cannot export its still.
- **Color page, second pass** (2026-12-27): 16 more clips carry the eight filters and two generators of `Native`, both ports of Fx3DBox and FxGradientCheckerboard, and both Time Code Generators. Each matches the mini host's picture within 0.0014 with default values, and 11 of them match with changed ones. Soft Focus was compared through a render, because its model takes longer than the ten seconds that Resolve's still export waits.
- **Color page, generators**: Resolve offers a generator for a node only if it declares the General context. The native archetype declares it. The adapter ports of the three generators add it with `extraContexts`.
- **Color page, second inputs**: Resolve gives the node a second input pair. FxPictureInPicture, the image well of FxBrightnessAnalysis, and the Time Code Image Well read a connected node, in both ports, within 0.0014.
- **Color page, Grade**: the Faded preset and a curve drawn in the window match the mini host within 0.0012. Resolve's Undo skips the edit made in the window, and the edit stays.
- **Color page, transparency**: with "OFX Alpha > Use For Mixing" off in the node's menu, Cutout shows only the shape on black. Its earlier comparison could not show the shape, because the source filled the parts that were cut.
- **Color page, second reopen**: after a save, a quit, and a restart, 44 of 44 stills are the same to the byte. The renders of RandomFrameAccess and Soft Focus match too.
- **Editor windows**: the color wheel, the gradient editor, and the levels and curves editors open. An edit draws at once. Undo takes back a gradient or curve edit in one step, and the gradient editor follows it. Saved gradients and curves return after a reopen.
- **Analysis**: the Inspector's Start Analysis and Track buttons run over the whole clip. The track returns after a reopen.
- **Keyframes**: the presets of FxDynamicRegistration set the right keys in 160 of 160 changes.
- **Bounce**: the bake is saved when the node is edited after a render. Resolve does not ask for it at a plain save on the Fusion page.

- **Image wells on the Edit page** (2026-12-27): Resolve's Inspector offers no input for a second clip on the Edit page, so an image well stays empty there. FxPictureInPicture then shows its source. The Time Code Image Well drew black in place of the footage, which was gap 40. Both ports now show the footage with the time code, and each picture matches the mini host's within 0.0013.
- **FxShape outside its source** (2026-12-27): with the source cropped to its middle, the output grows to the full frame, and both shapes draw past the source. The two ports are the same to the byte.
- **German names** (2026-12-27): with OfxGrip set to German through `OFXGRIP_LANGUAGE`, both FxSimpleColorCorrector ports show "Farbton/Sättigung" and "Fenster öffnen" with every letter right. English returns at the next normal start. The effect's name in the library stays the same, because the ports state it.
- **Credits** (2026-12-27): the text opens in a window of Resolve on the Edit and Color pages. A second pick in a row opened nothing, which was gap 41, and now opens the window again. The Fusion page shows no message of any plug-in. The text is in the plug-in's log there.
- **Remote's channel** (2026-12-27): a tint sent to every instance and a tint sent to one instance both arrive at the next change of the node, once each. The status text names the companion, and the picture follows. The tint returns after a restart.
- **Follow's Track from a script** (2026-12-27): the hang is Resolve's (Q-RESOLVE-050). Resolve locks up when a script presses the button while the timeline still renders the node. After the render, the scripted press tracks all 120 frames.

Not checked: FxBrightnessAnalysis on the Edit page, and the soft flakes of Snow. [On Windows](#on-windows) tells what was checked there.

## On Windows

Reported on 2026-12-27 by the session on the Windows machine (MSVC 19.44, RTX 5070 Ti), with OfxGrip `378cb6b`.

- All bundles build without a compiler warning. The 51 tests that Windows has pass in the mini host, in a build without OpenCL and in one with it. Two faults in the test code were fixed first.
- With OpenCL, the ports of the FxGrip examples, Resolve's samples, and Grade render on the graphics card.
- Follow builds, but its test needs the Mac's Vision and does not run.
- With CUDA, every kernel renders on the graphics card and matches the CPU. The largest difference is 0.000054, in Simple Scale, whose limit is 0.0003. The tests ask for CUDA frames since then, and on a machine with an NVIDIA card a float frame that comes from the CPU instead fails them. They pass with the OfxGrip commit that [README.md](README.md) names.
- Bounce and Snow render on the graphics card with CUDA and with OpenCL. Bounce gives the CPU's frame, and Snow differs by at most 0.0000002.

### In Resolve on Windows

Reported on 2026-12-27 by the same session: DaVinci Resolve 21.2.0 free, Windows 10, OfxGrip `629851f`.

- **Every effect**: Resolve lists all 48 effects of the 40 bundles. Each rendered at 1920x1080 on a Fusion clip, without an error or a warning in its log. The source was a plain Background. Speed changes nothing on it.
- **CUDA**: 35 effects render on the graphics card, 3 of them only once a setting changes their picture. Twelve render on the CPU, because they have no kernel: Clouds, Cutout, Exposure, Follow, Light Leak, Product, Ramp, Remote, Soft Focus, Trail, Vector Scale, and Wipe.
- **FxSimpleColorCorrector**: the color wheel opens in both ports. In the adapter port a drag changes the picture, the Close button closes the window, and Undo brings the color back.
- **FxGradientCheckerboard**: Edit Gradient is enabled once Use Gradient for Color 2 is on, and opens in both ports. In the adapter port an edit changes the picture.
- **Grade**: the levels and curves editors open, an edit draws at once, and the edits return after a save and a restart.
- **FxTimeCodeGenerator**: at frame 119 of a 24 fps timeline both generators draw 00:00:04:23. The adapter filter at 29.97 fps draws 00:00:04;28.
- **Product**: on the Edit page, Credits opens its message twice in a row.
- **German names**: both FxSimpleColorCorrector ports show their names with every letter right.

Not checked on Windows: the pixels of each picture against the mini host's, an edit in the windows of the native ports, the time code in the native filter, the Color page, the other effects on the Edit page, real footage, playback speed, and Remote with a companion.

Reported on 2026-12-29 by the same session, for the ports of AEGrip-Examples: DaVinci Resolve 21.2.0 free, Windows 10, RTX 5070 Ti, OfxGrip `e73894a`, examples `29bb62d`.

- **Every effect**: all 126 bundles load, and all 134 effects render on the Fusion page with their default values. The logs hold no error. Their one warning is Resolve's rule for menus, for Supervisor's adapter version.
- **Adapter against direct version**: of the pairs compared as 32-bit files, every one gives the same picture (largest difference 0.000001) except Cutout, whose direct version starts with a path and whose adapter version starts with none. 32 pairs were rendered at 640x360, nine that depend on the position and five with CUDA kernels at 1920x1080, and eight on a moving source at frame 20. Speed was not compared, because Fusion runs its direct version as a retimer without the control.
- **Color page**: Circle UI's handle, Invert ProcAmp during playback, Title's text, handle, and fade, and Grade's look and curves panel work, all in the adapter version. The panel has its background (gap 59). ColorBox's window opens and picks in the direct version. The viewer shows the pick when the playhead moves.
- **Edit page**: twelve effects draw on clips: the adapter versions of CircleUI, ColorGrid, Title, Grade, Vignette, InvertProcAmp, Snow, Follow, HistoGrid, and Trail, and the direct versions of PathMaster and ColorBox. Changed settings and a fade draw too. Wipe and Resolve's Dissolve work as transitions, and Fx3DBox (Adapter) as a generator.
- **Save, quit, and reopen**: every effect, setting, and keyframe of these returns. Of 16 stills, those of HistoGrid and Fx3DBox are the same to the byte. The others differ by 1/255, and InvertProcAmp by 2/255. A clip without an effect differs by 1/255 after a restart too.
- **Follow**: Track cannot work on Windows, because the system has no object tracker. That run showed the user nothing. Both versions now send a message. For the adapter version on the Edit page (2026-12-29, OfxGrip `35215c3`) Resolve showed only its own text, that the effect could not be run. With `107262b` (gap 63) Track opens a window with the reason in both versions, also on a second press. The Fusion page shows no messages.
- **Source depths** (2026-12-29, OfxGrip `35215c3`): both versions of InvertProcAmp, Shifter, Fx3DBox, FxBrightness, and FxSimpleColorCorrector draw with a Background at Default, 16-bit float, and 32-bit float, without an error in the logs. On ten rows of each picture the versions differ by at most 0.0002, and the source depths by at most 0.0004. All 411 output frames on CUDA were 32-bit float, so only the mini host shows a half-float output there.
- **Depth of the generators** (2026-12-29): Fx3DBox, FxGradientCheckerboard, and FxTimeCodeGenerator in both versions, and Ramp, gave Fusion 8-bit images with OfxGrip `35215c3`. With `107262b` they give 32-bit float, on a new clip and in the project saved before (gap 64).
- **Windows on the Edit page** (2026-12-29): the levels and curves windows of Grade (the feature example and the direct version) open, keep their edits, and change the picture. The viewer shows an edit when the playhead moves. The preset browser shows its pictures and categories, finds a name, and applies a pick.
- **HistoGrid**: Measure This Frame of the adapter version shows the colors of the frame under the playhead. The direct version showed those of the clip's first frame on the Edit page with OfxGrip `107262b`. With `f3b9c91` (gap 65) both versions show the color of the frame under the playhead at three frames each on the Edit, Fusion, and Color pages. On the Fusion page a script set the button, because the Inspector there took almost no clicks, not even for a node of Resolve's own. The clip had one solid color per frame, so this checks the frame and not the grid's cells.
- **Not checked**: the other effects on the Edit page, the adapter version of Grade's windows there, a real press of HistoGrid's button on the Fusion page, and the pictures against the mini host's.
- Resolve can crash while it quits, in its own `fusionsystem.dll`. The cause of the first crash found here is a Console variable that still holds a deleted Saver node. It also happens without a plug-in.

## Differences a port chooses

- **FxBrightness**: Final Cut Pro gives the effect linear light. An OpenFX host gives the frames of its timeline. Both ports declare color management, and convert to linear light and back once the color space is known. The host names it, or the user picks it in the Color Space menu. With Automatic on a host that names none, the slider multiplies the encoded values.
- **Fx3DBox**: Final Cut Pro places the box in its own 3D space. OpenFX has none, so both ports add OfxGrip's camera controls. The box faces the camera at first.
- **FxBrightnessAnalysis**: the analysis averages the stored values on the CPU, so there is no menu for the GPU. The image well is the clip `Image_Well`.
- **FxDynamicRegistration**: OpenFX has no divider in a menu and no easing for a keyframe, so both are left out. The two scale effects read a clear edge pixel in another way than FxGrip's.
- **FxGradientCheckerboard**: the native port has size controls, and a rule in place of the selector. OpenFX hosts have no gradient control, so both ports add an Edit Gradient button that opens an editor in the plug-in's window. The window works in Resolve.
- **FxShape**: the circle and the rectangle have soft edges.
- **FxSimpleColorCorrector**: OpenFX has no place for a view among a host's controls, so the color wheel is in the plug-in's window. The names come from a string table in English and German.
- **FxTimeCodeGenerator**: OpenFX states no start timecode and no drop-frame counting, so the count starts at the effect. The text is drawn at full resolution and sampled.
- **Resolve: Gain**: the sample also turns the channel sliders off when the clip has no alpha. The port takes RGBA clips only, so its rule reads the checkbox alone.
- **Resolve: DissolveTransition**: the sample weighs each color by its alpha a second time. The port dissolves the frames as the host gives them.

## Run the ports

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DEXAMPLES_BUILD_PORTS=ON
cmake --build build --target ports_tests
build/Tests/ports_tests
```
