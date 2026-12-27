#include "slang-cuda-prelude.h"


#line 24 "CheckerKernel.slang"
struct CheckerValues_0
{
    float checkerSize_0;
    float4  color1_0;
    float4  color2_0;
    int useGradient_0;
};


#line 30 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
struct GripTileMap_0
{
    float4  u_0;
    float4  v_0;
};


#line 43
struct GripTile_0
{
    float4  destinationBounds_0;
    float2  pixelScale_0;
    uint textureCount_0;
    uint reserved_0;
    FixedArray<GripTileMap_0, 16>  textures_0;
    float4  imageBounds_0;
};


#line 51 "CheckerKernel.slang"
struct GlobalParams_0
{
    CheckerValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject gradient_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 51
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 13204 "hlsl.meta.slang"
static __device__ float2  max_0(float2  x_0, float2  y_0)
{

#line 7575
    float2  result_0;

#line 7575
    int i_0 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_0 < int(2))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        *_slang_vector_get_element_ptr(&result_0, i_0) = (F32_max((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 11426
static __device__ float2  floor_0(float2  x_1)
{

#line 7569
    float2  result_1;

#line 7569
    int i_1 = int(0);

#line 7569
    for(;;)
    {

#line 7569
        if(i_1 < int(2))
        {
        }
        else
        {

#line 7569
            break;
        }

#line 7569
        *_slang_vector_get_element_ptr(&result_1, i_1) = (F32_floor((_slang_vector_get_element(x_1, i_1))));

#line 7569
        i_1 = i_1 + int(1);

#line 7569
    }

#line 7569
    return result_1;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S1 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return make_uint2 (uint(_S1.z - _S1.x), uint(_S1.w - _S1.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S2)
{

#line 57
    uint2  _S3 = gripTileSize_0();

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
static __device__ float2  gripImagePixel_0(uint2  _S5)
{

#line 65
    float4  _S6 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S7 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S7 & 1U) != 0U)
    {
        return make_float2 (_S6.x + float(_S5.x) + 0.5f, _S6.y + float(_S5.y) + 0.5f);
    }
    return make_float2 (_S6.x + float(_S5.x) + 0.5f, _S6.w - float(_S5.y) - 0.5f);
}


#line 484 "core"
static __device__ float2  gripImageCoord_0(float2  _S8)
{

#line 484
    float4  _S9 = __ldg(&globalParams_0->tile_0->imageBounds_0);

#line 85 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    float2  _S10 = float2 {_S9.x, _S9.y};

#line 85
    return (_S8 - _S10) / max_0(float2 {_S9.z, _S9.w} - _S10, make_float2 (1.0f));
}


#line 40 "CheckerKernel.slang"
extern "C" __global__ void checker()
{

#line 40
    uint3  _S11 = blockIdx * blockDim + threadIdx;

    uint2  _S12 = uint2 {_S11.x, _S11.y};

#line 42
    bool _S13 = gripInsideTile_0(_S12);

#line 42
    if(!_S13)
    {
        return;
    }

#line 44
    float2  _S14 = gripImagePixel_0(_S12);

#line 44
    float4  _S15 = __ldg(&globalParams_0->tile_0->imageBounds_0);


    float2  _S16 = _S14 - float2 {_S15.x, _S15.y};

#line 47
    float _S17 = __ldg(&globalParams_0->values_0->checkerSize_0);

#line 47
    float2  _S18 = floor_0(_S16 / make_float2 (_S17));

#line 47
    int2  _S19 = make_int2 ((int)_S18.x, (int)_S18.y);

#line 47
    float4  _S20 = __ldg(&globalParams_0->values_0->color1_0);

#line 47
    float4  color_0;

    if(((_S19.x + _S19.y) & int(1)) != int(0))
    {

#line 49
        int _S21 = __ldg(&globalParams_0->values_0->useGradient_0);

        if(_S21 != int(0))
        {

#line 51
            float2  _S22 = gripImageCoord_0(_S14);

#line 51
            float2  _S23 = make_float2 (_S22.x, 0.5f);

#line 51
            color_0 = (tex2DLod<float4 >((globalParams_0->gradient_0), ((_S23)).x, ((_S23)).y, ((0.0f))));

#line 51
        }
        else
        {

#line 51
            float4  _S24 = __ldg(&globalParams_0->values_0->color2_0);

#line 51
            color_0 = _S24;

#line 51
        }

#line 49
    }
    else
    {

#line 49
        color_0 = _S20;

#line 49
    }

#line 49
    float4  _S25 = color_0;



    float _S26 = color_0.w;

#line 53
    surf2Dwrite<float4 >((make_float4 ((float3 {_S25.x, _S25.y, _S25.z} * make_float3 (_S26)).x, (float3 {_S25.x, _S25.y, _S25.z} * make_float3 (_S26)).y, (float3 {_S25.x, _S25.y, _S25.z} * make_float3 (_S26)).z, _S26)), (globalParams_0->destination_0), ((_S12)).x * 16, ((_S12)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

