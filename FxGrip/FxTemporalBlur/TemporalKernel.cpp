#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif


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


#line 1098 "core"
struct GlobalParams_0
{
    GripTile_0* tile_0;
    Texture2D<Vector<float, 4> > source_0;
    Texture2D<Vector<float, 4> > nextFrame_0;
    Texture2D<Vector<float, 4> > previousFrame_0;
    RWTexture2D<Vector<float, 4> > destination_0;
    SamplerState bilinear_0;
};


#line 1098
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


#line 10401
static Vector<float, 2>  gripTexCoord_0(uint32_t _S1, Vector<float, 2>  _S2, KernelContext_0 * kernelContext_0)
{

#line 92 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    if(_S1 >= 16U)
    {
        return (Vector<float, 2> )0.0f;
    }

#line 94
    Vector<float, 4>  _S3 = kernelContext_0->globalParams_0->tile_0->textures_0[_S1].u_0;

#line 94
    Vector<float, 4>  _S4 = kernelContext_0->globalParams_0->tile_0->textures_0[_S1].v_0;


    return Vector<float, 2> (dot_0(Vector<float, 2> {_S3.x, _S3.y}, _S2) + kernelContext_0->globalParams_0->tile_0->textures_0[_S1].u_0.z, dot_0(Vector<float, 2> {_S4.x, _S4.y}, _S2) + kernelContext_0->globalParams_0->tile_0->textures_0[_S1].v_0.z);
}


#line 30 "TemporalKernel.slang"
static Vector<float, 4>  colorAt_0(Texture2D<Vector<float, 4> > frame_0, uint32_t index_0, Vector<float, 2>  imagePixel_0, KernelContext_0 * kernelContext_1)
{

#line 30
    Vector<float, 2>  _S5 = gripTexCoord_0(index_0, imagePixel_0, kernelContext_1);

#line 30
    bool inside_0;


    if(all_0(_S5 >= ((Vector<float, 2> )0.0f)))
    {

#line 33
        inside_0 = all_0(_S5 <= ((Vector<float, 2> )1.0f));

#line 33
    }
    else
    {

#line 33
        inside_0 = false;

#line 33
    }

#line 33
    Vector<float, 4>  _S6;
    if(inside_0)
    {

#line 34
        _S6 = frame_0.SampleLevel(kernelContext_1->globalParams_0->bilinear_0, _S5, 0.0f);

#line 34
    }
    else
    {

#line 34
        _S6 = (Vector<float, 4> )0.0f;

#line 34
    }

#line 34
    return _S6;
}


#line 34
static Vector<uint32_t, 2>  gripTileSize_0(KernelContext_0 * kernelContext_2)
{

#line 57 "../../../.worktrees/ofxgrip-examples/kernels/GripKernel.slang"
    return Vector<uint32_t, 2> (uint32_t(kernelContext_2->globalParams_0->tile_0->destinationBounds_0.z - kernelContext_2->globalParams_0->tile_0->destinationBounds_0.x), uint32_t(kernelContext_2->globalParams_0->tile_0->destinationBounds_0.w - kernelContext_2->globalParams_0->tile_0->destinationBounds_0.y));
}


#line 57
static bool gripInsideTile_0(Vector<uint32_t, 2>  _S7, KernelContext_0 * kernelContext_3)
{

#line 57
    Vector<uint32_t, 2>  _S8 = gripTileSize_0(kernelContext_3);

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
static Vector<float, 2>  gripImagePixel_0(Vector<uint32_t, 2>  _S10, KernelContext_0 * kernelContext_4)
{

#line 65
    Vector<float, 4>  d_0 = kernelContext_4->globalParams_0->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_4->globalParams_0->tile_0->reserved_0) & 1U) != 0U)
    {
        return Vector<float, 2> (d_0.x + float(_S10.x) + 0.5f, d_0.y + float(_S10.y) + 0.5f);
    }
    return Vector<float, 2> (d_0.x + float(_S10.x) + 0.5f, d_0.w - float(_S10.y) - 0.5f);
}


#line 39 "TemporalKernel.slang"
void _addFrames(void* _S11, void* entryPointParams_0, void* globalParams_1)
{

#line 39
    ComputeThreadVaryingInput * _S12 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S11));

#line 39
    KernelContext_0 kernelContext_5;

#line 39
    (&kernelContext_5)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 39
    Vector<uint32_t, 3>  _S13 = _S12->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S12->groupThreadID;

    Vector<uint32_t, 2>  _S14 = Vector<uint32_t, 2> {_S13.x, _S13.y};

#line 41
    bool _S15 = gripInsideTile_0(_S14, &kernelContext_5);

#line 41
    if(!_S15)
    {
        return;
    }

#line 43
    Vector<float, 2>  _S16 = gripImagePixel_0(_S14, &kernelContext_5);

#line 43
    Vector<float, 4>  _S17 = colorAt_0((&kernelContext_5)->globalParams_0->source_0, 0U, _S16, &kernelContext_5);


    Vector<float, 4>  result_1 = _S17 / (Vector<float, 4> )3.0f;

#line 46
    Vector<float, 4>  _S18 = colorAt_0((&kernelContext_5)->globalParams_0->nextFrame_0, 1U, _S16, &kernelContext_5);

    Vector<float, 4>  further_0 = _S18 / (Vector<float, 4> )3.0f;
    Vector<float, 4>  result_2 = result_1 + Vector<float, 4> ((Vector<float, 3> {further_0.x, further_0.y, further_0.z} * (Vector<float, 3> )(1.0f - result_1.w)).x, (Vector<float, 3> {further_0.x, further_0.y, further_0.z} * (Vector<float, 3> )(1.0f - result_1.w)).y, (Vector<float, 3> {further_0.x, further_0.y, further_0.z} * (Vector<float, 3> )(1.0f - result_1.w)).z, further_0.w);

#line 49
    Vector<float, 4>  _S19 = colorAt_0((&kernelContext_5)->globalParams_0->previousFrame_0, 2U, _S16, &kernelContext_5);
    Vector<float, 4>  further_1 = _S19 / (Vector<float, 4> )3.0f;

    (&kernelContext_5)->globalParams_0->destination_0[_S14] = result_2 + Vector<float, 4> ((Vector<float, 3> {further_1.x, further_1.y, further_1.z} * (Vector<float, 3> )(1.0f - result_2.w)).x, (Vector<float, 3> {further_1.x, further_1.y, further_1.z} * (Vector<float, 3> )(1.0f - result_2.w)).y, (Vector<float, 3> {further_1.x, further_1.y, further_1.z} * (Vector<float, 3> )(1.0f - result_2.w)).z, further_1.w);
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void addFrames_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _addFrames(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void addFrames_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _addFrames(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void addFrames(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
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
                addFrames_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
