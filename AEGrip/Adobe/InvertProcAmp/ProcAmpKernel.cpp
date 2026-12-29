#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif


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
    Vector<float, 4>  u_0;
    Vector<float, 4>  v_0;
};


#line 43
struct GripTile_0
{
    Vector<float, 4>  destinationBounds_0;
    Vector<float, 2>  pixelScale_0;
    uint32_t textureCount_0;
    uint32_t reserved_0;
    FixedArray<GripTileMap_0, 16>  textures_0;
    Vector<float, 4>  imageBounds_0;
};


#line 43
struct GlobalParams_0
{
    ProcAmpValues_0* values_0;
    GripTile_0* tile_0;
    Texture2D<Vector<float, 4> > source_0;
    RWTexture2D<Vector<float, 4> > destination_0;
    SamplerState bilinear_0;
};


#line 43
struct KernelContext_0
{
    GlobalParams_0* globalParams_0;
};


#line 13461 "hlsl.meta.slang"
static Vector<float, 3>  min_0(Vector<float, 3>  x_0, Vector<float, 3>  y_0)
{

#line 7575
    Vector<float, 3>  result_0;

#line 7575
    int32_t i_0 = int(0);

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
        result_0[i_0] = (F32_min((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 13204
static Vector<float, 3>  max_0(Vector<float, 3>  x_1, Vector<float, 3>  y_1)
{

#line 7575
    Vector<float, 3>  result_1;

#line 7575
    int32_t i_1 = int(0);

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
        result_1[i_1] = (F32_max((_slang_vector_get_element(x_1, i_1)), (_slang_vector_get_element(y_1, i_1))));

#line 7575
        i_1 = i_1 + int(1);

#line 7575
    }

#line 7575
    return result_1;
}


#line 9360
static Vector<float, 3>  clamp_0(Vector<float, 3>  x_2, Vector<float, 3>  minBound_0, Vector<float, 3>  maxBound_0)
{

#line 9372
    return min_0(max_0(x_2, minBound_0), maxBound_0);
}


#line 10374
static float dot_0(Vector<float, 3>  x_3, Vector<float, 3>  y_2)
{

#line 10401
    return x_3.x * y_2.x + x_3.y * y_2.y + x_3.z * y_2.z;
}


#line 14961
static Vector<float, 3>  saturate_0(Vector<float, 3>  x_4)
{

#line 14969
    return clamp_0(x_4, (Vector<float, 3> )0.0f, (Vector<float, 3> )1.0f);
}


#line 10374
static float dot_1(Vector<float, 2>  x_5, Vector<float, 2>  y_3)
{

#line 10401
    return x_5.x * y_3.x + x_5.y * y_3.y;
}


#line 10401
static Vector<uint32_t, 2>  gripTileSize_0(KernelContext_0 * kernelContext_0)
{

#line 57 "../../../../.worktrees/ofxgrip-aegrip/kernels/GripKernel.slang"
    return Vector<uint32_t, 2> (uint32_t(kernelContext_0->globalParams_0->tile_0->destinationBounds_0.z - kernelContext_0->globalParams_0->tile_0->destinationBounds_0.x), uint32_t(kernelContext_0->globalParams_0->tile_0->destinationBounds_0.w - kernelContext_0->globalParams_0->tile_0->destinationBounds_0.y));
}


#line 57
static bool gripInsideTile_0(Vector<uint32_t, 2>  _S1, KernelContext_0 * kernelContext_1)
{

#line 57
    Vector<uint32_t, 2>  _S2 = gripTileSize_0(kernelContext_1);

#line 57
    bool _S3;

#line 65
    if((_S1.x) < (_S2.x))
    {

#line 65
        _S3 = (_S1.y) < (_S2.y);

#line 65
    }
    else
    {

#line 65
        _S3 = false;

#line 65
    }

#line 65
    return _S3;
}


#line 65
static Vector<float, 2>  gripImagePixel_0(Vector<uint32_t, 2>  _S4, KernelContext_0 * kernelContext_2)
{

#line 65
    Vector<float, 4>  d_0 = kernelContext_2->globalParams_0->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_2->globalParams_0->tile_0->reserved_0) & 1U) != 0U)
    {
        return Vector<float, 2> (d_0.x + float(_S4.x) + 0.5f, d_0.y + float(_S4.y) + 0.5f);
    }
    return Vector<float, 2> (d_0.x + float(_S4.x) + 0.5f, d_0.w - float(_S4.y) - 0.5f);
}


#line 77
static Vector<float, 2>  gripTexCoord_0(uint32_t _S5, Vector<float, 2>  _S6, KernelContext_0 * kernelContext_3)
{

#line 92
    if(_S5 >= 16U)
    {
        return (Vector<float, 2> )0.0f;
    }

#line 94
    Vector<float, 4>  _S7 = kernelContext_3->globalParams_0->tile_0->textures_0[_S5].u_0;

#line 94
    Vector<float, 4>  _S8 = kernelContext_3->globalParams_0->tile_0->textures_0[_S5].v_0;


    return Vector<float, 2> (dot_1(Vector<float, 2> {_S7.x, _S7.y}, _S6) + kernelContext_3->globalParams_0->tile_0->textures_0[_S5].u_0.z, dot_1(Vector<float, 2> {_S8.x, _S8.y}, _S6) + kernelContext_3->globalParams_0->tile_0->textures_0[_S5].v_0.z);
}


#line 33 "ProcAmpKernel.slang"
void _procAmp(void* _S9, void* entryPointParams_0, void* globalParams_1)
{

#line 33
    ComputeThreadVaryingInput * _S10 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S9));

#line 33
    KernelContext_0 kernelContext_4;

#line 33
    (&kernelContext_4)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 33
    Vector<uint32_t, 3>  _S11 = _S10->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S10->groupThreadID;

    Vector<uint32_t, 2>  _S12 = Vector<uint32_t, 2> {_S11.x, _S11.y};

#line 35
    bool _S13 = gripInsideTile_0(_S12, &kernelContext_4);

#line 35
    if(!_S13)
    {

#line 36
        return;
    }

#line 36
    Vector<float, 2>  _S14 = gripImagePixel_0(_S12, &kernelContext_4);

#line 36
    Vector<float, 2>  _S15 = gripTexCoord_0(0U, _S14, &kernelContext_4);

    Vector<float, 4>  color_0 = (&kernelContext_4)->globalParams_0->source_0.SampleLevel((&kernelContext_4)->globalParams_0->bilinear_0, _S15, 0.0f);
    Vector<float, 3>  rgb_0 = (Vector<float, 3> )1.0f - saturate_0(Vector<float, 3> {color_0.x, color_0.y, color_0.z});

    float luma_0 = dot_0(rgb_0, Vector<float, 3> (0.29899999499320984f, 0.58700001239776611f, 0.11400000005960464f));
    float u_1 = (rgb_0.z - luma_0) / 1.77199995517730713f;
    float v_1 = (rgb_0.x - luma_0) / 1.40199995040893555f;
    float luma_1 = luma_0 * (&kernelContext_4)->globalParams_0->values_0->contrast_0 + (&kernelContext_4)->globalParams_0->values_0->brightness_0;
    float _S16 = u_1 * (&kernelContext_4)->globalParams_0->values_0->hueCosine_0 - v_1 * (&kernelContext_4)->globalParams_0->values_0->hueSine_0;

#line 45
    float _S17 = v_1 * (&kernelContext_4)->globalParams_0->values_0->hueCosine_0 + u_1 * (&kernelContext_4)->globalParams_0->values_0->hueSine_0;

    (&kernelContext_4)->globalParams_0->destination_0[_S12] = Vector<float, 4> (Vector<float, 3> (luma_1 + 1.40199995040893555f * _S17, luma_1 - 0.34413599967956543f * _S16 - 0.71413600444793701f * _S17, luma_1 + 1.77199995517730713f * _S16).x, Vector<float, 3> (luma_1 + 1.40199995040893555f * _S17, luma_1 - 0.34413599967956543f * _S16 - 0.71413600444793701f * _S17, luma_1 + 1.77199995517730713f * _S16).y, Vector<float, 3> (luma_1 + 1.40199995040893555f * _S17, luma_1 - 0.34413599967956543f * _S16 - 0.71413600444793701f * _S17, luma_1 + 1.77199995517730713f * _S16).z, color_0.w);
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void procAmp_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _procAmp(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void procAmp_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _procAmp(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void procAmp(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeVaryingInput vi = *varyingInput;
    ComputeVaryingInput groupVaryingInput = {};
    for (uint32_t z = vi.startGroupID.z; z < vi.endGroupID.z; ++z)
    {
        groupVaryingInput.startGroupID.z = z;
        for (uint32_t y = vi.startGroupID.y; y < vi.endGroupID.y; ++y)
        {
            groupVaryingInput.startGroupID.y = y;
            for (uint32_t x = vi.startGroupID.x; x < vi.endGroupID.x; ++x)
            {
                groupVaryingInput.startGroupID.x = x;
                procAmp_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
