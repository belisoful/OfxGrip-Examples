// TemporalKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Adds a frame, a later one, and an earlier one. The adapter port and the native port of
// FxTemporalBlur share it.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        { id: 1, type: "integer", name: "Temporal Width (frames)", key: "timeWidth",
          default: 1, minimum: 1, maximum: 1000, slidermin: 1, slidermax: 100, delta: 1 },
    ],
    frames: [
        { key: "nextFrame", offset: 1, offsetParameter: "timeWidth" },
        { key: "previousFrame", offset: -1, offsetParameter: "timeWidth" },
    ],
}
*/

ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
Texture2D<float4> nextFrame;
Texture2D<float4> previousFrame;
RWTexture2D<float4> destination;
SamplerState bilinear;

/// A frame's color at an output pixel, transparent where the frame does not reach.
float4 colorAt(Texture2D<float4> frame, uint index, float2 imagePixel)
{
    float2 coord = gripTexCoord(tile, index, imagePixel);
    bool inside = all(coord >= float2(0.0)) && all(coord <= float2(1.0));
    return inside ? frame.SampleLevel(bilinear, coord, 0) : float4(0.0);
}

[shader("compute")]
[numthreads(8, 8, 1)]
void addFrames(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float2 imagePixel = gripImagePixel(tile, tid.xy);
    float4 result = colorAt(source, 0, imagePixel) / 3.0;
    // Each further frame counts by the alpha still open.
    float4 further = colorAt(nextFrame, 1, imagePixel) / 3.0;
    result += float4(further.rgb * (1.0 - result.a), further.a);
    further = colorAt(previousFrame, 2, imagePixel) / 3.0;
    result += float4(further.rgb * (1.0 - result.a), further.a);
    destination[tid.xy] = result;
}
