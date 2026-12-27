#include "slang-cuda-prelude.h"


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


#line 34 "TemporalKernel.slang"
struct GlobalParams_0
{
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUtexObject nextFrame_0;
    CUtexObject previousFrame_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 34
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 7898 "hlsl.meta.slang"
static __device__ bool all_0(bool2  x_0)
{

#line 7898
    bool result_0 = true;

#line 7898
    int i_0 = int(0);

#line 7950
    for(;;)
    {

#line 7950
        if(i_0 < int(2))
        {
        }
        else
        {

#line 7950
            break;
        }

#line 7951
        if(result_0)
        {

#line 7951
            result_0 = (bool((_slang_vector_get_element(x_0, i_0))));

#line 7951
        }
        else
        {

#line 7951
            result_0 = false;

#line 7951
        }

#line 7950
        i_0 = i_0 + int(1);

#line 7950
    }

    return result_0;
}


#line 10374
static __device__ float dot_0(float2  x_1, float2  y_0)
{

#line 10401
    return x_1.x * y_0.x + x_1.y * y_0.y;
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


#line 46 "TemporalKernel.slang"
static __device__ float2  gripTexCoord_0(uint _S4, float2  _S5)
{

#line 92 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    if(_S4 >= 16U)
    {
        return make_float2 (0.0f);
    }

#line 94
    GripTileMap_0 _S6 = slang_ldg_0(&globalParams_0->tile_0->textures_0[_S4]);

#line 94
    float4  _S7 = _S6.u_0;

#line 94
    float4  _S8 = _S6.v_0;


    return make_float2 (dot_0(float2 {_S7.x, _S7.y}, _S5) + _S6.u_0.z, dot_0(float2 {_S8.x, _S8.y}, _S5) + _S6.v_0.z);
}


#line 30 "TemporalKernel.slang"
static __device__ float4  colorAt_0(CUtexObject frame_0, uint index_0, float2  imagePixel_0)
{

#line 30
    float2  _S9 = gripTexCoord_0(index_0, imagePixel_0);

#line 30
    bool inside_0;


    if(all_0(_S9 >= make_float2 (0.0f)))
    {

#line 33
        inside_0 = all_0(_S9 <= make_float2 (1.0f));

#line 33
    }
    else
    {

#line 33
        inside_0 = false;

#line 33
    }

#line 33
    float4  _S10;
    if(inside_0)
    {

#line 34
        _S10 = (tex2DLod<float4 >((frame_0), ((_S9)).x, ((_S9)).y, ((0.0f))));

#line 34
    }
    else
    {

#line 34
        _S10 = make_float4 (0.0f);

#line 34
    }

#line 34
    return _S10;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S11 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    return make_uint2 (uint(_S11.z - _S11.x), uint(_S11.w - _S11.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S12)
{

#line 57
    uint2  _S13 = gripTileSize_0();

#line 57
    bool _S14;

#line 65
    if((_S12.x) < (_S13.x))
    {

#line 65
        _S14 = (_S12.y) < (_S13.y);

#line 65
    }
    else
    {

#line 65
        _S14 = false;

#line 65
    }

#line 65
    return _S14;
}


#line 65
static __device__ float2  gripImagePixel_0(uint2  _S15)
{

#line 65
    float4  _S16 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S17 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S17 & 1U) != 0U)
    {
        return make_float2 (_S16.x + float(_S15.x) + 0.5f, _S16.y + float(_S15.y) + 0.5f);
    }
    return make_float2 (_S16.x + float(_S15.x) + 0.5f, _S16.w - float(_S15.y) - 0.5f);
}


#line 39 "TemporalKernel.slang"
extern "C" __global__ void addFrames()
{

#line 39
    uint3  _S18 = blockIdx * blockDim + threadIdx;

    uint2  _S19 = uint2 {_S18.x, _S18.y};

#line 41
    bool _S20 = gripInsideTile_0(_S19);

#line 41
    if(!_S20)
    {
        return;
    }

#line 43
    float2  _S21 = gripImagePixel_0(_S19);


    float4  result_1 = colorAt_0(globalParams_0->source_0, 0U, _S21) / make_float4 (3.0f);

    float4  further_0 = colorAt_0(globalParams_0->nextFrame_0, 1U, _S21) / make_float4 (3.0f);
    float4  result_2 = result_1 + make_float4 ((float3 {further_0.x, further_0.y, further_0.z} * make_float3 (1.0f - result_1.w)).x, (float3 {further_0.x, further_0.y, further_0.z} * make_float3 (1.0f - result_1.w)).y, (float3 {further_0.x, further_0.y, further_0.z} * make_float3 (1.0f - result_1.w)).z, further_0.w);
    float4  further_1 = colorAt_0(globalParams_0->previousFrame_0, 2U, _S21) / make_float4 (3.0f);

    surf2Dwrite<float4 >((result_2 + make_float4 ((float3 {further_1.x, further_1.y, further_1.z} * make_float3 (1.0f - result_2.w)).x, (float3 {further_1.x, further_1.y, further_1.z} * make_float3 (1.0f - result_2.w)).y, (float3 {further_1.x, further_1.y, further_1.z} * make_float3 (1.0f - result_2.w)).z, further_1.w)), (globalParams_0->destination_0), ((_S19)).x * 16, ((_S19)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

