// BoxKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Draws a box with six flat colors as a camera sees it: one ray per sample, met with the box's planes.
// The adapter port and the native port of Fx3DBox share it. README.md has the command that generates the
// files beside this one.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    // The effect makes them from its camera (Box.hpp).
    values: [
        { key: "eye", type: "rgba" },
        { key: "rayPerX", type: "rgba" },
        { key: "rayPerY", type: "rgba" },
        { key: "rayBase", type: "rgba" },
        { key: "low", type: "rgba" },
        { key: "high", type: "rgba" },
    ],
}
*/

/// - eye → the camera, with the near plane in w.
/// - rayPerX, rayPerY, rayBase → a pixel's ray, linear in its place from -1 to 1. The far plane is
///   in the last one's w.
/// - low, high → two corners of the box.
struct BoxValues
{
    float4 eye;
    float4 rayPerX;
    float4 rayPerY;
    float4 rayBase;
    float4 low;
    float4 high;
};

ConstantBuffer<BoxValues> values;
ConstantBuffer<GripTile> tile;
RWTexture2D<float4> destination;

float4 boxColor(float2 pixel)
{
    float2 place = gripImageCoord(tile, pixel) * 2.0 - 1.0;
    float3 ray = values.rayPerX.xyz * place.x + values.rayPerY.xyz * place.y + values.rayBase.xyz;
    // A ray beside a plane never meets it.
    ray = select(abs(ray) < 1e-9, float3(1e-9), ray);
    float3 toLow = (values.low.xyz - values.eye.xyz) / ray;
    float3 toHigh = (values.high.xyz - values.eye.xyz) / ray;
    float3 enter = min(toLow, toHigh);
    float3 leave = max(toLow, toHigh);
    float depth = max(enter.x, max(enter.y, enter.z));
    if (depth > min(leave.x, min(leave.y, leave.z)) || depth < values.eye.w || depth > values.rayBase.w)
    {
        return float4(0.0);
    }
    if (depth == enter.x)
    {
        return ray.x < 0.0 ? float4(1.0, 0.0, 0.0, 1.0) : float4(0.25, 0.0, 0.0, 1.0);
    }
    if (depth == enter.y)
    {
        return ray.y < 0.0 ? float4(0.0, 1.0, 0.0, 1.0) : float4(0.0, 0.25, 0.0, 1.0);
    }
    return ray.z < 0.0 ? float4(0.0, 0.0, 1.0, 1.0) : float4(0.0, 0.0, 0.25, 1.0);
}

[shader("compute")]
[numthreads(8, 8, 1)]
void drawBox(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float2 center = gripImagePixel(tile, tid.xy);
    float4 sum = boxColor(center + float2(-0.125, -0.375));
    sum += boxColor(center + float2(0.375, -0.125));
    sum += boxColor(center + float2(-0.375, 0.125));
    sum += boxColor(center + float2(0.125, 0.375));
    destination[tid.xy] = sum / 4.0;
}
