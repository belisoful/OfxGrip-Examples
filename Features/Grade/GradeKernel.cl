// GradeKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of GradeKernel.slang.
#define curve(row, level) gripSampleAt(curves, (float2)((level), ((float)(row) + 0.5f) / 4.0f)).s0

float4 mapLevels(float4 x, float4 blackIn, float4 whiteIn, float4 gamma, float4 blackOut, float4 whiteOut)
{
    const float4 level = clamp((x - blackIn) / max(whiteIn - blackIn, (float4)(1e-4f)), 0.0f, 1.0f);
    return mix(blackOut, whiteOut, pow(level, 1.0f / max(gamma, (float4)(1e-4f))));
}

GRIP_KERNEL(grade)
{
    const int2 texel = gripTexel();
    float4 color = gripSample(source, gripImagePixel(texel));
    const float4 own = mapLevels(color, grip.values.blackIn, grip.values.whiteIn, grip.values.gamma, grip.values.blackOut, grip.values.whiteOut);
    const float4 mapped = mapLevels(own, grip.values.sharedIn.xxxx, grip.values.sharedIn.yyyy, grip.values.sharedIn.zzzz, grip.values.sharedOut.xxxx, grip.values.sharedOut.yyyy);
    color.x = curve(1, curve(0, mapped.x));
    color.y = curve(2, curve(0, mapped.y));
    color.z = curve(3, curve(0, mapped.z));
    color.w = own.w;
    gripWrite(destination, texel, color);
}
