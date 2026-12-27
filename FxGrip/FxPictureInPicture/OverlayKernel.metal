#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 30 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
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


#line 5423 "hlsl.meta.slang"
struct KernelContext_0
{
    GripTile_0 constant* tile_0;
    sampler bilinear_0;
    texture2d<float, access::sample> source_0;
    texture2d<float, access::sample> picture_0;
    texture2d<float, access::read_write> destination_0;
};


#line 32 "OverlayKernel.slang"
float4 colorAt_0(texture2d<float, access::sample> image_0, float2 coord_0, KernelContext_0 thread* kernelContext_0)
{

    float2 edge_0 = coord_0 + float2(9.99999997475242708e-07f) ;

#line 35
    bool inside_0;
    if(all(edge_0 >= (float2(0.0f) )))
    {

#line 36
        inside_0 = all(edge_0 < (float2(1.0f) ));

#line 36
    }
    else
    {

#line 36
        inside_0 = false;

#line 36
    }

#line 36
    float4 _S1;
    if(inside_0)
    {

#line 37
        _S1 = ((image_0).sample((kernelContext_0->bilinear_0), (coord_0), level((0.0f))));

#line 37
    }
    else
    {

#line 37
        _S1 = float4(0.0f) ;

#line 37
    }

#line 37
    return _S1;
}


#line 2839 "core.meta.slang"
uint2 gripTileSize_0(KernelContext_0 thread* kernelContext_1)
{

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    return uint2(uint(kernelContext_1->tile_0->destinationBounds_0.z - kernelContext_1->tile_0->destinationBounds_0.x), uint(kernelContext_1->tile_0->destinationBounds_0.w - kernelContext_1->tile_0->destinationBounds_0.y));
}


#line 57
bool gripInsideTile_0(uint2 _S2, KernelContext_0 thread* kernelContext_2)
{

#line 57
    uint2 _S3 = gripTileSize_0(kernelContext_2);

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
float2 gripImagePixel_0(uint2 _S5, KernelContext_0 thread* kernelContext_3)
{

#line 65
    float4 d_0 = kernelContext_3->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_3->tile_0->reserved_0) & 1U) != 0U)
    {
        return float2(d_0.x + float(_S5.x) + 0.5f, d_0.y + float(_S5.y) + 0.5f);
    }
    return float2(d_0.x + float(_S5.x) + 0.5f, d_0.w - float(_S5.y) - 0.5f);
}


#line 77
float2 gripTexCoord_0(uint _S6, float2 _S7, KernelContext_0 thread* kernelContext_4)
{

#line 92
    if(_S6 >= 16U)
    {
        return float2(0.0f) ;
    }

    return float2(dot(kernelContext_4->tile_0->textures_0[_S6].u_0.xy, _S7) + kernelContext_4->tile_0->textures_0[_S6].u_0.z, dot(kernelContext_4->tile_0->textures_0[_S6].v_0.xy, _S7) + kernelContext_4->tile_0->textures_0[_S6].v_0.z);
}


#line 42 "OverlayKernel.slang"
[[kernel]] void overlay(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(0)]], sampler bilinear_1 [[sampler(0)]], texture2d<float, access::sample> source_1 [[texture(0)]], texture2d<float, access::sample> picture_1 [[texture(1)]], texture2d<float, access::read_write> destination_1 [[texture(2)]])
{

#line 42
    thread KernelContext_0 kernelContext_5;

#line 42
    (&kernelContext_5)->tile_0 = tile_1;

#line 42
    (&kernelContext_5)->bilinear_0 = bilinear_1;

#line 42
    (&kernelContext_5)->source_0 = source_1;

#line 42
    (&kernelContext_5)->picture_0 = picture_1;

#line 42
    (&kernelContext_5)->destination_0 = destination_1;

    uint2 _S8 = tid_0.xy;

#line 44
    bool _S9 = gripInsideTile_0(_S8, &kernelContext_5);

#line 44
    if(!_S9)
    {
        return;
    }

#line 46
    float2 _S10 = gripImagePixel_0(_S8, &kernelContext_5);

#line 46
    float2 _S11 = gripTexCoord_0(0U, _S10, &kernelContext_5);

#line 46
    float4 _S12 = colorAt_0((&kernelContext_5)->source_0, _S11, &kernelContext_5);

#line 46
    float2 _S13 = gripTexCoord_0(1U, _S10, &kernelContext_5);

#line 46
    float4 _S14 = colorAt_0((&kernelContext_5)->picture_0, _S13, &kernelContext_5);

#line 51
    (&kernelContext_5)->destination_0.write(_S14 + _S12 * float4((1.0f - _S14.w)) ,_S8);
    return;
}

