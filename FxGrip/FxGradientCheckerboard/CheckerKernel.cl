// CheckerKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of CheckerKernel.slang.

GRIP_KERNEL(checker)
{
    const int2 texel = gripTexel();
    const float2 imagePixel = gripImagePixel(texel);
    const int2 cell = convert_int2(floor((imagePixel - grip.imageBounds.xy) / grip.values.checkerSize));
    float4 color = grip.values.color1;
    if (((cell.x + cell.y) & 1) != 0) {
        color = grip.values.useGradient != 0 ? gripSampleAt(gradient, (float2)(gripImageCoord(imagePixel).x, 0.5f)) : grip.values.color2;
    }
    gripWrite(destination, texel, (float4)(color.xyz * color.w, color.w));
}
