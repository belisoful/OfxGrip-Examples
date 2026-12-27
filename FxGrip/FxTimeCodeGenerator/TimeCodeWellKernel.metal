#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 54 "TimeCodeWellKernel.slang"
bool reaches_0(float2 coordinate_0)
{

#line 54
    bool _S1;

    if(all(coordinate_0 >= (float2(0.0f) )))
    {

#line 56
        _S1 = all(coordinate_0 < (float2(1.0f) ));

#line 56
    }
    else
    {

#line 56
        _S1 = false;

#line 56
    }

#line 56
    return _S1;
}


#line 30 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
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


#line 35 "TimeCodeWellKernel.slang"
struct TimeCodeValues_0
{
    float4 backgroundColor_0;
    float2 sourceLow_0;
    float2 sourceHigh_0;
    float2 wellLow_0;
    float2 wellHigh_0;
    int showsWell_0;
};



struct KernelContext_0
{
    GripTile_0 constant* tile_0;
    texture2d<float, access::sample> text_0;
    sampler bilinear_0;
    TimeCodeValues_0 constant* values_0;
    texture2d<float, access::read_write> destination_0;
    texture2d<float, access::sample> well_0;
    texture2d<float, access::sample> source_0;
};


float4 pictureAt_0(texture2d<float, access::sample> picture_0, float2 coordinate_1, KernelContext_0 thread* kernelContext_0)
{

#line 59
    float4 _S2;

    if(reaches_0(coordinate_1))
    {

#line 61
        _S2 = ((picture_0).sample((kernelContext_0->bilinear_0), (coordinate_1), level((0.0f))));

#line 61
    }
    else
    {

#line 61
        _S2 = float4(0.0f) ;

#line 61
    }

#line 61
    return _S2;
}


#line 2839 "core.meta.slang"
uint2 gripTileSize_0(KernelContext_0 thread* kernelContext_1)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return uint2(uint(kernelContext_1->tile_0->destinationBounds_0.z - kernelContext_1->tile_0->destinationBounds_0.x), uint(kernelContext_1->tile_0->destinationBounds_0.w - kernelContext_1->tile_0->destinationBounds_0.y));
}


#line 57
bool gripInsideTile_0(uint2 _S3, KernelContext_0 thread* kernelContext_2)
{

#line 57
    uint2 _S4 = gripTileSize_0(kernelContext_2);

#line 57
    bool _S5;

#line 65
    if((_S3.x) < (_S4.x))
    {

#line 65
        _S5 = (_S3.y) < (_S4.y);

#line 65
    }
    else
    {

#line 65
        _S5 = false;

#line 65
    }

#line 65
    return _S5;
}


#line 65
float2 gripImagePixel_0(uint2 _S6, KernelContext_0 thread* kernelContext_3)
{

#line 65
    float4 d_0 = kernelContext_3->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_3->tile_0->reserved_0) & 1U) != 0U)
    {
        return float2(d_0.x + float(_S6.x) + 0.5f, d_0.y + float(_S6.y) + 0.5f);
    }
    return float2(d_0.x + float(_S6.x) + 0.5f, d_0.w - float(_S6.y) - 0.5f);
}


#line 77
float2 gripTexCoord_0(uint _S7, float2 _S8, KernelContext_0 thread* kernelContext_4)
{

#line 92
    if(_S7 >= 16U)
    {
        return float2(0.0f) ;
    }

    return float2(dot(kernelContext_4->tile_0->textures_0[_S7].u_0.xy, _S8) + kernelContext_4->tile_0->textures_0[_S7].u_0.z, dot(kernelContext_4->tile_0->textures_0[_S7].v_0.xy, _S8) + kernelContext_4->tile_0->textures_0[_S7].v_0.z);
}


#line 66 "TimeCodeWellKernel.slang"
[[kernel]] void timeCode(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(1)]], texture2d<float, access::sample> text_1 [[texture(1)]], sampler bilinear_1 [[sampler(0)]], TimeCodeValues_0 constant* values_1 [[buffer(0)]], texture2d<float, access::read_write> destination_1 [[texture(3)]], texture2d<float, access::sample> well_1 [[texture(2)]], texture2d<float, access::sample> source_1 [[texture(0)]])
{

#line 66
    thread KernelContext_0 kernelContext_5;

#line 66
    (&kernelContext_5)->tile_0 = tile_1;

#line 66
    (&kernelContext_5)->text_0 = text_1;

#line 66
    (&kernelContext_5)->bilinear_0 = bilinear_1;

#line 66
    (&kernelContext_5)->values_0 = values_1;

#line 66
    (&kernelContext_5)->destination_0 = destination_1;

#line 66
    (&kernelContext_5)->well_0 = well_1;

#line 66
    (&kernelContext_5)->source_0 = source_1;

    uint2 _S9 = tid_0.xy;

#line 68
    bool _S10 = gripInsideTile_0(_S9, &kernelContext_5);

#line 68
    if(!_S10)
    {
        return;
    }

#line 70
    float2 _S11 = gripImagePixel_0(_S9, &kernelContext_5);

#line 70
    float2 _S12 = gripTexCoord_0(1U, _S11, &kernelContext_5);



    if(reaches_0(_S12))
    {
        float4 letters_0 = (((&kernelContext_5)->text_0).sample(((&kernelContext_5)->bilinear_0), (_S12), level((0.0f))));

        (&kernelContext_5)->destination_0.write(letters_0 + float4((&kernelContext_5)->values_0->backgroundColor_0.xyz * float3((&kernelContext_5)->values_0->backgroundColor_0.w) , (&kernelContext_5)->values_0->backgroundColor_0.w) * float4((1.0f - letters_0.w)) ,_S9);
        return;
    }
    if(((&kernelContext_5)->values_0->showsWell_0) != int(0))
    {

#line 81
        float2 _S13 = gripTexCoord_0(2U, (&kernelContext_5)->values_0->wellLow_0 + (_S11 - (&kernelContext_5)->values_0->sourceLow_0) / ((&kernelContext_5)->values_0->sourceHigh_0 - (&kernelContext_5)->values_0->sourceLow_0) * ((&kernelContext_5)->values_0->wellHigh_0 - (&kernelContext_5)->values_0->wellLow_0), &kernelContext_5);

#line 81
        float4 _S14 = pictureAt_0((&kernelContext_5)->well_0, _S13, &kernelContext_5);

#line 86
        (&kernelContext_5)->destination_0.write(_S14,_S9);
        return;
    }

#line 87
    float2 _S15 = gripTexCoord_0(0U, _S11, &kernelContext_5);

#line 87
    float4 _S16 = pictureAt_0((&kernelContext_5)->source_0, _S15, &kernelContext_5);

    (&kernelContext_5)->destination_0.write(_S16,_S9);
    return;
}

