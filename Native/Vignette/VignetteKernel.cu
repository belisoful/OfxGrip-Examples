#include "slang-cuda-prelude.h"


#line 21 "VignetteKernel.slang"
struct VignetteValues_0
{
    float amount_0;
    float radius_0;
    float softness_0;
};


#line 30 "../../.worktrees/ofxgrip-5b/kernels/GripKernel.slang"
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


#line 43 "VignetteKernel.slang"
struct GlobalParams_0
{
    VignetteValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 43
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 9341 "hlsl.meta.slang"
static __device__ float clamp_0(float x_0, float minBound_0, float maxBound_0)
{

#line 9353
    return (F32_min(((F32_max((x_0), (minBound_0)))), (maxBound_0)));
}


#line 14946
static __device__ float saturate_0(float x_1)
{

#line 14954
    return clamp_0(x_1, 0.0f, 1.0f);
}


#line 15362
static __device__ float smoothstep_0(float min_0, float max_0, float x_2)
{

#line 15374
    float _S1 = saturate_0((x_2 - min_0) / (max_0 - min_0));
    return _S1 * _S1 * (3.0f - (_S1 + _S1));
}


#line 10374
static __device__ float dot_0(float2  x_3, float2  y_0)
{

#line 10401
    return x_3.x * y_0.x + x_3.y * y_0.y;
}


#line 12651
static __device__ float length_0(float2  x_4)
{

#line 12663
    return (F32_sqrt((dot_0(x_4, x_4))));
}


#line 13204
static __device__ float2  max_1(float2  x_5, float2  y_1)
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
        *_slang_vector_get_element_ptr(&result_0, i_0) = (F32_max((_slang_vector_get_element(x_5, i_0)), (_slang_vector_get_element(y_1, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 3785
static __device__ GripTileMap_0 slang_ldg_0(GripTileMap_0 * ptr_0)
{

#line 3785
    float4  _S2 = __ldg(&ptr_0->u_0);

#line 3785
    float4  _S3 = __ldg(&ptr_0->v_0);

#line 3785
    GripTileMap_0 _S4 = { _S2, _S3 };

#line 3785
    return _S4;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S5 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../.worktrees/ofxgrip-5b/kernels/GripKernel.slang"
    return make_uint2 (uint(_S5.z - _S5.x), uint(_S5.w - _S5.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S6)
{

#line 57
    uint2  _S7 = gripTileSize_0();

#line 57
    bool _S8;

#line 65
    if((_S6.x) < (_S7.x))
    {

#line 65
        _S8 = (_S6.y) < (_S7.y);

#line 65
    }
    else
    {

#line 65
        _S8 = false;

#line 65
    }

#line 65
    return _S8;
}


#line 65
static __device__ float2  gripImagePixel_0(uint2  _S9)
{

#line 65
    float4  _S10 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S11 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S11 & 1U) != 0U)
    {
        return make_float2 (_S10.x + float(_S9.x) + 0.5f, _S10.y + float(_S9.y) + 0.5f);
    }
    return make_float2 (_S10.x + float(_S9.x) + 0.5f, _S10.w - float(_S9.y) - 0.5f);
}


#line 484 "core"
static __device__ float2  gripTexCoord_0(uint _S12, float2  _S13)
{

#line 92 "../../.worktrees/ofxgrip-5b/kernels/GripKernel.slang"
    if(_S12 >= 16U)
    {
        return make_float2 (0.0f);
    }

#line 94
    GripTileMap_0 _S14 = slang_ldg_0(&globalParams_0->tile_0->textures_0[_S12]);

#line 94
    float4  _S15 = _S14.u_0;

#line 94
    float4  _S16 = _S14.v_0;


    return make_float2 (dot_0(float2 {_S15.x, _S15.y}, _S13) + _S14.u_0.z, dot_0(float2 {_S16.x, _S16.y}, _S13) + _S14.v_0.z);
}


#line 97
static __device__ float2  gripImageCoord_0(float2  _S17)
{

#line 97
    float4  _S18 = __ldg(&globalParams_0->tile_0->imageBounds_0);

#line 85
    float2  _S19 = float2 {_S18.x, _S18.y};

#line 85
    return (_S17 - _S19) / max_1(float2 {_S18.z, _S18.w} - _S19, make_float2 (1.0f));
}


#line 36 "VignetteKernel.slang"
extern "C" __global__ void vignette()
{

#line 36
    uint3  _S20 = blockIdx * blockDim + threadIdx;

    uint2  _S21 = uint2 {_S20.x, _S20.y};

#line 38
    bool _S22 = gripInsideTile_0(_S21);

#line 38
    if(!_S22)
    {
        return;
    }

#line 40
    float2  _S23 = gripImagePixel_0(_S21);

#line 40
    float2  _S24 = gripTexCoord_0(0U, _S23);


    float4  color_0 = (tex2DLod<float4 >((globalParams_0->source_0), ((_S24)).x, ((_S24)).y, ((0.0f))));

#line 43
    float2  _S25 = gripImageCoord_0(_S23);

    float distance_0 = length_0(_S25 * make_float2 (2.0f) - make_float2 (1.0f)) / (F32_sqrt((2.0f)));

#line 45
    float _S26 = __ldg(&globalParams_0->values_0->radius_0);

#line 45
    float _S27 = __ldg(&globalParams_0->values_0->radius_0);

#line 45
    float _S28 = __ldg(&globalParams_0->values_0->softness_0);
    float dark_0 = smoothstep_0(_S26, _S27 + (F32_max((_S28), (0.00009999999747379f))), distance_0);
    float3  _S29 = float3 {color_0.x, color_0.y, color_0.z};

#line 47
    float _S30 = __ldg(&globalParams_0->values_0->amount_0);

#line 47
    surf2Dwrite<float4 >((make_float4 ((_S29 * make_float3 (1.0f - _S30 * dark_0)).x, (_S29 * make_float3 (1.0f - _S30 * dark_0)).y, (_S29 * make_float3 (1.0f - _S30 * dark_0)).z, color_0.w)), (globalParams_0->destination_0), ((_S21)).x * 16, ((_S21)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

