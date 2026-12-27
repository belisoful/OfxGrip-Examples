// CheckerKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Draws a checkerboard in two colors, or in a color and a gradient. The adapter port and the native
// port of FxGradientCheckerboard share it.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        { id: 1, type: "float", name: "Cell Size", key: "checkerSize", default: 80.0, minimum: 1.0, maximum: 1000.0,
          slidermin: 1.0, slidermax: 1000.0, delta: 1.0, pixelUnits: true },
        { id: 2, type: "rgba", name: "Color 1", key: "color1", default: { red: 1.0, green: 0.0, blue: 0.0, alpha: 1.0 } },
        { id: 5, type: "toggle", name: "Use Gradient for Color 2", key: "useGradient", default: false },
        { id: 3, type: "rgba", name: "Color 2", key: "color2", default: { red: 1.0, green: 1.0, blue: 1.0, alpha: 1.0 },
          enabledWhen: "!useGradient" },
        { id: 4, type: "gradient", name: "Gradient", key: "gradient", gradientsamples: 256, enabledWhen: "useGradient" },
        { id: 6, type: "button", name: "Edit Gradient", key: "editGradient", selector: "editGradient", enabledWhen: "useGradient" },
    ],
}
*/

struct CheckerValues
{
    float checkerSize;
    float4 color1;
    float4 color2;
    int useGradient;
};

ConstantBuffer<CheckerValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> gradient;
RWTexture2D<float4> destination;
SamplerState bilinear;

[shader("compute")]
[numthreads(8, 8, 1)]
void checker(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float2 imagePixel = gripImagePixel(tile, tid.xy);
    int2 cell = int2(floor((imagePixel - tile.imageBounds.xy) / values.checkerSize));
    float4 color = values.color1;
    if (((cell.x + cell.y) & 1) != 0)
    {
        color = values.useGradient != 0 ? gradient.SampleLevel(bilinear, float2(gripImageCoord(tile, imagePixel).x, 0.5), 0) : values.color2;
    }
    destination[tid.xy] = float4(color.rgb * color.a, color.a);
}
