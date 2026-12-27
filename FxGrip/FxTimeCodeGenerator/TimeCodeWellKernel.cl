// TimeCodeWellKernel.cl
// Copyright © 2026 Belisoful. MIT License.
//
// The OpenCL C of TimeCodeWellKernel.slang.

bool reaches(float2 coordinate)
{
    return all(coordinate >= (float2)(0.0f)) && all(coordinate < (float2)(1.0f));
}

GRIP_KERNEL(timeCode)
{
    const int2 texel = gripTexel();
    const float2 pixel = gripImagePixel(texel);
    float4 color = (float4)(0.0f);
    if (reaches(gripTexCoord(text, pixel)))
    {
        const float4 letters = gripSample(text, pixel);
        const float4 background = grip.values.backgroundColor;
        color = letters + (float4)(background.xyz * background.w, background.w) * (1.0f - letters.w);
    }
    else if (grip.values.showsWell != 0)
    {
        const float2 along = (pixel - grip.values.sourceLow) / (grip.values.sourceHigh - grip.values.sourceLow);
        const float2 from = grip.values.wellLow + along * (grip.values.wellHigh - grip.values.wellLow);
        color = reaches(gripTexCoord(well, from)) ? gripSample(well, from) : (float4)(0.0f);
    }
    else if (reaches(gripTexCoord(source, pixel)))
    {
        color = gripSample(source, pixel);
    }
    gripWrite(destination, texel, color);
}
