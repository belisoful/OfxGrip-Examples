// FramesKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of FramesKernel.slang.
GRIP_KERNEL(blendFrames)
{
    const int2 texel = gripTexel();
    const float2 imagePixel = gripImagePixel(texel);
    const float blend = grip.values.blend;
    const float4 under = gripSample(before, imagePixel) * (1.0f - blend) * blend + gripSample(source, imagePixel) * (1.0f - blend);
    gripWrite(destination, texel, under * blend + gripSample(after, imagePixel) * (1.0f - blend));
}
