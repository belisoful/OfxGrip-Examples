// ColorKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Multiplies an image by a color. The adapter port and the native port of FxSimpleColorCorrector share
// it. README.md has the command that generates the files beside this one.
//
// The names of the parameters are keys of Resources/<language>.lproj/Localizable.strings.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        // Holds a hue and a saturation (HueSaturation.hpp).
        { id: 1, type: "custom", name: "FxSimpleColorCorrector::HueSaturation", key: "hueSaturation" },
        { id: 2, type: "float", name: "FxSimpleColorCorrector::Value", key: "value",
          default: 1.0, minimum: 0.0, maximum: 1.0, delta: 0.1 },
        { id: 3, type: "button", name: "FxSimpleColorCorrector::ShowWindow", key: "showWindow", selector: "clickShowWindow" },
        { id: 4, type: "button", name: "FxSimpleColorCorrector::NextInstance", key: "nextInstance", selector: "clickNextInstance" },
        { id: 5, type: "button", name: "FxSimpleColorCorrector::PreviousInstance", key: "previousInstance", selector: "clickPreviousInstance" },
        { id: 6, type: "button", name: "FxSimpleColorCorrector::CloseWindow", key: "closeWindow", selector: "clickCloseWindow" },
    ],
    // The effect makes it from the hue, the saturation, and the value.
    values: [ { key: "color", type: "rgba" } ],
}
*/

struct ColorValues
{
    float4 color;
};

ConstantBuffer<ColorValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
RWTexture2D<float4> destination;
SamplerState bilinear;

[shader("compute")]
[numthreads(8, 8, 1)]
void colorize(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    destination[tid.xy] = source.SampleLevel(bilinear, gripTexCoord(tile, 0, gripImagePixel(tile, tid.xy)), 0) * values.color;
}
