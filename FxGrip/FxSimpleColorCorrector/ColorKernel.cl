// ColorKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of ColorKernel.slang.
GRIP_KERNEL(colorize)
{
    const int2 texel = gripTexel();
    gripWrite(destination, texel, gripSample(source, gripImagePixel(texel)) * grip.values.color);
}
