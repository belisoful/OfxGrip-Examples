// OverlayKernel.slang
// Copyright © 2026 Belisoful. MIT License.
//
// Lays a second image over the first, at a point and a scale. The adapter port and the native port
// of FxPictureInPicture share it.
import GripKernel;

/* FxGripShader
{
    colorSpace: { transfer: "linear", primaries: "host" },
    parameters: [
        { id: 1, type: "imageref", name: "Image", key: "picture" },
        { id: 2, type: "point", name: "Location", key: "location",
          x: 0.3333333333333333, y: 0.6666666666666666 },
        { id: 3, type: "percent", name: "Scale", key: "scale",
          default: 0.25, minimum: 0.0, maximum: 0.6666666666666666,
          slidermin: 0.0, slidermax: 0.6666666666666666, delta: 0.1 },
    ],
    placements: [
        { image: "picture", position: "location", scale: "scale" },
    ],
}
*/

ConstantBuffer<GripTile> tile;
Texture2D<float4> source;
Texture2D<float4> picture;
RWTexture2D<float4> destination;
SamplerState bilinear;

/// An image's color at a coordinate, transparent outside of it.
float4 colorAt(Texture2D<float4> image, float2 coord)
{
    // The small offset keeps rounding from deciding on which side of an edge a pixel is.
    float2 edge = coord + 1.0e-6;
    bool inside = all(edge >= float2(0.0)) && all(edge < float2(1.0));
    return inside ? image.SampleLevel(bilinear, coord, 0) : float4(0.0);
}

[shader("compute")]
[numthreads(8, 8, 1)]
void overlay(uint3 tid : SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, tid.xy))
    {
        return;
    }
    float2 imagePixel = gripImagePixel(tile, tid.xy);
    float4 under = colorAt(source, gripTexCoord(tile, 0, imagePixel));
    float4 over = colorAt(picture, gripTexCoord(tile, 1, imagePixel));
    destination[tid.xy] = over + under * (1.0 - over.a);
}
