// ScaleKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of ScaleKernel.slang.
GRIP_KERNEL(scale)
{
    const int2 texel = gripTexel();
    gripWrite(destination, texel, gripSample(source, gripImagePixel(texel)) * grip.values.factors);
}
