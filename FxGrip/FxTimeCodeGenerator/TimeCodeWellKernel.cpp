#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif


#line 35 "TimeCodeWellKernel.slang"
struct TimeCodeValues_0
{
    Vector<float, 4>  backgroundColor_0;
    Vector<float, 2>  sourceLow_0;
    Vector<float, 2>  sourceHigh_0;
    Vector<float, 2>  wellLow_0;
    Vector<float, 2>  wellHigh_0;
    int32_t showsWell_0;
};


#line 30 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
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
    TimeCodeValues_0* values_0;
    GripTile_0* tile_0;
    Texture2D<Vector<float, 4> > source_0;
    Texture2D<Vector<float, 4> > text_0;
    Texture2D<Vector<float, 4> > well_0;
    RWTexture2D<Vector<float, 4> > destination_0;
    SamplerState bilinear_0;
};


#line 43
struct KernelContext_0
{
    GlobalParams_0* globalParams_0;
};


#line 7898 "hlsl.meta.slang"
static bool all_0(Vector<bool, 2>  x_0)
{

#line 7898
    bool result_0 = true;

#line 7898
    int32_t i_0 = int(0);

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
static float dot_0(Vector<float, 2>  x_1, Vector<float, 2>  y_0)
{

#line 10401
    return x_1.x * y_0.x + x_1.y * y_0.y;
}


#line 54 "TimeCodeWellKernel.slang"
static bool reaches_0(Vector<float, 2>  coordinate_0)
{

#line 54
    bool _S1;

    if(all_0(coordinate_0 >= ((Vector<float, 2> )0.0f)))
    {

#line 56
        _S1 = all_0(coordinate_0 < ((Vector<float, 2> )1.0f));

#line 56
    }
    else
    {

#line 56
        _S1 = false;

#line 56
    }

#line 56
    return _S1;
}

static Vector<float, 4>  pictureAt_0(Texture2D<Vector<float, 4> > picture_0, Vector<float, 2>  coordinate_1, KernelContext_0 * kernelContext_0)
{

#line 59
    Vector<float, 4>  _S2;

    if(reaches_0(coordinate_1))
    {

#line 61
        _S2 = picture_0.SampleLevel(kernelContext_0->globalParams_0->bilinear_0, coordinate_1, 0.0f);

#line 61
    }
    else
    {

#line 61
        _S2 = (Vector<float, 4> )0.0f;

#line 61
    }

#line 61
    return _S2;
}


#line 61
static Vector<uint32_t, 2>  gripTileSize_0(KernelContext_0 * kernelContext_1)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return Vector<uint32_t, 2> (uint32_t(kernelContext_1->globalParams_0->tile_0->destinationBounds_0.z - kernelContext_1->globalParams_0->tile_0->destinationBounds_0.x), uint32_t(kernelContext_1->globalParams_0->tile_0->destinationBounds_0.w - kernelContext_1->globalParams_0->tile_0->destinationBounds_0.y));
}


#line 57
static bool gripInsideTile_0(Vector<uint32_t, 2>  _S3, KernelContext_0 * kernelContext_2)
{

#line 57
    Vector<uint32_t, 2>  _S4 = gripTileSize_0(kernelContext_2);

#line 57
    bool _S5;

#line 65
    if((_S3.x) < (_S4.x))
    {

#line 65
        _S5 = (_S3.y) < (_S4.y);

#line 65
    }
    else
    {

#line 65
        _S5 = false;

#line 65
    }

#line 65
    return _S5;
}


#line 65
static Vector<float, 2>  gripImagePixel_0(Vector<uint32_t, 2>  _S6, KernelContext_0 * kernelContext_3)
{

#line 65
    Vector<float, 4>  d_0 = kernelContext_3->globalParams_0->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_3->globalParams_0->tile_0->reserved_0) & 1U) != 0U)
    {
        return Vector<float, 2> (d_0.x + float(_S6.x) + 0.5f, d_0.y + float(_S6.y) + 0.5f);
    }
    return Vector<float, 2> (d_0.x + float(_S6.x) + 0.5f, d_0.w - float(_S6.y) - 0.5f);
}


#line 77
static Vector<float, 2>  gripTexCoord_0(uint32_t _S7, Vector<float, 2>  _S8, KernelContext_0 * kernelContext_4)
{

#line 92
    if(_S7 >= 16U)
    {
        return (Vector<float, 2> )0.0f;
    }

#line 94
    Vector<float, 4>  _S9 = kernelContext_4->globalParams_0->tile_0->textures_0[_S7].u_0;

#line 94
    Vector<float, 4>  _S10 = kernelContext_4->globalParams_0->tile_0->textures_0[_S7].v_0;


    return Vector<float, 2> (dot_0(Vector<float, 2> {_S9.x, _S9.y}, _S8) + kernelContext_4->globalParams_0->tile_0->textures_0[_S7].u_0.z, dot_0(Vector<float, 2> {_S10.x, _S10.y}, _S8) + kernelContext_4->globalParams_0->tile_0->textures_0[_S7].v_0.z);
}


#line 66 "TimeCodeWellKernel.slang"
void _timeCode(void* _S11, void* entryPointParams_0, void* globalParams_1)
{

#line 66
    ComputeThreadVaryingInput * _S12 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S11));

#line 66
    KernelContext_0 kernelContext_5;

#line 66
    (&kernelContext_5)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 66
    Vector<uint32_t, 3>  _S13 = _S12->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S12->groupThreadID;

    Vector<uint32_t, 2>  _S14 = Vector<uint32_t, 2> {_S13.x, _S13.y};

#line 68
    bool _S15 = gripInsideTile_0(_S14, &kernelContext_5);

#line 68
    if(!_S15)
    {
        return;
    }

#line 70
    Vector<float, 2>  _S16 = gripImagePixel_0(_S14, &kernelContext_5);

#line 70
    Vector<float, 2>  _S17 = gripTexCoord_0(1U, _S16, &kernelContext_5);



    if(reaches_0(_S17))
    {
        Vector<float, 4>  letters_0 = (&kernelContext_5)->globalParams_0->text_0.SampleLevel((&kernelContext_5)->globalParams_0->bilinear_0, _S17, 0.0f);

#line 76
        Vector<float, 4>  _S18 = (&kernelContext_5)->globalParams_0->values_0->backgroundColor_0;

        (&kernelContext_5)->globalParams_0->destination_0[_S14] = letters_0 + Vector<float, 4> ((Vector<float, 3> {_S18.x, _S18.y, _S18.z} * (Vector<float, 3> )(&kernelContext_5)->globalParams_0->values_0->backgroundColor_0.w).x, (Vector<float, 3> {_S18.x, _S18.y, _S18.z} * (Vector<float, 3> )(&kernelContext_5)->globalParams_0->values_0->backgroundColor_0.w).y, (Vector<float, 3> {_S18.x, _S18.y, _S18.z} * (Vector<float, 3> )(&kernelContext_5)->globalParams_0->values_0->backgroundColor_0.w).z, (&kernelContext_5)->globalParams_0->values_0->backgroundColor_0.w) * (Vector<float, 4> )(1.0f - letters_0.w);
        return;
    }
    if(((&kernelContext_5)->globalParams_0->values_0->showsWell_0) != int(0))
    {

#line 81
        Vector<float, 2>  _S19 = gripTexCoord_0(2U, (&kernelContext_5)->globalParams_0->values_0->wellLow_0 + (_S16 - (&kernelContext_5)->globalParams_0->values_0->sourceLow_0) / ((&kernelContext_5)->globalParams_0->values_0->sourceHigh_0 - (&kernelContext_5)->globalParams_0->values_0->sourceLow_0) * ((&kernelContext_5)->globalParams_0->values_0->wellHigh_0 - (&kernelContext_5)->globalParams_0->values_0->wellLow_0), &kernelContext_5);

#line 81
        Vector<float, 4>  _S20 = pictureAt_0((&kernelContext_5)->globalParams_0->well_0, _S19, &kernelContext_5);

#line 86
        (&kernelContext_5)->globalParams_0->destination_0[_S14] = _S20;
        return;
    }

#line 87
    Vector<float, 2>  _S21 = gripTexCoord_0(0U, _S16, &kernelContext_5);

#line 87
    Vector<float, 4>  _S22 = pictureAt_0((&kernelContext_5)->globalParams_0->source_0, _S21, &kernelContext_5);

    (&kernelContext_5)->globalParams_0->destination_0[_S14] = _S22;
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void timeCode_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _timeCode(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void timeCode_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _timeCode(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void timeCode(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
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
                timeCode_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
