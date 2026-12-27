#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif


#line 29 "GradeKernel.slang"
struct GradeValues_0
{
    Vector<float, 4>  blackIn_0;
    Vector<float, 4>  whiteIn_0;
    Vector<float, 4>  gamma_0;
    Vector<float, 4>  blackOut_0;
    Vector<float, 4>  whiteOut_0;
    Vector<float, 4>  sharedIn_0;
    Vector<float, 4>  sharedOut_0;
};


#line 30 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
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
    GradeValues_0* values_0;
    GripTile_0* tile_0;
    Texture2D<Vector<float, 4> > source_0;
    Texture2D<Vector<float, 4> > curves_0;
    RWTexture2D<Vector<float, 4> > destination_0;
    SamplerState bilinear_0;
};


#line 43
struct KernelContext_0
{
    GlobalParams_0* globalParams_0;
};


#line 13461 "hlsl.meta.slang"
static Vector<float, 4>  min_0(Vector<float, 4>  x_0, Vector<float, 4>  y_0)
{

#line 7575
    Vector<float, 4>  result_0;

#line 7575
    int32_t i_0 = int(0);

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
        result_0[i_0] = (F32_min((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 13204
static Vector<float, 4>  max_0(Vector<float, 4>  x_1, Vector<float, 4>  y_1)
{

#line 7575
    Vector<float, 4>  result_1;

#line 7575
    int32_t i_1 = int(0);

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
        result_1[i_1] = (F32_max((_slang_vector_get_element(x_1, i_1)), (_slang_vector_get_element(y_1, i_1))));

#line 7575
        i_1 = i_1 + int(1);

#line 7575
    }

#line 7575
    return result_1;
}


#line 9360
static Vector<float, 4>  clamp_0(Vector<float, 4>  x_2, Vector<float, 4>  minBound_0, Vector<float, 4>  maxBound_0)
{

#line 9372
    return min_0(max_0(x_2, minBound_0), maxBound_0);
}


#line 12709
static Vector<float, 4>  lerp_0(Vector<float, 4>  x_3, Vector<float, 4>  y_2, Vector<float, 4>  s_0)
{

#line 12721
    return x_3 + (y_2 - x_3) * s_0;
}


#line 14317
static Vector<float, 4>  pow_0(Vector<float, 4>  x_4, Vector<float, 4>  y_3)
{

#line 7575
    Vector<float, 4>  result_2;

#line 7575
    int32_t i_2 = int(0);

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
        result_2[i_2] = (F32_pow((_slang_vector_get_element(x_4, i_2)), (_slang_vector_get_element(y_3, i_2))));

#line 7575
        i_2 = i_2 + int(1);

#line 7575
    }

#line 7575
    return result_2;
}


#line 14961
static Vector<float, 4>  saturate_0(Vector<float, 4>  x_5)
{

#line 14969
    return clamp_0(x_5, (Vector<float, 4> )0.0f, (Vector<float, 4> )1.0f);
}


#line 10374
static float dot_0(Vector<float, 2>  x_6, Vector<float, 2>  y_4)
{

#line 10401
    return x_6.x * y_4.x + x_6.y * y_4.y;
}


#line 53 "GradeKernel.slang"
static Vector<float, 4>  mapLevels_0(Vector<float, 4>  x_7, Vector<float, 4>  blackIn_1, Vector<float, 4>  whiteIn_1, Vector<float, 4>  gamma_1, Vector<float, 4>  blackOut_1, Vector<float, 4>  whiteOut_1)
{
    Vector<float, 4>  _S1 = (Vector<float, 4> )0.00009999999747379f;
    return lerp_0(blackOut_1, whiteOut_1, pow_0(saturate_0((x_7 - blackIn_1) / max_0(whiteIn_1 - blackIn_1, _S1)), (Vector<float, 4> )1.0f / max_0(gamma_1, _S1)));
}


#line 47
static float curve_0(int32_t row_0, float x_8, KernelContext_0 * kernelContext_0)
{

    return kernelContext_0->globalParams_0->curves_0.SampleLevel(kernelContext_0->globalParams_0->bilinear_0, Vector<float, 2> (x_8, (float(row_0) + 0.5f) / 4.0f), 0.0f).x;
}


#line 50
static Vector<uint32_t, 2>  gripTileSize_0(KernelContext_0 * kernelContext_1)
{

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    return Vector<uint32_t, 2> (uint32_t(kernelContext_1->globalParams_0->tile_0->destinationBounds_0.z - kernelContext_1->globalParams_0->tile_0->destinationBounds_0.x), uint32_t(kernelContext_1->globalParams_0->tile_0->destinationBounds_0.w - kernelContext_1->globalParams_0->tile_0->destinationBounds_0.y));
}


#line 57
static bool gripInsideTile_0(Vector<uint32_t, 2>  _S2, KernelContext_0 * kernelContext_2)
{

#line 57
    Vector<uint32_t, 2>  _S3 = gripTileSize_0(kernelContext_2);

#line 57
    bool _S4;

#line 65
    if((_S2.x) < (_S3.x))
    {

#line 65
        _S4 = (_S2.y) < (_S3.y);

#line 65
    }
    else
    {

#line 65
        _S4 = false;

#line 65
    }

#line 65
    return _S4;
}


#line 65
static Vector<float, 2>  gripImagePixel_0(Vector<uint32_t, 2>  _S5, KernelContext_0 * kernelContext_3)
{

#line 65
    Vector<float, 4>  d_0 = kernelContext_3->globalParams_0->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_3->globalParams_0->tile_0->reserved_0) & 1U) != 0U)
    {
        return Vector<float, 2> (d_0.x + float(_S5.x) + 0.5f, d_0.y + float(_S5.y) + 0.5f);
    }
    return Vector<float, 2> (d_0.x + float(_S5.x) + 0.5f, d_0.w - float(_S5.y) - 0.5f);
}


#line 77
static Vector<float, 2>  gripTexCoord_0(uint32_t _S6, Vector<float, 2>  _S7, KernelContext_0 * kernelContext_4)
{

#line 92
    if(_S6 >= 16U)
    {
        return (Vector<float, 2> )0.0f;
    }

#line 94
    Vector<float, 4>  _S8 = kernelContext_4->globalParams_0->tile_0->textures_0[_S6].u_0;

#line 94
    Vector<float, 4>  _S9 = kernelContext_4->globalParams_0->tile_0->textures_0[_S6].v_0;


    return Vector<float, 2> (dot_0(Vector<float, 2> {_S8.x, _S8.y}, _S7) + kernelContext_4->globalParams_0->tile_0->textures_0[_S6].u_0.z, dot_0(Vector<float, 2> {_S9.x, _S9.y}, _S7) + kernelContext_4->globalParams_0->tile_0->textures_0[_S6].v_0.z);
}


#line 61 "GradeKernel.slang"
void _grade(void* _S10, void* entryPointParams_0, void* globalParams_1)
{

#line 61
    ComputeThreadVaryingInput * _S11 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S10));

#line 61
    KernelContext_0 kernelContext_5;

#line 61
    (&kernelContext_5)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 61
    Vector<uint32_t, 3>  _S12 = _S11->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S11->groupThreadID;

    Vector<uint32_t, 2>  _S13 = Vector<uint32_t, 2> {_S12.x, _S12.y};

#line 63
    bool _S14 = gripInsideTile_0(_S13, &kernelContext_5);

#line 63
    if(!_S14)
    {
        return;
    }

#line 65
    Vector<float, 2>  _S15 = gripImagePixel_0(_S13, &kernelContext_5);

#line 65
    Vector<float, 2>  _S16 = gripTexCoord_0(0U, _S15, &kernelContext_5);


    Vector<float, 4>  _S17 = (&kernelContext_5)->globalParams_0->source_0.SampleLevel((&kernelContext_5)->globalParams_0->bilinear_0, _S16, 0.0f);

#line 68
    Vector<float, 4>  color_0 = _S17;
    Vector<float, 4>  own_0 = mapLevels_0(_S17, (&kernelContext_5)->globalParams_0->values_0->blackIn_0, (&kernelContext_5)->globalParams_0->values_0->whiteIn_0, (&kernelContext_5)->globalParams_0->values_0->gamma_0, (&kernelContext_5)->globalParams_0->values_0->blackOut_0, (&kernelContext_5)->globalParams_0->values_0->whiteOut_0);

#line 69
    Vector<float, 4>  _S18 = (&kernelContext_5)->globalParams_0->values_0->sharedIn_0;

#line 69
    Vector<float, 4>  _S19 = (&kernelContext_5)->globalParams_0->values_0->sharedIn_0;

#line 69
    Vector<float, 4>  _S20 = (&kernelContext_5)->globalParams_0->values_0->sharedIn_0;

#line 69
    Vector<float, 4>  _S21 = (&kernelContext_5)->globalParams_0->values_0->sharedOut_0;

#line 69
    Vector<float, 4>  _S22 = (&kernelContext_5)->globalParams_0->values_0->sharedOut_0;
    Vector<float, 4>  level_0 = mapLevels_0(own_0, Vector<float, 4> {_S18.x, _S18.x, _S18.x, _S18.x}, Vector<float, 4> {_S19.y, _S19.y, _S19.y, _S19.y}, Vector<float, 4> {_S20.z, _S20.z, _S20.z, _S20.z}, Vector<float, 4> {_S21.x, _S21.x, _S21.x, _S21.x}, Vector<float, 4> {_S22.y, _S22.y, _S22.y, _S22.y});

#line 70
    float _S23 = curve_0(int(0), level_0.x, &kernelContext_5);

#line 70
    float _S24 = curve_0(int(1), _S23, &kernelContext_5);
    color_0.x = _S24;

#line 71
    float _S25 = curve_0(int(0), level_0.y, &kernelContext_5);

#line 71
    float _S26 = curve_0(int(2), _S25, &kernelContext_5);
    color_0.y = _S26;

#line 72
    float _S27 = curve_0(int(0), level_0.z, &kernelContext_5);

#line 72
    float _S28 = curve_0(int(3), _S27, &kernelContext_5);
    color_0.z = _S28;
    color_0.w = own_0.w;
    (&kernelContext_5)->globalParams_0->destination_0[_S13] = color_0;
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void grade_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _grade(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void grade_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _grade(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void grade(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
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
                grade_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
