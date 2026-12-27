// EqualizeKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Moves the luminance of a frame to a brightness and keeps its color differences. The adapter port
// and the native port of FxBrightnessAnalysis share it.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "gamma", primaries: "host" },
    parameters: [
        { id: 2, type: "float", name: "Desired Brightness", key: "brightness",
          default: 0.5, minimum: 0.0, maximum: 10.0, slidermin: 0.0, slidermax: 10.0, delta: 1.0 },
        { id: 1, type: "button", name: "Start Analysis", selector: "clickStartAnalysis" },
        { id: 4, type: "toggle", name: "Backwards Analysis", default: false },
        { id: 6, type: "toggle", name: "Analyze Image Well", default: false },
        { id: 7, type: "imageref", name: "Image Well" },
    ],
    values: [
        { key: "gain", type: "float" },
        { key: "weights", type: "rgb" },
    ],
}
*/

struct EqualizeValues
{
    float gain;
    float3 weights;
};

ConstantBuffer<EqualizeValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
RWTexture2D<float4> destination;
SamplerState bilinear;

[shader("compute")]
[numthreads(8, 8, 1)]
void equalize(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float4 color = source.SampleLevel(bilinear, gripTexCoord(tile, 0, gripImagePixel(tile, tid.xy)), 0);
    destination[tid.xy] = float4(color.rgb + dot(values.weights, color.rgb) * (values.gain - 1.0), color.a);
}
