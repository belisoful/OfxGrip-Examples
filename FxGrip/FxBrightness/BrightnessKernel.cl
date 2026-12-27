// BrightnessKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of BrightnessKernel.slang.
GRIP_KERNEL(brighten)
{
    const int2 texel = gripTexel();
    float4 color = gripSample(source, gripImagePixel(texel));
    color.xyz *= grip.values.brightness;
    gripWrite(destination, texel, color);
}
