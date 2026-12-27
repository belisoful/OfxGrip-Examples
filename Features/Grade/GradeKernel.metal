#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 53 "GradeKernel.slang"
float4 mapLevels_0(float4 x_0, float4 blackIn_0, float4 whiteIn_0, float4 gamma_0, float4 blackOut_0, float4 whiteOut_0)
{
    float4 _S1 = float4(0.00009999999747379f) ;
    return mix(blackOut_0, whiteOut_0, pow(saturate((x_0 - blackIn_0) / max(whiteIn_0 - blackIn_0, _S1)), float4(1.0f)  / max(gamma_0, _S1)));
}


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


#line 29 "GradeKernel.slang"
struct GradeValues_0
{
    float4 blackIn_1;
    float4 whiteIn_1;
    float4 gamma_1;
    float4 blackOut_1;
    float4 whiteOut_1;
    float4 sharedIn_0;
    float4 sharedOut_0;
};


#line 5423 "hlsl.meta.slang"
struct KernelContext_0
{
    GripTile_0 constant* tile_0;
    texture2d<float, access::sample> source_0;
    sampler bilinear_0;
    GradeValues_0 constant* values_0;
    texture2d<float, access::sample> curves_0;
    texture2d<float, access::read_write> destination_0;
};


#line 47 "GradeKernel.slang"
float curve_0(int row_0, float x_1, KernelContext_0 thread* kernelContext_0)
{

    return ((kernelContext_0->curves_0).sample((kernelContext_0->bilinear_0), (float2(x_1, (float(row_0) + 0.5f) / 4.0f)), level((0.0f)))).x;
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


#line 61 "GradeKernel.slang"
[[kernel]] void grade(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(1)]], texture2d<float, access::sample> source_1 [[texture(0)]], sampler bilinear_1 [[sampler(0)]], GradeValues_0 constant* values_1 [[buffer(0)]], texture2d<float, access::sample> curves_1 [[texture(1)]], texture2d<float, access::read_write> destination_1 [[texture(2)]])
{

#line 61
    thread KernelContext_0 kernelContext_5;

#line 61
    (&kernelContext_5)->tile_0 = tile_1;

#line 61
    (&kernelContext_5)->source_0 = source_1;

#line 61
    (&kernelContext_5)->bilinear_0 = bilinear_1;

#line 61
    (&kernelContext_5)->values_0 = values_1;

#line 61
    (&kernelContext_5)->curves_0 = curves_1;

#line 61
    (&kernelContext_5)->destination_0 = destination_1;

    uint2 _S8 = tid_0.xy;

#line 63
    bool _S9 = gripInsideTile_0(_S8, &kernelContext_5);

#line 63
    if(!_S9)
    {
        return;
    }

#line 65
    float2 _S10 = gripImagePixel_0(_S8, &kernelContext_5);

#line 65
    float2 _S11 = gripTexCoord_0(0U, _S10, &kernelContext_5);


    float4 _S12 = (((&kernelContext_5)->source_0).sample(((&kernelContext_5)->bilinear_0), (_S11), level((0.0f))));

#line 68
    thread float4 color_0 = _S12;
    float4 own_0 = mapLevels_0(_S12, (&kernelContext_5)->values_0->blackIn_1, (&kernelContext_5)->values_0->whiteIn_1, (&kernelContext_5)->values_0->gamma_1, (&kernelContext_5)->values_0->blackOut_1, (&kernelContext_5)->values_0->whiteOut_1);
    float4 level_0 = mapLevels_0(own_0, (&kernelContext_5)->values_0->sharedIn_0.xxxx, (&kernelContext_5)->values_0->sharedIn_0.yyyy, (&kernelContext_5)->values_0->sharedIn_0.zzzz, (&kernelContext_5)->values_0->sharedOut_0.xxxx, (&kernelContext_5)->values_0->sharedOut_0.yyyy);

#line 70
    float _S13 = curve_0(int(0), level_0.x, &kernelContext_5);

#line 70
    float _S14 = curve_0(int(1), _S13, &kernelContext_5);
    color_0.x = _S14;

#line 71
    float _S15 = curve_0(int(0), level_0.y, &kernelContext_5);

#line 71
    float _S16 = curve_0(int(2), _S15, &kernelContext_5);
    color_0.y = _S16;

#line 72
    float _S17 = curve_0(int(0), level_0.z, &kernelContext_5);

#line 72
    float _S18 = curve_0(int(3), _S17, &kernelContext_5);
    color_0.z = _S18;
    color_0.w = own_0.w;
    (&kernelContext_5)->destination_0.write(color_0,_S8);
    return;
}

