#include "slang-cuda-prelude.h"


#line 25 "ShapeKernel.slang"
struct ShapeValues_0
{
    float2  lowerLeft_0;
    float2  upperRight_0;
    float2  circleCenter_0;
    float circleRadius_0;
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


#line 54 "ShapeKernel.slang"
struct GlobalParams_0
{
    ShapeValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 54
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


#line 10374
static __device__ float dot_0(float2  x_2, float2  y_0)
{

#line 10401
    return x_2.x * y_0.x + x_2.y * y_0.y;
}


#line 12651
static __device__ float length_0(float2  x_3)
{

#line 12663
    return (F32_sqrt((dot_0(x_3, x_3))));
}


#line 13204
static __device__ float2  max_0(float2  x_4, float2  y_1)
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
        *_slang_vector_get_element_ptr(&result_0, i_0) = (F32_max((_slang_vector_get_element(x_4, i_0)), (_slang_vector_get_element(y_1, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 13461
static __device__ float2  min_0(float2  x_5, float2  y_2)
{

#line 7575
    float2  result_1;

#line 7575
    int i_1 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_1 < int(2))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        *_slang_vector_get_element_ptr(&result_1, i_1) = (F32_min((_slang_vector_get_element(x_5, i_1)), (_slang_vector_get_element(y_2, i_1))));

#line 7575
        i_1 = i_1 + int(1);

#line 7575
    }

#line 7575
    return result_1;
}


#line 7898
static __device__ bool all_0(bool2  x_6)
{

#line 7898
    bool result_2 = true;

#line 7898
    int i_2 = int(0);

#line 7950
    for(;;)
    {

#line 7950
        if(i_2 < int(2))
        {
        }
        else
        {

#line 7950
            break;
        }

#line 7951
        if(result_2)
        {

#line 7951
            result_2 = (bool((_slang_vector_get_element(x_6, i_2))));

#line 7951
        }
        else
        {

#line 7951
            result_2 = false;

#line 7951
        }

#line 7950
        i_2 = i_2 + int(1);

#line 7950
    }

    return result_2;
}


#line 7952
static __device__ GripTileMap_0 slang_ldg_0(GripTileMap_0 * ptr_0)
{

#line 7952
    float4  _S1 = __ldg(&ptr_0->u_0);

#line 7952
    float4  _S2 = __ldg(&ptr_0->v_0);

#line 7952
    GripTileMap_0 _S3 = { _S1, _S2 };

#line 7952
    return _S3;
}


#line 102 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
static __device__ float gripRect_0(float2  imagePixel_0, float2  corner_0, float2  oppositeCorner_0)
{


    float2  overlap_0 = max_0(min_0(imagePixel_0 + make_float2 (0.5f), max_0(corner_0, oppositeCorner_0)) - max_0(imagePixel_0 - make_float2 (0.5f), min_0(corner_0, oppositeCorner_0)), make_float2 (0.0f));
    return overlap_0.x * overlap_0.y;
}



static __device__ float gripEllipse_0(float2  imagePixel_1, float2  center_0, float2  radii_0)
{
    float2  r_0 = max_0(radii_0, make_float2 (0.00100000004749745f));
    float2  unit_0 = (imagePixel_1 - center_0) / r_0;
    float reach_0 = length_0(unit_0);
    float slope_0 = length_0(unit_0 / r_0);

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
        distance_0 = - (F32_min((r_0.x), (r_0.y)));

#line 118
    }
    return saturate_0(0.5f - distance_0) * saturate_0(2.0f * (F32_min((radii_0.x), (radii_0.y))));
}


static __device__ float gripCircle_0(float2  imagePixel_2, float2  center_1, float radius_0)
{
    return gripEllipse_0(imagePixel_2, center_1, make_float2 (radius_0));
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S4 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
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


    return make_float2 (dot_0(float2 {_S14.x, _S14.y}, _S12) + _S13.u_0.z, dot_0(float2 {_S15.x, _S15.y}, _S12) + _S13.v_0.z);
}


#line 43 "ShapeKernel.slang"
extern "C" __global__ void drawShapes()
{

#line 43
    uint3  _S16 = blockIdx * blockDim + threadIdx;

    uint2  _S17 = uint2 {_S16.x, _S16.y};

#line 45
    bool _S18 = gripInsideTile_0(_S17);

#line 45
    if(!_S18)
    {
        return;
    }

#line 47
    float2  _S19 = gripImagePixel_0(_S17);

#line 47
    float2  _S20 = gripTexCoord_0(0U, _S19);

#line 52
    float2  edge_0 = _S20 + make_float2 (9.99999997475242708e-07f);

#line 52
    bool inside_0;
    if(all_0(edge_0 >= make_float2 (0.0f)))
    {

#line 53
        inside_0 = all_0(edge_0 < make_float2 (1.0f));

#line 53
    }
    else
    {

#line 53
        inside_0 = false;

#line 53
    }

#line 53
    float4  under_0;
    if(inside_0)
    {

#line 54
        under_0 = (tex2DLod<float4 >((globalParams_0->source_0), ((_S20)).x, ((_S20)).y, ((0.0f))));

#line 54
    }
    else
    {

#line 54
        under_0 = make_float4 (0.0f);

#line 54
    }

#line 54
    float2  _S21 = __ldg(&globalParams_0->values_0->lowerLeft_0);

#line 54
    float2  _S22 = __ldg(&globalParams_0->values_0->upperRight_0);
    float _S23 = gripRect_0(_S19, _S21, _S22);

#line 55
    float2  _S24 = __ldg(&globalParams_0->values_0->circleCenter_0);

#line 55
    float _S25 = __ldg(&globalParams_0->values_0->circleRadius_0);

#line 55
    float _S26 = (F32_max((_S23), (gripCircle_0(_S19, _S24, _S25))));

    surf2Dwrite<float4 >((make_float4 (1.0f, 0.5f, 0.0f, 1.0f) * make_float4 (_S26) + under_0 * make_float4 (1.0f - _S26)), (globalParams_0->destination_0), ((_S17)).x * 16, ((_S17)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

