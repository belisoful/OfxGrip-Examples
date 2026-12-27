#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 102 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
float gripRect_0(float2 imagePixel_0, float2 corner_0, float2 oppositeCorner_0)
{

#line 102
    float2 _S1 = float2(0.5f) ;



    float2 overlap_0 = max(min(imagePixel_0 + _S1, max(corner_0, oppositeCorner_0)) - max(imagePixel_0 - _S1, min(corner_0, oppositeCorner_0)), float2(0.0f) );
    return overlap_0.x * overlap_0.y;
}



float gripEllipse_0(float2 imagePixel_1, float2 center_0, float2 radii_0)
{
    float2 r_0 = max(radii_0, float2(0.00100000004749745f) );
    float2 unit_0 = (imagePixel_1 - center_0) / r_0;
    float reach_0 = length(unit_0);
    float slope_0 = length(unit_0 / r_0);

#line 117
    float distance_0;
    if(slope_0 > 0.0f)
    {

#line 118
        distance_0 = reach_0 * (reach_0 - 1.0f) / slope_0;

#line 118
    }
    else
    {

#line 118
        distance_0 = - min(r_0.x, r_0.y);

#line 118
    }
    return saturate(0.5f - distance_0) * saturate(2.0f * min(radii_0.x, radii_0.y));
}


float gripCircle_0(float2 imagePixel_2, float2 center_1, float radius_0)
{
    return gripEllipse_0(imagePixel_2, center_1, float2(radius_0) );
}


#line 30
struct GripTileMap_0
{
    float4 u_0;
    float4 v_0;
};


#line 43
struct GripTile_0
{
    float4 destinationBounds_0;
    float2 pixelScale_0;
    uint textureCount_0;
    uint reserved_0;
    array<GripTileMap_0, int(16)> textures_0;
    float4 imageBounds_0;
};


#line 25 "ShapeKernel.slang"
struct ShapeValues_0
{
    float2 lowerLeft_0;
    float2 upperRight_0;
    float2 circleCenter_0;
    float circleRadius_0;
};




struct KernelContext_0
{
    GripTile_0 constant* tile_0;
    texture2d<float, access::sample> source_0;
    sampler bilinear_0;
    ShapeValues_0 constant* values_0;
    texture2d<float, access::read_write> destination_0;
};


#line 2839 "core.meta.slang"
uint2 gripTileSize_0(KernelContext_0 thread* kernelContext_0)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return uint2(uint(kernelContext_0->tile_0->destinationBounds_0.z - kernelContext_0->tile_0->destinationBounds_0.x), uint(kernelContext_0->tile_0->destinationBounds_0.w - kernelContext_0->tile_0->destinationBounds_0.y));
}


#line 57
bool gripInsideTile_0(uint2 _S2, KernelContext_0 thread* kernelContext_1)
{

#line 57
    uint2 _S3 = gripTileSize_0(kernelContext_1);

#line 57
    bool _S4;

#line 65
    if((_S2.x) < (_S3.x))
    {

#line 65
        _S4 = (_S2.y) < (_S3.y);

#line 65
    }
    else
    {

#line 65
        _S4 = false;

#line 65
    }

#line 65
    return _S4;
}


#line 65
float2 gripImagePixel_0(uint2 _S5, KernelContext_0 thread* kernelContext_2)
{

#line 65
    float4 d_0 = kernelContext_2->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_2->tile_0->reserved_0) & 1U) != 0U)
    {
        return float2(d_0.x + float(_S5.x) + 0.5f, d_0.y + float(_S5.y) + 0.5f);
    }
    return float2(d_0.x + float(_S5.x) + 0.5f, d_0.w - float(_S5.y) - 0.5f);
}


#line 77
float2 gripTexCoord_0(uint _S6, float2 _S7, KernelContext_0 thread* kernelContext_3)
{

#line 92
    if(_S6 >= 16U)
    {
        return float2(0.0f) ;
    }

    return float2(dot(kernelContext_3->tile_0->textures_0[_S6].u_0.xy, _S7) + kernelContext_3->tile_0->textures_0[_S6].u_0.z, dot(kernelContext_3->tile_0->textures_0[_S6].v_0.xy, _S7) + kernelContext_3->tile_0->textures_0[_S6].v_0.z);
}


#line 43 "ShapeKernel.slang"
[[kernel]] void drawShapes(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(1)]], texture2d<float, access::sample> source_1 [[texture(0)]], sampler bilinear_1 [[sampler(0)]], ShapeValues_0 constant* values_1 [[buffer(0)]], texture2d<float, access::read_write> destination_1 [[texture(1)]])
{

#line 43
    thread KernelContext_0 kernelContext_4;

#line 43
    (&kernelContext_4)->tile_0 = tile_1;

#line 43
    (&kernelContext_4)->source_0 = source_1;

#line 43
    (&kernelContext_4)->bilinear_0 = bilinear_1;

#line 43
    (&kernelContext_4)->values_0 = values_1;

#line 43
    (&kernelContext_4)->destination_0 = destination_1;

    uint2 _S8 = tid_0.xy;

#line 45
    bool _S9 = gripInsideTile_0(_S8, &kernelContext_4);

#line 45
    if(!_S9)
    {
        return;
    }

#line 47
    float2 _S10 = gripImagePixel_0(_S8, &kernelContext_4);

#line 47
    float2 _S11 = gripTexCoord_0(0U, _S10, &kernelContext_4);

#line 52
    float2 edge_0 = _S11 + float2(9.99999997475242708e-07f) ;

#line 52
    bool inside_0;
    if(all(edge_0 >= (float2(0.0f) )))
    {

#line 53
        inside_0 = all(edge_0 < (float2(1.0f) ));

#line 53
    }
    else
    {

#line 53
        inside_0 = false;

#line 53
    }

#line 53
    float4 under_0;
    if(inside_0)
    {

#line 54
        under_0 = (((&kernelContext_4)->source_0).sample(((&kernelContext_4)->bilinear_0), (_S11), level((0.0f))));

#line 54
    }
    else
    {

#line 54
        under_0 = float4(0.0f) ;

#line 54
    }
    float _S12 = max(gripRect_0(_S10, (&kernelContext_4)->values_0->lowerLeft_0, (&kernelContext_4)->values_0->upperRight_0), gripCircle_0(_S10, (&kernelContext_4)->values_0->circleCenter_0, (&kernelContext_4)->values_0->circleRadius_0));

    (&kernelContext_4)->destination_0.write(float4(1.0f, 0.5f, 0.0f, 1.0f) * float4(_S12)  + under_0 * float4((1.0f - _S12)) ,_S8);
    return;
}

