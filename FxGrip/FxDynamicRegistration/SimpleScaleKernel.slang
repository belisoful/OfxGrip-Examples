// SimpleScaleKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Scales the image about a center the effect computes. The adapter port of Simple Scale uses it.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "gamma", primaries: "host" },
    parameters: [
        { id: 1, type: "float", name: "Scale", key: "scale",
          default: 1.5, minimum: 0.001, maximum: 100.0, slidermin: 0.001, slidermax: 10.0, delta: 0.1 },
    ],
    values: [
        { key: "center", type: "point", pixelUnits: true },
    ],
}
*/

struct ScaleValues
{
    float scale;
    float2 center;
};

ConstantBuffer<ScaleValues> values;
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
    float2 from = values.center + (gripImagePixel(tile, tid.xy) - values.center) / values.scale;
    float2 coord = gripTexCoord(tile, 0, from);
    bool inside = all(coord >= float2(0.0)) && all(coord < float2(1.0));
    destination[tid.xy] = inside ? source.SampleLevel(bilinear, coord, 0) : float4(0.0);
}
