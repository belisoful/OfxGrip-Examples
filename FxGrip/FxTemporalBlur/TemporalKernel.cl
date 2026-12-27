// TemporalKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of TemporalKernel.slang.

float reaches(float2 coordinate)
{
    return all(coordinate >= (float2)(0.0f)) && all(coordinate <= (float2)(1.0f)) ? 1.0f : 0.0f;
}

/// Adds a further frame, which counts by the alpha still open.
float4 add(float4 result, float4 further)
{
    return result + (float4)(further.xyz * (1.0f - result.w), further.w);
}

GRIP_KERNEL(addFrames)
{
    const int2 texel = gripTexel();
    const float2 imagePixel = gripImagePixel(texel);
    float4 result = gripSample(source, imagePixel) * reaches(gripTexCoord(source, imagePixel)) / 3.0f;
    result = add(result, gripSample(nextFrame, imagePixel) * reaches(gripTexCoord(nextFrame, imagePixel)) / 3.0f);
    result = add(result, gripSample(previousFrame, imagePixel) * reaches(gripTexCoord(previousFrame, imagePixel)) / 3.0f);
    gripWrite(destination, texel, result);
}
