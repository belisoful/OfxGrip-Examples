#include "slang-cuda-prelude.h"


#line 35 "TimeCodeWellKernel.slang"
struct TimeCodeValues_0
{
    float4  backgroundColor_0;
    float2  sourceLow_0;
    float2  sourceHigh_0;
    float2  wellLow_0;
    float2  wellHigh_0;
    int showsWell_0;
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


#line 76 "TimeCodeWellKernel.slang"
struct GlobalParams_0
{
    TimeCodeValues_0* values_0;
    GripTile_0* tile_0;
    CUtexObject source_0;
    CUtexObject text_0;
    CUtexObject well_0;
    CUsurfObject destination_0;
    SamplerState bilinear_0;
};


#line 76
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


#line 76 "TimeCodeWellKernel.slang"
static __device__ GripTileMap_0 slang_ldg_0(GripTileMap_0 * ptr_0)
{

#line 76
    float4  _S1 = __ldg(&ptr_0->u_0);

#line 76
    float4  _S2 = __ldg(&ptr_0->v_0);

#line 76
    GripTileMap_0 _S3 = { _S1, _S2 };

#line 76
    return _S3;
}


#line 54
static __device__ bool reaches_0(float2  coordinate_0)
{

#line 54
    bool _S4;

    if(all_0(coordinate_0 >= make_float2 (0.0f)))
    {

#line 56
        _S4 = all_0(coordinate_0 < make_float2 (1.0f));

#line 56
    }
    else
    {

#line 56
        _S4 = false;

#line 56
    }

#line 56
    return _S4;
}

static __device__ float4  pictureAt_0(CUtexObject picture_0, float2  coordinate_1)
{

#line 59
    float4  _S5;

    if(reaches_0(coordinate_1))
    {

#line 61
        _S5 = (tex2DLod<float4 >((picture_0), ((coordinate_1)).x, ((coordinate_1)).y, ((0.0f))));

#line 61
    }
    else
    {

#line 61
        _S5 = make_float4 (0.0f);

#line 61
    }

#line 61
    return _S5;
}


#line 2840 "core.meta.slang"
static __device__ uint2  gripTileSize_0()
{

#line 2840
    float4  _S6 = __ldg(&globalParams_0->tile_0->destinationBounds_0);

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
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


#line 66 "TimeCodeWellKernel.slang"
extern "C" __global__ void timeCode()
{

#line 66
    uint3  _S18 = blockIdx * blockDim + threadIdx;

    uint2  _S19 = uint2 {_S18.x, _S18.y};

#line 68
    bool _S20 = gripInsideTile_0(_S19);

#line 68
    if(!_S20)
    {
        return;
    }

#line 70
    float2  _S21 = gripImagePixel_0(_S19);

#line 70
    float2  _S22 = gripTexCoord_0(1U, _S21);



    if(reaches_0(_S22))
    {
        float4  letters_0 = (tex2DLod<float4 >((globalParams_0->text_0), ((_S22)).x, ((_S22)).y, ((0.0f))));

#line 76
        float4  _S23 = __ldg(&globalParams_0->values_0->backgroundColor_0);
        float3  _S24 = float3 {_S23.x, _S23.y, _S23.z};

#line 77
        float4  _S25 = __ldg(&globalParams_0->values_0->backgroundColor_0);

#line 77
        float3  _S26 = _S24 * make_float3 (_S25.w);

#line 77
        float4  _S27 = __ldg(&globalParams_0->values_0->backgroundColor_0);
        surf2Dwrite<float4 >((letters_0 + make_float4 (_S26.x, _S26.y, _S26.z, _S27.w) * make_float4 (1.0f - letters_0.w)), (globalParams_0->destination_0), ((_S19)).x * 16, ((_S19)).y, SLANG_CUDA_BOUNDARY_MODE);
        return;
    }

#line 79
    int _S28 = __ldg(&globalParams_0->values_0->showsWell_0);

    if(_S28 != int(0))
    {

#line 81
        float2  _S29 = __ldg(&globalParams_0->values_0->sourceLow_0);


        float2  _S30 = _S21 - _S29;

#line 84
        float2  _S31 = __ldg(&globalParams_0->values_0->sourceHigh_0);

#line 84
        float2  _S32 = __ldg(&globalParams_0->values_0->sourceLow_0);

#line 84
        float2  along_0 = _S30 / (_S31 - _S32);

#line 84
        float2  _S33 = __ldg(&globalParams_0->values_0->wellLow_0);

#line 84
        float2  _S34 = __ldg(&globalParams_0->values_0->wellHigh_0);

#line 84
        float2  _S35 = __ldg(&globalParams_0->values_0->wellLow_0);

#line 84
        float2  _S36 = gripTexCoord_0(2U, _S33 + along_0 * (_S34 - _S35));

        surf2Dwrite<float4 >((pictureAt_0(globalParams_0->well_0, _S36)), (globalParams_0->destination_0), ((_S19)).x * 16, ((_S19)).y, SLANG_CUDA_BOUNDARY_MODE);
        return;
    }

#line 87
    float2  _S37 = gripTexCoord_0(0U, _S21);

    surf2Dwrite<float4 >((pictureAt_0(globalParams_0->source_0, _S37)), (globalParams_0->destination_0), ((_S19)).x * 16, ((_S19)).y, SLANG_CUDA_BOUNDARY_MODE);
    return;
}

