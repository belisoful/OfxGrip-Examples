// ShapeKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Draws a rectangle and a circle over the source. The adapter port and the native port of FxShape
// share it.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        { id: 1, type: "point", name: "Lower Left", key: "lowerLeft", x: 0.25, y: 0.25, pixelUnits: true },
        { id: 2, type: "point", name: "Upper Right", key: "upperRight", x: 0.5, y: 0.5, pixelUnits: true },
        { id: 3, type: "point", name: "Circle Center", key: "circleCenter", x: 0.75, y: 0.75, pixelUnits: true },
        { id: 4, type: "float", name: "Circle Radius", key: "circleRadius", default: 50.0, minimum: 0.0, maximum: 4000.0,
          slidermin: 0.0, slidermax: 1000.0, delta: 1.0, pixelUnits: true },
    ],
    drawAreas: [
        { corners: ["lowerLeft", "upperRight"] },
        { center: "circleCenter", radius: "circleRadius" },
    ],
}
*/

struct ShapeValues
{
    float2 lowerLeft;
    float2 upperRight;
    float2 circleCenter;
    float circleRadius;
};

ConstantBuffer<ShapeValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
RWTexture2D<float4> destination;
SamplerState bilinear;

static const float4 kOrange = float4(1.0, 0.5, 0.0, 1.0);

[shader("compute")]
[numthreads(8, 8, 1)]
void drawShapes(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float2 imagePixel = gripImagePixel(tile, tid.xy);
    float2 coord = gripTexCoord(tile, 0, imagePixel);
    // The shapes can reach past the source.
    float2 edge = coord + 1.0e-6;
    bool inside = all(edge >= float2(0.0)) && all(edge < float2(1.0));
    float4 under = inside ? source.SampleLevel(bilinear, coord, 0) : float4(0.0);
    float cover = max(gripRect(imagePixel, values.lowerLeft, values.upperRight),
                      gripCircle(imagePixel, values.circleCenter, values.circleRadius));
    destination[tid.xy] = kOrange * cover + under * (1.0 - cover);
}
