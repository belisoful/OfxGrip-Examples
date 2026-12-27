#include "slang-cuda-prelude.h"


#line 29 "GradeKernel.slang"
struct GradeValues_0
{
    float4  blackIn_0;
    float4  whiteIn_0;
    float4  gamma_0;
    float4  blackOut_0;
    float4  whiteOut_0;
    float4  sharedIn_0;
    float4  sharedOut_0;
};


#line 30 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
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


#line 68 "GradeKernel.slang"
struct GlobalParams_0
{
    GradeValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUtexObject curves_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 68
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 13461 "hlsl.meta.slang"
static __device__ float4  min_0(float4  x_0, float4  y_0)
{

#line 7575
    float4  result_0;

#line 7575
    int i_0 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_0 < int(4))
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
static __device__ float4  max_0(float4  x_1, float4  y_1)
{

#line 7575
    float4  result_1;

#line 7575
    int i_1 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_1 < int(4))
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
static __device__ float4  clamp_0(float4  x_2, float4  minBound_0, float4  maxBound_0)
{

#line 9372
    return min_0(max_0(x_2, minBound_0), maxBound_0);
}


#line 12709
static __device__ float4  lerp_0(float4  x_3, float4  y_2, float4  s_0)
{

#line 12721
    return x_3 + (y_2 - x_3) * s_0;
}


#line 14317
static __device__ float4  pow_0(float4  x_4, float4  y_3)
{

#line 7575
    float4  result_2;

#line 7575
    int i_2 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_2 < int(4))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        *_slang_vector_get_element_ptr(&result_2, i_2) = (F32_pow((_slang_vector_get_element(x_4, i_2)), (_slang_vector_get_element(y_3, i_2))));

#line 7575
        i_2 = i_2 + int(1);

#line 7575
    }

#line 7575
    return result_2;
}


#line 14961
static __device__ float4  saturate_0(float4  x_5)
{

#line 14969
    return clamp_0(x_5, make_float4 (0.0f), make_float4 (1.0f));
}


#line 10374
static __device__ float dot_0(float2  x_6, float2  y_4)
{

#line 10401
    return x_6.x * y_4.x + x_6.y * y_4.y;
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


#line 53 "GradeKernel.slang"
static __device__ float4  mapLevels_0(float4  x_7, float4  blackIn_1, float4  whiteIn_1, float4  gamma_1, float4  blackOut_1, float4  whiteOut_1)
{
    float4  _S4 = make_float4 (0.00009999999747379f);
    return lerp_0(blackOut_1, whiteOut_1, pow_0(saturate_0((x_7 - blackIn_1) / max_0(whiteIn_1 - blackIn_1, _S4)), make_float4 (1.0f) / max_0(gamma_1, _S4)));
}


#line 47
static __device__ float curve_0(int row_0, float x_8)
{

    float2  _S5 = make_float2 (x_8, (float(row_0) + 0.5f) / 4.0f);

#line 50
    return (tex2DLod<float4 >((globalParams_0->curves_0), ((_S5)).x, ((_S5)).y, ((0.0f)))).x;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S6 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    return make_uint2 (uint(_S6.z - _S6.x), uint(_S6.w - _S6.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S7)
{

#line 57
    uint2  _S8 = gripTileSize_0();

#line 57
    bool _S9;

#line 65
    if((_S7.x) < (_S8.x))
    {

#line 65
        _S9 = (_S7.y) < (_S8.y);

#line 65
    }
    else
    {

#line 65
        _S9 = false;

#line 65
    }

#line 65
    return _S9;
}


#line 65
static __device__ float2  gripImagePixel_0(uint2  _S10)
{

#line 65
    float4  _S11 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S12 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S12 & 1U) != 0U)
    {
        return make_float2 (_S11.x + float(_S10.x) + 0.5f, _S11.y + float(_S10.y) + 0.5f);
    }
    return make_float2 (_S11.x + float(_S10.x) + 0.5f, _S11.w - float(_S10.y) - 0.5f);
}


#line 77
static __device__ float2  gripTexCoord_0(uint _S13, float2  _S14)
{

#line 92
    if(_S13 >= 16U)
    {
        return make_float2 (0.0f);
    }

#line 94
    GripTileMap_0 _S15 = slang_ldg_0(&globalParams_0->tile_0->textures_0[_S13]);

#line 94
    float4  _S16 = _S15.u_0;

#line 94
    float4  _S17 = _S15.v_0;


    return make_float2 (dot_0(float2 {_S16.x, _S16.y}, _S14) + _S15.u_0.z, dot_0(float2 {_S17.x, _S17.y}, _S14) + _S15.v_0.z);
}


#line 61 "GradeKernel.slang"
extern "C" __global__ void grade()
{

#line 61
    uint3  _S18 = blockIdx * blockDim + threadIdx;

    uint2  _S19 = uint2 {_S18.x, _S18.y};

#line 63
    bool _S20 = gripInsideTile_0(_S19);

#line 63
    if(!_S20)
    {
        return;
    }

#line 65
    float2  _S21 = gripImagePixel_0(_S19);

#line 65
    float2  _S22 = gripTexCoord_0(0U, _S21);


    float4  _S23 = (tex2DLod<float4 >((globalParams_0->source_0), ((_S22)).x, ((_S22)).y, ((0.0f))));

#line 68
    float4  color_0 = _S23;

#line 68
    float4  _S24 = __ldg(&globalParams_0->values_0->blackIn_0);

#line 68
    float4  _S25 = __ldg(&globalParams_0->values_0->whiteIn_0);

#line 68
    float4  _S26 = __ldg(&globalParams_0->values_0->gamma_0);

#line 68
    float4  _S27 = __ldg(&globalParams_0->values_0->blackOut_0);

#line 68
    float4  _S28 = __ldg(&globalParams_0->values_0->whiteOut_0);
    float4  own_0 = mapLevels_0(_S23, _S24, _S25, _S26, _S27, _S28);

#line 69
    float4  _S29 = __ldg(&globalParams_0->values_0->sharedIn_0);
    float4  _S30 = float4 {_S29.x, _S29.x, _S29.x, _S29.x};

#line 70
    float4  _S31 = __ldg(&globalParams_0->values_0->sharedIn_0);

#line 70
    float4  _S32 = float4 {_S31.y, _S31.y, _S31.y, _S31.y};

#line 70
    float4  _S33 = __ldg(&globalParams_0->values_0->sharedIn_0);

#line 70
    float4  _S34 = float4 {_S33.z, _S33.z, _S33.z, _S33.z};

#line 70
    float4  _S35 = __ldg(&globalParams_0->values_0->sharedOut_0);

#line 70
    float4  _S36 = float4 {_S35.x, _S35.x, _S35.x, _S35.x};

#line 70
    float4  _S37 = __ldg(&globalParams_0->values_0->sharedOut_0);

#line 70
    float4  level_0 = mapLevels_0(own_0, _S30, _S32, _S34, _S36, float4 {_S37.y, _S37.y, _S37.y, _S37.y});
    *&((&color_0)->x) = curve_0(int(1), curve_0(int(0), level_0.x));
    *&((&color_0)->y) = curve_0(int(2), curve_0(int(0), level_0.y));
    *&((&color_0)->z) = curve_0(int(3), curve_0(int(0), level_0.z));
    *&((&color_0)->w) = own_0.w;
    surf2Dwrite<float4 >((color_0), (globalParams_0->destination_0), ((_S19)).x * 16, ((_S19)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

