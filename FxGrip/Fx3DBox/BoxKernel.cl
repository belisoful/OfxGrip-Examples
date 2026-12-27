// BoxKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of BoxKernel.slang.
float4 boxColor(const GripValues values, const float2 coord)
{
    const float2 place = coord * 2.0f - 1.0f;
    float3 ray = values.rayPerX.xyz * place.x + values.rayPerY.xyz * place.y + values.rayBase.xyz;
    ray = select(ray, (float3)(1e-9f), fabs(ray) < 1e-9f);
    const float3 toLow = (values.low.xyz - values.eye.xyz) / ray;
    const float3 toHigh = (values.high.xyz - values.eye.xyz) / ray;
    const float3 enter = fmin(toLow, toHigh);
    const float3 leave = fmax(toLow, toHigh);
    const float depth = fmax(enter.x, fmax(enter.y, enter.z));
    if (depth > fmin(leave.x, fmin(leave.y, leave.z)) || depth < values.eye.w || depth > values.rayBase.w)
    {
        return (float4)(0.0f);
    }
    if (depth == enter.x)
    {
        return ray.x < 0.0f ? (float4)(1.0f, 0.0f, 0.0f, 1.0f) : (float4)(0.25f, 0.0f, 0.0f, 1.0f);
    }
    if (depth == enter.y)
    {
        return ray.y < 0.0f ? (float4)(0.0f, 1.0f, 0.0f, 1.0f) : (float4)(0.0f, 0.25f, 0.0f, 1.0f);
    }
    return ray.z < 0.0f ? (float4)(0.0f, 0.0f, 1.0f, 1.0f) : (float4)(0.0f, 0.0f, 0.25f, 1.0f);
}

GRIP_KERNEL(drawBox)
{
    const int2 texel = gripTexel();
    const float2 center = gripImagePixel(texel);
    float4 sum = boxColor(grip.values, gripImageCoord(center + (float2)(-0.125f, -0.375f)));
    sum += boxColor(grip.values, gripImageCoord(center + (float2)(0.375f, -0.125f)));
    sum += boxColor(grip.values, gripImageCoord(center + (float2)(-0.375f, 0.125f)));
    sum += boxColor(grip.values, gripImageCoord(center + (float2)(0.125f, 0.375f)));
    gripWrite(destination, texel, sum / 4.0f);
}
