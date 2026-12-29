#include "slang-cuda-prelude.h"


#line 18 "ProcAmpKernel.slang"
struct ProcAmpValues_0
{
    float brightness_0;
    float contrast_0;
    float hueCosine_0;
    float hueSine_0;
};


#line 30 "../../../../.worktrees/ofxgrip-aegrip/kernels/GripKernel.slang"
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


#line 38 "ProcAmpKernel.slang"
struct GlobalParams_0
{
    ProcAmpValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 38
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 13461 "hlsl.meta.slang"
static __device__ float3  min_0(float3  x_0, float3  y_0)
{

#line 7575
    float3  result_0;

#line 7575
    int i_0 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_0 < int(3))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        *_slang_vector_get_element_ptr(&result_0, i_0) = (F32_min((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 13204
static __device__ float3  max_0(float3  x_1, float3  y_1)
{

#line 7575
    float3  result_1;

#line 7575
    int i_1 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_1 < int(3))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        *_slang_vector_get_element_ptr(&result_1, i_1) = (F32_max((_slang_vector_get_element(x_1, i_1)), (_slang_vector_get_element(y_1, i_1))));

#line 7575
        i_1 = i_1 + int(1);

#line 7575
    }

#line 7575
    return result_1;
}


#line 9360
static __device__ float3  clamp_0(float3  x_2, float3  minBound_0, float3  maxBound_0)
{

#line 9372
    return min_0(max_0(x_2, minBound_0), maxBound_0);
}


#line 10374
static __device__ float dot_0(float3  x_3, float3  y_2)
{

#line 10401
    return x_3.x * y_2.x + x_3.y * y_2.y + x_3.z * y_2.z;
}


#line 14961
static __device__ float3  saturate_0(float3  x_4)
{

#line 14969
    return clamp_0(x_4, make_float3 (0.0f), make_float3 (1.0f));
}


#line 10374
static __device__ float dot_1(float2  x_5, float2  y_3)
{

#line 10401
    return x_5.x * y_3.x + x_5.y * y_3.y;
}


#line 10401
static __device__ GripTileMap_0 slang_ldg_0(GripTileMap_0 * ptr_0)
{

#line 10401
    float4  _S1 = __ldg(&ptr_0->u_0);

#line 10401
    float4  _S2 = __ldg(&ptr_0->v_0);

#line 10401
    GripTileMap_0 _S3 = { _S1, _S2 };

#line 10401
    return _S3;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S4 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../../.worktrees/ofxgrip-aegrip/kernels/GripKernel.slang"
    return make_uint2 (uint(_S4.z - _S4.x), uint(_S4.w - _S4.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S5)
{

#line 57
    uint2  _S6 = gripTileSize_0();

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
static __device__ float2  gripImagePixel_0(uint2  _S8)
{

#line 65
    float4  _S9 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S10 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S10 & 1U) != 0U)
    {
        return make_float2 (_S9.x + float(_S8.x) + 0.5f, _S9.y + float(_S8.y) + 0.5f);
    }
    return make_float2 (_S9.x + float(_S8.x) + 0.5f, _S9.w - float(_S8.y) - 0.5f);
}


#line 77
static __device__ float2  gripTexCoord_0(uint _S11, float2  _S12)
{

#line 92
    if(_S11 >= 16U)
    {
        return make_float2 (0.0f);
    }

#line 94
    GripTileMap_0 _S13 = slang_ldg_0(&globalParams_0->tile_0->textures_0[_S11]);

#line 94
    float4  _S14 = _S13.u_0;

#line 94
    float4  _S15 = _S13.v_0;


    return make_float2 (dot_1(float2 {_S14.x, _S14.y}, _S12) + _S13.u_0.z, dot_1(float2 {_S15.x, _S15.y}, _S12) + _S13.v_0.z);
}


#line 33 "ProcAmpKernel.slang"
extern "C" __global__ void procAmp()
{

#line 33
    uint3  _S16 = blockIdx * blockDim + threadIdx;

    uint2  _S17 = uint2 {_S16.x, _S16.y};

#line 35
    bool _S18 = gripInsideTile_0(_S17);

#line 35
    if(!_S18)
    {

#line 36
        return;
    }

#line 36
    float2  _S19 = gripImagePixel_0(_S17);

#line 36
    float2  _S20 = gripTexCoord_0(0U, _S19);

    float4  color_0 = (tex2DLod<float4 >((globalParams_0->source_0), ((_S20)).x, ((_S20)).y, ((0.0f))));
    float3  rgb_0 = make_float3 (1.0f) - saturate_0(float3 {color_0.x, color_0.y, color_0.z});

    float luma_0 = dot_0(rgb_0, make_float3 (0.29899999499320984f, 0.58700001239776611f, 0.11400000005960464f));
    float u_1 = (rgb_0.z - luma_0) / 1.77199995517730713f;
    float v_1 = (rgb_0.x - luma_0) / 1.40199995040893555f;

#line 43
    float _S21 = __ldg(&globalParams_0->values_0->contrast_0);
    float _S22 = luma_0 * _S21;

#line 44
    float _S23 = __ldg(&globalParams_0->values_0->brightness_0);

#line 44
    float luma_1 = _S22 + _S23;

#line 44
    float _S24 = __ldg(&globalParams_0->values_0->hueCosine_0);
    float _S25 = u_1 * _S24;

#line 45
    float _S26 = __ldg(&globalParams_0->values_0->hueSine_0);

#line 45
    float _S27 = _S25 - v_1 * _S26;

#line 45
    float _S28 = __ldg(&globalParams_0->values_0->hueCosine_0);

#line 45
    float _S29 = v_1 * _S28;

#line 45
    float _S30 = __ldg(&globalParams_0->values_0->hueSine_0);

#line 45
    float _S31 = _S29 + u_1 * _S30;

    surf2Dwrite<float4 >((make_float4 (make_float3 (luma_1 + 1.40199995040893555f * _S31, luma_1 - 0.34413599967956543f * _S27 - 0.71413600444793701f * _S31, luma_1 + 1.77199995517730713f * _S27).x, make_float3 (luma_1 + 1.40199995040893555f * _S31, luma_1 - 0.34413599967956543f * _S27 - 0.71413600444793701f * _S31, luma_1 + 1.77199995517730713f * _S27).y, make_float3 (luma_1 + 1.40199995040893555f * _S31, luma_1 - 0.34413599967956543f * _S27 - 0.71413600444793701f * _S31, luma_1 + 1.77199995517730713f * _S27).z, color_0.w)), (globalParams_0->destination_0), ((_S17)).x * 16, ((_S17)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

