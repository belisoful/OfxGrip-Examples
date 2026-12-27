// PresetKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of PresetKernel.slang.

GRIP_KERNEL(draw)
{
    const int2 texel = gripTexel();
    const float4 color = gripSample(source, gripImagePixel(texel));
    gripWrite(destination, texel, (float4)(color.xyz * grip.values.brightness, color.w));
}
