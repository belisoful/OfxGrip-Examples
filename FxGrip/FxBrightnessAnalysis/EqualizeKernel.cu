#include "slang-cuda-prelude.h"


#line 26 "EqualizeKernel.slang"
struct EqualizeValues_0
{
    float gain_0;
    float3  weights_0;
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


#line 46 "EqualizeKernel.slang"
struct GlobalParams_0
{
    EqualizeValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 46
extern "C" __constant__ GlobalParams_0 SLANG_globalParams;
#define globalParams_0 (&SLANG_globalParams)

#line 10374 "hlsl.meta.slang"
static __device__ float dot_0(float3  x_0, float3  y_0)
{

#line 10401
    return x_0.x * y_0.x + x_0.y * y_0.y + x_0.z * y_0.z;
}


#line 47 "EqualizeKernel.slang"
static __device__ float3  slang_ldg_0(float3  * ptr_0)
{

#line 47
    float _S1 = __ldg(&(ptr_0->x));

#line 47
    float _S2 = __ldg(&(ptr_0->y));

#line 47
    float _S3 = __ldg(&(ptr_0->z));

#line 47
    return make_float3 (_S1, _S2, _S3);
}


#line 10374 "hlsl.meta.slang"
static __device__ float dot_1(float2  x_1, float2  y_1)
{

#line 10401
    return x_1.x * y_1.x + x_1.y * y_1.y;
}


#line 10401
static __device__ GripTileMap_0 slang_ldg_1(GripTileMap_0 * ptr_1)
{

#line 10401
    float4  _S4 = __ldg(&ptr_1->u_0);

#line 10401
    float4  _S5 = __ldg(&ptr_1->v_0);

#line 10401
    GripTileMap_0 _S6 = { _S4, _S5 };

#line 10401
    return _S6;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S7 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return make_uint2 (uint(_S7.z - _S7.x), uint(_S7.w - _S7.y));
}


#line 57
static __device__ bool gripInsideTile_0(uint2  _S8)
{

#line 57
    uint2  _S9 = gripTileSize_0();

#line 57
    bool _S10;

#line 65
    if((_S8.x) < (_S9.x))
    {

#line 65
        _S10 = (_S8.y) < (_S9.y);

#line 65
    }
    else
    {

#line 65
        _S10 = false;

#line 65
    }

#line 65
    return _S10;
}


#line 65
static __device__ float2  gripImagePixel_0(uint2  _S11)
{

#line 65
    float4  _S12 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 65
    uint _S13 = __ldg(&globalParams_0->tile_0->reserved_0);

#line 73
    if((_S13 & 1U) != 0U)
    {
        return make_float2 (_S12.x + float(_S11.x) + 0.5f, _S12.y + float(_S11.y) + 0.5f);
    }
    return make_float2 (_S12.x + float(_S11.x) + 0.5f, _S12.w - float(_S11.y) - 0.5f);
}


#line 484 "core"
static __device__ float2  gripTexCoord_0(uint _S14, float2  _S15)
{

#line 92 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    if(_S14 >= 16U)
    {
        return make_float2 (0.0f);
    }

#line 94
    GripTileMap_0 _S16 = slang_ldg_1(&globalParams_0->tile_0->textures_0[_S14]);

#line 94
    float4  _S17 = _S16.u_0;

#line 94
    float4  _S18 = _S16.v_0;


    return make_float2 (dot_1(float2 {_S17.x, _S17.y}, _S15) + _S16.u_0.z, dot_1(float2 {_S18.x, _S18.y}, _S15) + _S16.v_0.z);
}


#line 40 "EqualizeKernel.slang"
extern "C" __global__ void equalize()
{

#line 40
    uint3  _S19 = blockIdx * blockDim + threadIdx;

    uint2  _S20 = uint2 {_S19.x, _S19.y};

#line 42
    bool _S21 = gripInsideTile_0(_S20);

#line 42
    if(!_S21)
    {
        return;
    }

#line 44
    float2  _S22 = gripImagePixel_0(_S20);

#line 44
    float2  _S23 = gripTexCoord_0(0U, _S22);

    float4  color_0 = (tex2DLod<float4 >((globalParams_0->source_0), ((_S23)).x, ((_S23)).y, ((0.0f))));
    float3  _S24 = float3 {color_0.x, color_0.y, color_0.z};

#line 47
    float3  _S25 = slang_ldg_0(&globalParams_0->values_0->weights_0);

#line 47
    float _S26 = dot_0(_S25, _S24);

#line 47
    float _S27 = __ldg(&globalParams_0->values_0->gain_0);

#line 47
    surf2Dwrite<float4 >((make_float4 ((_S24 + make_float3 (_S26 * (_S27 - 1.0f))).x, (_S24 + make_float3 (_S26 * (_S27 - 1.0f))).y, (_S24 + make_float3 (_S26 * (_S27 - 1.0f))).z, color_0.w)), (globalParams_0->destination_0), ((_S20)).x * 16, ((_S20)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

