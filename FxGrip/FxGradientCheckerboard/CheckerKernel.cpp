#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif


#line 24 "CheckerKernel.slang"
struct CheckerValues_0
{
    float checkerSize_0;
    Vector<float, 4>  color1_0;
    Vector<float, 4>  color2_0;
    int32_t useGradient_0;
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
    CheckerValues_0* values_0;
    GripTile_0* tile_0;
    Texture2D<Vector<float, 4> > gradient_0;
    RWTexture2D<Vector<float, 4> > destination_0;
    SamplerState bilinear_0;
};


#line 43
struct KernelContext_0
{
    GlobalParams_0* globalParams_0;
};


#line 13204 "hlsl.meta.slang"
static Vector<float, 2>  max_0(Vector<float, 2>  x_0, Vector<float, 2>  y_0)
{

#line 7575
    Vector<float, 2>  result_0;

#line 7575
    int32_t i_0 = int(0);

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
        result_0[i_0] = (F32_max((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 11426
static Vector<float, 2>  floor_0(Vector<float, 2>  x_1)
{

#line 7569
    Vector<float, 2>  result_1;

#line 7569
    int32_t i_1 = int(0);

#line 7569
    for(;;)
    {

#line 7569
        if(i_1 < int(2))
        {
        }
        else
        {

#line 7569
            break;
        }

#line 7569
        result_1[i_1] = (F32_floor((_slang_vector_get_element(x_1, i_1))));

#line 7569
        i_1 = i_1 + int(1);

#line 7569
    }

#line 7569
    return result_1;
}


#line 7569
static Vector<uint32_t, 2>  gripTileSize_0(KernelContext_0 * kernelContext_0)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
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
static Vector<float, 2>  gripImageCoord_0(Vector<float, 2>  _S5, KernelContext_0 * kernelContext_3)
{

#line 77
    Vector<float, 4>  _S6 = kernelContext_3->globalParams_0->tile_0->imageBounds_0;

#line 85
    Vector<float, 2>  _S7 = Vector<float, 2> {_S6.x, _S6.y};

#line 85
    Vector<float, 4>  _S8 = kernelContext_3->globalParams_0->tile_0->imageBounds_0;

#line 85
    return (_S5 - _S7) / max_0(Vector<float, 2> {_S8.z, _S8.w} - _S7, (Vector<float, 2> )1.0f);
}


#line 40 "CheckerKernel.slang"
void _checker(void* _S9, void* entryPointParams_0, void* globalParams_1)
{

#line 40
    ComputeThreadVaryingInput * _S10 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S9));

#line 40
    KernelContext_0 kernelContext_4;

#line 40
    (&kernelContext_4)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 40
    Vector<uint32_t, 3>  _S11 = _S10->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S10->groupThreadID;

    Vector<uint32_t, 2>  _S12 = Vector<uint32_t, 2> {_S11.x, _S11.y};

#line 42
    bool _S13 = gripInsideTile_0(_S12, &kernelContext_4);

#line 42
    if(!_S13)
    {
        return;
    }

#line 44
    Vector<float, 2>  _S14 = gripImagePixel_0(_S12, &kernelContext_4);

#line 44
    Vector<float, 4>  _S15 = (slang_bit_cast<GlobalParams_0*>(globalParams_1))->tile_0->imageBounds_0;


    Vector<float, 2>  _S16 = floor_0((_S14 - Vector<float, 2> {_S15.x, _S15.y}) / (Vector<float, 2> )(&kernelContext_4)->globalParams_0->values_0->checkerSize_0);

#line 47
    Vector<int32_t, 2>  _S17 = Vector<int32_t, 2> {(int32_t)_slang_vector_get_element(_S16, 0), (int32_t)_slang_vector_get_element(_S16, 1)};
    Vector<float, 4>  _S18 = (&kernelContext_4)->globalParams_0->values_0->color1_0;

#line 48
    Vector<float, 4>  color_0;
    if(((_S17.x + _S17.y) & int(1)) != int(0))
    {
        if(((&kernelContext_4)->globalParams_0->values_0->useGradient_0) != int(0))
        {

#line 51
            Vector<float, 2>  _S19 = gripImageCoord_0(_S14, &kernelContext_4);

#line 51
            color_0 = (&kernelContext_4)->globalParams_0->gradient_0.SampleLevel((&kernelContext_4)->globalParams_0->bilinear_0, Vector<float, 2> (_S19.x, 0.5f), 0.0f);

#line 51
        }
        else
        {

#line 51
            color_0 = (&kernelContext_4)->globalParams_0->values_0->color2_0;

#line 51
        }

#line 49
    }
    else
    {

#line 49
        color_0 = _S18;

#line 49
    }

#line 49
    Vector<float, 4>  _S20 = color_0;



    float _S21 = color_0.w;

#line 53
    (&kernelContext_4)->globalParams_0->destination_0[_S12] = Vector<float, 4> ((Vector<float, 3> {_S20.x, _S20.y, _S20.z} * (Vector<float, 3> )_S21).x, (Vector<float, 3> {_S20.x, _S20.y, _S20.z} * (Vector<float, 3> )_S21).y, (Vector<float, 3> {_S20.x, _S20.y, _S20.z} * (Vector<float, 3> )_S21).z, _S21);
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void checker_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _checker(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void checker_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _checker(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void checker(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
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
                checker_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
