// ShapeKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of ShapeKernel.slang.

GRIP_KERNEL(drawShapes)
{
    const int2 texel = gripTexel();
    const float2 imagePixel = gripImagePixel(texel);
    // The shapes can reach past the source.
    const float2 edge = gripTexCoord(source, imagePixel) + 1.0e-6f;
    const float inside = all(edge >= (float2)(0.0f)) && all(edge < (float2)(1.0f)) ? 1.0f : 0.0f;
    const float4 under = gripSample(source, imagePixel) * inside;
    const float cover = max(gripRect(imagePixel, grip.values.lowerLeft, grip.values.upperRight),
                            gripCircle(imagePixel, grip.values.circleCenter, grip.values.circleRadius));
    gripWrite(destination, texel, (float4)(1.0f, 0.5f, 0.0f, 1.0f) * cover + under * (1.0f - cover));
}
