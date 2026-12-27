// OverlayKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of OverlayKernel.slang.

float reaches(float2 coordinate)
{
    // The small offset keeps rounding from deciding on which side of an edge a pixel is.
    const float2 edge = coordinate + 1.0e-6f;
    return all(edge >= (float2)(0.0f)) && all(edge < (float2)(1.0f)) ? 1.0f : 0.0f;
}

GRIP_KERNEL(overlay)
{
    const int2 texel = gripTexel();
    const float2 imagePixel = gripImagePixel(texel);
    const float4 under = gripSample(source, imagePixel) * reaches(gripTexCoord(source, imagePixel));
    const float4 over = gripSample(picture, imagePixel) * reaches(gripTexCoord(picture, imagePixel));
    gripWrite(destination, texel, over + under * (1.0f - over.w));
}
