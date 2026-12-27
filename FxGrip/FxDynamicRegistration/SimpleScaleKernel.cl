// SimpleScaleKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of SimpleScaleKernel.slang.

GRIP_KERNEL(draw)
{
    const int2 texel = gripTexel();
    const float2 from = grip.values.center + (gripImagePixel(texel) - grip.values.center) / grip.values.scale;
    const float2 coordinate = gripTexCoord(source, from);
    const bool inside = all(coordinate >= (float2)(0.0f)) && all(coordinate < (float2)(1.0f));
    gripWrite(destination, texel, inside ? gripSample(source, from) : (float4)(0.0f));
}
