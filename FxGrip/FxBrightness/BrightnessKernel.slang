// BrightnessKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Multiplies the color of an image and keeps its alpha. The adapter port and the native port of
// FxBrightness share it. README.md has the command that generates the files beside this one.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        { id: 1, type: "float", name: "Brightness", key: "brightness",
          default: 1.0, minimum: 0.0, maximum: 100.0, slidermin: 0.0, slidermax: 5.0, delta: 0.1 },
    ],
}
*/

struct BrightnessValues
{
    float brightness;
};

ConstantBuffer<BrightnessValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
RWTexture2D<float4> destination;
SamplerState bilinear;

[shader("compute")]
[numthreads(8, 8, 1)]
void brighten(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float4 color = source.SampleLevel(bilinear, gripTexCoord(tile, 0, gripImagePixel(tile, tid.xy)), 0);
    destination[tid.xy] = float4(color.rgb * values.brightness, color.a);
}
