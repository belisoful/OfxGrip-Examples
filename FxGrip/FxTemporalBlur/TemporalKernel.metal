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
    texture2d<float, access::sample> nextFrame_0;
    texture2d<float, access::sample> previousFrame_0;
    texture2d<float, access::read_write> destination_0;
};


#line 5423
float2 gripTexCoord_0(uint _S1, float2 _S2, KernelContext_0 thread* kernelContext_0)
{

#line 92 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    if(_S1 >= 16U)
    {
        return float2(0.0f) ;
    }

    return float2(dot(kernelContext_0->tile_0->textures_0[_S1].u_0.xy, _S2) + kernelContext_0->tile_0->textures_0[_S1].u_0.z, dot(kernelContext_0->tile_0->textures_0[_S1].v_0.xy, _S2) + kernelContext_0->tile_0->textures_0[_S1].v_0.z);
}


#line 30 "TemporalKernel.slang"
float4 colorAt_0(texture2d<float, access::sample> frame_0, uint index_0, float2 imagePixel_0, KernelContext_0 thread* kernelContext_1)
{

#line 30
    float2 _S3 = gripTexCoord_0(index_0, imagePixel_0, kernelContext_1);

#line 30
    bool inside_0;


    if(all(_S3 >= (float2(0.0f) )))
    {

#line 33
        inside_0 = all(_S3 <= (float2(1.0f) ));

#line 33
    }
    else
    {

#line 33
        inside_0 = false;

#line 33
    }

#line 33
    float4 _S4;
    if(inside_0)
    {

#line 34
        _S4 = ((frame_0).sample((kernelContext_1->bilinear_0), (_S3), level((0.0f))));

#line 34
    }
    else
    {

#line 34
        _S4 = float4(0.0f) ;

#line 34
    }

#line 34
    return _S4;
}


#line 2839 "core.meta.slang"
uint2 gripTileSize_0(KernelContext_0 thread* kernelContext_2)
{

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    return uint2(uint(kernelContext_2->tile_0->destinationBounds_0.z - kernelContext_2->tile_0->destinationBounds_0.x), uint(kernelContext_2->tile_0->destinationBounds_0.w - kernelContext_2->tile_0->destinationBounds_0.y));
}


#line 57
bool gripInsideTile_0(uint2 _S5, KernelContext_0 thread* kernelContext_3)
{

#line 57
    uint2 _S6 = gripTileSize_0(kernelContext_3);

#line 57
    bool _S7;

#line 65
    if((_S5.x) < (_S6.x))
    {

#line 65
        _S7 = (_S5.y) < (_S6.y);

#line 65
    }
    else
    {

#line 65
        _S7 = false;

#line 65
    }

#line 65
    return _S7;
}


#line 65
float2 gripImagePixel_0(uint2 _S8, KernelContext_0 thread* kernelContext_4)
{

#line 65
    float4 d_0 = kernelContext_4->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_4->tile_0->reserved_0) & 1U) != 0U)
    {
        return float2(d_0.x + float(_S8.x) + 0.5f, d_0.y + float(_S8.y) + 0.5f);
    }
    return float2(d_0.x + float(_S8.x) + 0.5f, d_0.w - float(_S8.y) - 0.5f);
}


#line 39 "TemporalKernel.slang"
[[kernel]] void addFrames(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(0)]], sampler bilinear_1 [[sampler(0)]], texture2d<float, access::sample> source_1 [[texture(0)]], texture2d<float, access::sample> nextFrame_1 [[texture(1)]], texture2d<float, access::sample> previousFrame_1 [[texture(2)]], texture2d<float, access::read_write> destination_1 [[texture(3)]])
{

#line 39
    thread KernelContext_0 kernelContext_5;

#line 39
    (&kernelContext_5)->tile_0 = tile_1;

#line 39
    (&kernelContext_5)->bilinear_0 = bilinear_1;

#line 39
    (&kernelContext_5)->source_0 = source_1;

#line 39
    (&kernelContext_5)->nextFrame_0 = nextFrame_1;

#line 39
    (&kernelContext_5)->previousFrame_0 = previousFrame_1;

#line 39
    (&kernelContext_5)->destination_0 = destination_1;

    uint2 _S9 = tid_0.xy;

#line 41
    bool _S10 = gripInsideTile_0(_S9, &kernelContext_5);

#line 41
    if(!_S10)
    {
        return;
    }

#line 43
    float2 _S11 = gripImagePixel_0(_S9, &kernelContext_5);

#line 43
    float4 _S12 = colorAt_0((&kernelContext_5)->source_0, 0U, _S11, &kernelContext_5);

#line 43
    float4 _S13 = float4(3.0f) ;


    float4 result_0 = _S12 / _S13;

#line 46
    float4 _S14 = colorAt_0((&kernelContext_5)->nextFrame_0, 1U, _S11, &kernelContext_5);

    float4 further_0 = _S14 / _S13;
    float4 result_1 = result_0 + float4(further_0.xyz * float3((1.0f - result_0.w)) , further_0.w);

#line 49
    float4 _S15 = colorAt_0((&kernelContext_5)->previousFrame_0, 2U, _S11, &kernelContext_5);
    float4 further_1 = _S15 / _S13;

    (&kernelContext_5)->destination_0.write(result_1 + float4(further_1.xyz * float3((1.0f - result_1.w)) , further_1.w),_S9);
    return;
}

