// EqualizeKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of EqualizeKernel.slang.

GRIP_KERNEL(equalize)
{
    const int2 texel = gripTexel();
    const float4 color = gripSample(source, gripImagePixel(texel));
    gripWrite(destination, texel, (float4)(color.xyz + dot(grip.values.weights, color.xyz) * (grip.values.gain - 1.0f), color.w));
}
