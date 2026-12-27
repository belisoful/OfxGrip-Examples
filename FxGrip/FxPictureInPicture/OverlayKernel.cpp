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
    Texture2D<Vector<float, 4> > picture_0;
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


#line 32 "OverlayKernel.slang"
static Vector<float, 4>  colorAt_0(Texture2D<Vector<float, 4> > image_0, Vector<float, 2>  coord_0, KernelContext_0 * kernelContext_0)
{

    Vector<float, 2>  edge_0 = coord_0 + (Vector<float, 2> )9.99999997475242708e-07f;

#line 35
    bool inside_0;
    if(all_0(edge_0 >= ((Vector<float, 2> )0.0f)))
    {

#line 36
        inside_0 = all_0(edge_0 < ((Vector<float, 2> )1.0f));

#line 36
    }
    else
    {

#line 36
        inside_0 = false;

#line 36
    }

#line 36
    Vector<float, 4>  _S1;
    if(inside_0)
    {

#line 37
        _S1 = image_0.SampleLevel(kernelContext_0->globalParams_0->bilinear_0, coord_0, 0.0f);

#line 37
    }
    else
    {

#line 37
        _S1 = (Vector<float, 4> )0.0f;

#line 37
    }

#line 37
    return _S1;
}


#line 37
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


#line 42 "OverlayKernel.slang"
void _overlay(void* _S10, void* entryPointParams_0, void* globalParams_1)
{

#line 42
    ComputeThreadVaryingInput * _S11 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S10));

#line 42
    KernelContext_0 kernelContext_5;

#line 42
    (&kernelContext_5)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 42
    Vector<uint32_t, 3>  _S12 = _S11->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S11->groupThreadID;

    Vector<uint32_t, 2>  _S13 = Vector<uint32_t, 2> {_S12.x, _S12.y};

#line 44
    bool _S14 = gripInsideTile_0(_S13, &kernelContext_5);

#line 44
    if(!_S14)
    {
        return;
    }

#line 46
    Vector<float, 2>  _S15 = gripImagePixel_0(_S13, &kernelContext_5);

#line 46
    Vector<float, 2>  _S16 = gripTexCoord_0(0U, _S15, &kernelContext_5);

#line 46
    Vector<float, 4>  _S17 = colorAt_0((&kernelContext_5)->globalParams_0->source_0, _S16, &kernelContext_5);

#line 46
    Vector<float, 2>  _S18 = gripTexCoord_0(1U, _S15, &kernelContext_5);

#line 46
    Vector<float, 4>  _S19 = colorAt_0((&kernelContext_5)->globalParams_0->picture_0, _S18, &kernelContext_5);

#line 51
    (&kernelContext_5)->globalParams_0->destination_0[_S13] = _S19 + _S17 * (Vector<float, 4> )(1.0f - _S19.w);
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void overlay_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _overlay(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void overlay_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _overlay(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void overlay(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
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
                overlay_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
