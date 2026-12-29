// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The OpenCL C of ProcAmpKernel.slang.
GRIP_KERNEL(procAmp)
{
	const int2 texel = gripTexel();
	const float4 color = gripSample(source, gripImagePixel(texel));
	const float3 rgb = 1.0f - clamp(color.xyz, 0.0f, 1.0f);
	// The brightness and color differences of Rec. 601.
	float luma = dot(rgb, (float3)(0.299f, 0.587f, 0.114f));
	const float u = (rgb.z - luma) / 1.772f;
	const float v = (rgb.x - luma) / 1.402f;
	luma = luma * grip.values.contrast + grip.values.brightness;
	const float2 chroma = (float2)(u * grip.values.hueCosine - v * grip.values.hueSine, v * grip.values.hueCosine + u * grip.values.hueSine);
	gripWrite(destination, texel, (float4)(luma + 1.402f * chroma.y, luma - 0.344136f * chroma.x - 0.714136f * chroma.y, luma + 1.772f * chroma.x, color.w));
}
