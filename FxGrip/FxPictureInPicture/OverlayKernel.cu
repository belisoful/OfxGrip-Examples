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


#line 37 "OverlayKernel.slang"
struct GlobalParams_0
{
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUtexObject picture_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 37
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


#line 32 "OverlayKernel.slang"
static __device__ float4  colorAt_0(CUtexObject image_0, float2  coord_0)
{

    float2  edge_0 = coord_0 + make_float2 (9.99999997475242708e-07f);

#line 35
    bool inside_0;
    if(all_0(edge_0 >= make_float2 (0.0f)))
    {

#line 36
        inside_0 = all_0(edge_0 < make_float2 (1.0f));

#line 36
    }
    else
    {

#line 36
        inside_0 = false;

#line 36
    }

#line 36
    float4  _S4;
    if(inside_0)
    {

#line 37
        _S4 = (tex2DLod<float4 >((image_0), ((coord_0)).x, ((coord_0)).y, ((0.0f))));

#line 37
    }
    else
    {

#line 37
        _S4 = make_float4 (0.0f);

#line 37
    }

#line 37
    return _S4;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S5 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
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


#line 77
static __device__ float2  gripTexCoord_0(uint _S12, float2  _S13)
{

#line 92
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


#line 42 "OverlayKernel.slang"
extern "C" __global__ void overlay()
{

#line 42
    uint3  _S17 = blockIdx * blockDim + threadIdx;

    uint2  _S18 = uint2 {_S17.x, _S17.y};

#line 44
    bool _S19 = gripInsideTile_0(_S18);

#line 44
    if(!_S19)
    {
        return;
    }

#line 46
    float2  _S20 = gripImagePixel_0(_S18);

#line 46
    float2  _S21 = gripTexCoord_0(0U, _S20);


    float4  under_0 = colorAt_0(globalParams_0->source_0, _S21);

#line 49
    float2  _S22 = gripTexCoord_0(1U, _S20);
    float4  over_0 = colorAt_0(globalParams_0->picture_0, _S22);
    surf2Dwrite<float4 >((over_0 + under_0 * make_float4 (1.0f - over_0.w)), (globalParams_0->destination_0), ((_S18)).x * 16, ((_S18)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

