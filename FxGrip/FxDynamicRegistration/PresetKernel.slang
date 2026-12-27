// PresetKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Multiplies the color and keeps the alpha. A menu writes keyframes for the brightness.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        { id: 1, type: "float", name: "Brightness", key: "brightness",
          default: 1.0, minimum: 0.0, maximum: 100.0, slidermin: 0.0, slidermax: 10.0, delta: 0.1 },
        { id: 2, type: "menu", name: "Presets", selector: "managePreset", default: 0,
          items: ["Custom", "Fade to Black", "Fade from Black", "Dip to Black", "Dip to White"] },
    ],
}
*/

struct PresetValues
{
    float brightness;
};

ConstantBuffer<PresetValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
RWTexture2D<float4> destination;
SamplerState bilinear;

[shader("compute")]
[numthreads(8, 8, 1)]
void draw(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float4 color = source.SampleLevel(bilinear, gripTexCoord(tile, 0, gripImagePixel(tile, tid.xy)), 0);
    destination[tid.xy] = float4(color.rgb * values.brightness, color.a);
}
