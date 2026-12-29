// VignetteKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of VignetteKernel.slang.
GRIP_KERNEL(vignette)
{
    const int2 texel = gripTexel();
    const float2 pixel = gripImagePixel(texel);
    float4 color = gripSample(source, pixel);
    // From 0 at the center to 1 at the corners.
    const float distance = length(gripImageCoord(pixel) * 2.0f - 1.0f) / sqrt(2.0f);
    const float dark = smoothstep(grip.values.radius, grip.values.radius + max(grip.values.softness, 0.0001f), distance);
    color.xyz *= 1.0f - grip.values.amount * dark;
    gripWrite(destination, texel, color);
}
