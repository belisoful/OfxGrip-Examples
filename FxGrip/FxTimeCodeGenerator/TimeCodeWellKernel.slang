// TimeCodeWellKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Draws a time code over the picture of an image well, or over the source while the well is empty.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "gamma", primaries: "host" },
    parameters: [
        { id: 1, type: "font", name: "Font", key: "font", default: "Menlo" },
        { id: 2, type: "rgba", name: "Font Color", key: "fontColor",
          default: { red: 1.0, green: 1.0, blue: 1.0, alpha: 1.0 } },
        { id: 5, type: "rgba", name: "Background Color", key: "backgroundColor",
          default: { red: 0.0, green: 0.0, blue: 0.0, alpha: 1.0 } },
        { id: 3, type: "float", name: "Font Size", key: "fontSize",
          default: 100.0, minimum: 8.0, maximum: 256.0, slidermin: 8.0, slidermax: 256.0, delta: 1.0 },
        { id: 4, type: "point", name: "Location", key: "location", x: 0.5, y: 0.33333333333333333 },
        { id: 7, type: "imageref", name: "Image Well", key: "well" },
    ],
    values: [
        { key: "text", type: "imageref" },
        { key: "showsWell", type: "toggle" },
        { key: "sourceLow", type: "point", pixelUnits: true },
        { key: "sourceHigh", type: "point", pixelUnits: true },
        { key: "wellLow", type: "point", pixelUnits: true },
        { key: "wellHigh", type: "point", pixelUnits: true },
    ],
    placements: [
        { image: "text", position: "location" },
    ],
}
*/

struct TimeCodeValues
{
    float4 backgroundColor;
    float2 sourceLow;
    float2 sourceHigh;
    float2 wellLow;
    float2 wellHigh;
    int showsWell;
};

ConstantBuffer<TimeCodeValues> values;
ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
Texture2D<float4> text;
Texture2D<float4> well;
RWTexture2D<float4> destination;
SamplerState bilinear;

/// True where a texture has a pixel. A texture without an image has none.
bool reaches(float2 coordinate)
{
    return all(coordinate >= float2(0.0)) && all(coordinate < float2(1.0));
}

float4 pictureAt(Texture2D<float4> picture, float2 coordinate)
{
    return reaches(coordinate) ? picture.SampleLevel(bilinear, coordinate, 0) : float4(0.0);
}

[shader("compute")]
[numthreads(8, 8, 1)]
void timeCode(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float2 pixel = gripImagePixel(tile, tid.xy);
    float2 textCoord = gripTexCoord(tile, 1, pixel);
    if (reaches(textCoord))
    {
        float4 letters = text.SampleLevel(bilinear, textCoord, 0);
        float4 background = float4(values.backgroundColor.rgb * values.backgroundColor.a, values.backgroundColor.a);
        destination[tid.xy] = letters + background * (1.0 - letters.a);
        return;
    }
    if (values.showsWell != 0)
    {
        // The image well's picture takes the size of the source.
        float2 along = (pixel - values.sourceLow) / (values.sourceHigh - values.sourceLow);
        float2 from = values.wellLow + along * (values.wellHigh - values.wellLow);
        destination[tid.xy] = pictureAt(well, gripTexCoord(tile, 2, from));
        return;
    }
    destination[tid.xy] = pictureAt(source, gripTexCoord(tile, 0, pixel));
}
