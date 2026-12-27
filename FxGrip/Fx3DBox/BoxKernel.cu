#include "slang-cuda-prelude.h"


#line 28 "BoxKernel.slang"
struct BoxValues_0
{
    float4  eye_0;
    float4  rayPerX_0;
    float4  rayPerY_0;
    float4  rayBase_0;
    float4  low_0;
    float4  high_0;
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


#line 5423 "hlsl.meta.slang"
struct GlobalParams_0
{
    BoxValues_0* values_0;
    GripTile_0* tile_0;
    CUsurfObject destination_0;
};


#line 5423
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 13204
static __device__ float3  max_0(float3  x_0, float3  y_0)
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
        *_slang_vector_get_element_ptr(&result_0, i_0) = (F32_max((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 13461
static __device__ float3  min_0(float3  x_1, float3  y_1)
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
        *_slang_vector_get_element_ptr(&result_1, i_1) = (F32_min((_slang_vector_get_element(x_1, i_1)), (_slang_vector_get_element(y_1, i_1))));

#line 7575
        i_1 = i_1 + int(1);

#line 7575
    }

#line 7575
    return result_1;
}


#line 7674
static __device__ float3  abs_0(float3  x_2)
{

#line 7569
    float3  result_2;

#line 7569
    int i_2 = int(0);

#line 7569
    for(;;)
    {

#line 7569
        if(i_2 < int(3))
        {
        }
        else
        {

#line 7569
            break;
        }

#line 7569
        *_slang_vector_get_element_ptr(&result_2, i_2) = (F32_abs((_slang_vector_get_element(x_2, i_2))));

#line 7569
        i_2 = i_2 + int(1);

#line 7569
    }

#line 7569
    return result_2;
}


#line 13204
static __device__ float2  max_1(float2  x_3, float2  y_2)
{

#line 7575
    float2  result_3;

#line 7575
    int i_3 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_3 < int(2))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        *_slang_vector_get_element_ptr(&result_3, i_3) = (F32_max((_slang_vector_get_element(x_3, i_3)), (_slang_vector_get_element(y_2, i_3))));

#line 7575
        i_3 = i_3 + int(1);

#line 7575
    }

#line 7575
    return result_3;
}


#line 484 "core"
static __device__ float2  gripImageCoord_0(float2  _S1)
{

#line 484
    float4  _S2 = __ldg(&globalParams_0->tile_0->imageBounds_0);

#line 85 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    float2  _S3 = float2 {_S2.x, _S2.y};

#line 85
    return (_S1 - _S3) / max_1(float2 {_S2.z, _S2.w} - _S3, make_float2 (1.0f));
}


#line 42 "BoxKernel.slang"
static __device__ float4  boxColor_0(float2  pixel_0)
{

#line 42
    float2  _S4 = gripImageCoord_0(pixel_0);

    float2  place_0 = _S4 * make_float2 (2.0f) - make_float2 (1.0f);

#line 44
    float4  _S5 = __ldg(&globalParams_0->values_0->rayPerX_0);
    float3  _S6 = float3 {_S5.x, _S5.y, _S5.z} * make_float3 (place_0.x);

#line 45
    float4  _S7 = __ldg(&globalParams_0->values_0->rayPerY_0);

#line 45
    float3  _S8 = _S6 + float3 {_S7.x, _S7.y, _S7.z} * make_float3 (place_0.y);

#line 45
    float4  _S9 = __ldg(&globalParams_0->values_0->rayBase_0);

#line 45
    float3  ray_0 = _S8 + float3 {_S9.x, _S9.y, _S9.z};

    float3  ray_1 = _slang_select((abs_0(ray_0)) < make_float3 (9.99999971718068537e-10f), make_float3 (9.99999971718068537e-10f),ray_0);

#line 47
    float4  _S10 = __ldg(&globalParams_0->values_0->low_0);
    float3  _S11 = float3 {_S10.x, _S10.y, _S10.z};

#line 48
    float4  _S12 = __ldg(&globalParams_0->values_0->eye_0);

#line 48
    float3  toLow_0 = (_S11 - float3 {_S12.x, _S12.y, _S12.z}) / ray_1;

#line 48
    float4  _S13 = __ldg(&globalParams_0->values_0->high_0);
    float3  _S14 = float3 {_S13.x, _S13.y, _S13.z};

#line 49
    float4  _S15 = __ldg(&globalParams_0->values_0->eye_0);

#line 49
    float3  toHigh_0 = (_S14 - float3 {_S15.x, _S15.y, _S15.z}) / ray_1;
    float3  enter_0 = min_0(toLow_0, toHigh_0);
    float3  leave_0 = max_0(toLow_0, toHigh_0);
    float _S16 = enter_0.x;

#line 52
    float _S17 = enter_0.y;

#line 52
    float _S18 = (F32_max((_S16), ((F32_max((_S17), (enter_0.z))))));

#line 52
    bool _S19;
    if(_S18 > (F32_min((leave_0.x), ((F32_min((leave_0.y), (leave_0.z)))))))
    {

#line 53
        _S19 = true;

#line 53
    }
    else
    {

#line 53
        float4  _S20 = __ldg(&globalParams_0->values_0->eye_0);

#line 53
        _S19 = _S18 < (_S20.w);

#line 53
    }

#line 53
    if(_S19)
    {

#line 53
        _S19 = true;

#line 53
    }
    else
    {

#line 53
        float4  _S21 = __ldg(&globalParams_0->values_0->rayBase_0);

#line 53
        _S19 = _S18 > (_S21.w);

#line 53
    }

#line 53
    if(_S19)
    {
        return make_float4 (0.0f);
    }

#line 55
    float4  _S22;

    if(_S18 == _S16)
    {
        if((ray_1.x) < 0.0f)
        {

#line 59
            _S22 = make_float4 (1.0f, 0.0f, 0.0f, 1.0f);

#line 59
        }
        else
        {

#line 59
            _S22 = make_float4 (0.25f, 0.0f, 0.0f, 1.0f);

#line 59
        }

#line 59
        return _S22;
    }
    if(_S18 == _S17)
    {
        if((ray_1.y) < 0.0f)
        {

#line 63
            _S22 = make_float4 (0.0f, 1.0f, 0.0f, 1.0f);

#line 63
        }
        else
        {

#line 63
            _S22 = make_float4 (0.0f, 0.25f, 0.0f, 1.0f);

#line 63
        }

#line 63
        return _S22;
    }
    if((ray_1.z) < 0.0f)
    {

#line 65
        _S22 = make_float4 (0.0f, 0.0f, 1.0f, 1.0f);

#line 65
    }
    else
    {

#line 65
        _S22 = make_float4 (0.0f, 0.0f, 0.25f, 1.0f);

#line 65
    }

#line 65
    return _S22;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S23 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return make_uint2 (uint(_S23.z - _S23.x), uint(_S23.w - _S23.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S24)
{

#line 57
    uint2  _S25 = gripTileSize_0();

#line 57
    bool _S26;

#line 65
    if((_S24.x) < (_S25.x))
    {

#line 65
        _S26 = (_S24.y) < (_S25.y);

#line 65
    }
    else
    {

#line 65
        _S26 = false;

#line 65
    }

#line 65
    return _S26;
}


#line 65
static __device__ float2  gripImagePixel_0(uint2  _S27)
{

#line 65
    float4  _S28 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S29 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S29 & 1U) != 0U)
    {
        return make_float2 (_S28.x + float(_S27.x) + 0.5f, _S28.y + float(_S27.y) + 0.5f);
    }
    return make_float2 (_S28.x + float(_S27.x) + 0.5f, _S28.w - float(_S27.y) - 0.5f);
}


#line 70 "BoxKernel.slang"
extern "C" __global__ void drawBox()
{

#line 70
    uint3  _S30 = blockIdx * blockDim + threadIdx;

    uint2  _S31 = uint2 {_S30.x, _S30.y};

#line 72
    bool _S32 = gripInsideTile_0(_S31);

#line 72
    if(!_S32)
    {
        return;
    }

#line 74
    float2  _S33 = gripImagePixel_0(_S31);

#line 81
    surf2Dwrite<float4 >(((boxColor_0(_S33 + make_float2 (-0.125f, -0.375f)) + boxColor_0(_S33 + make_float2 (0.375f, -0.125f)) + boxColor_0(_S33 + make_float2 (-0.375f, 0.125f)) + boxColor_0(_S33 + make_float2 (0.125f, 0.375f))) / make_float4 (4.0f)), (globalParams_0->destination_0), ((_S31)).x * 16, ((_S31)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

