#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif


#line 28 "BoxKernel.slang"
struct BoxValues_0
{
    Vector<float, 4>  eye_0;
    Vector<float, 4>  rayPerX_0;
    Vector<float, 4>  rayPerY_0;
    Vector<float, 4>  rayBase_0;
    Vector<float, 4>  low_0;
    Vector<float, 4>  high_0;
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
    BoxValues_0* values_0;
    GripTile_0* tile_0;
    RWTexture2D<Vector<float, 4> > destination_0;
};


#line 43
struct KernelContext_0
{
    GlobalParams_0* globalParams_0;
};


#line 13204 "hlsl.meta.slang"
static Vector<float, 3>  max_0(Vector<float, 3>  x_0, Vector<float, 3>  y_0)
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
        result_0[i_0] = (F32_max((_slang_vector_get_element(x_0, i_0)), (_slang_vector_get_element(y_0, i_0))));

#line 7575
        i_0 = i_0 + int(1);

#line 7575
    }

#line 7575
    return result_0;
}


#line 13461
static Vector<float, 3>  min_0(Vector<float, 3>  x_1, Vector<float, 3>  y_1)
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
        result_1[i_1] = (F32_min((_slang_vector_get_element(x_1, i_1)), (_slang_vector_get_element(y_1, i_1))));

#line 7575
        i_1 = i_1 + int(1);

#line 7575
    }

#line 7575
    return result_1;
}


#line 7674
static Vector<float, 3>  abs_0(Vector<float, 3>  x_2)
{

#line 7569
    Vector<float, 3>  result_2;

#line 7569
    int32_t i_2 = int(0);

#line 7569
    for(;;)
    {

#line 7569
        if(i_2 < int(3))
        {
        }
        else
        {

#line 7569
            break;
        }

#line 7569
        result_2[i_2] = (F32_abs((_slang_vector_get_element(x_2, i_2))));

#line 7569
        i_2 = i_2 + int(1);

#line 7569
    }

#line 7569
    return result_2;
}


#line 13204
static Vector<float, 2>  max_1(Vector<float, 2>  x_3, Vector<float, 2>  y_2)
{

#line 7575
    Vector<float, 2>  result_3;

#line 7575
    int32_t i_3 = int(0);

#line 7575
    for(;;)
    {

#line 7575
        if(i_3 < int(2))
        {
        }
        else
        {

#line 7575
            break;
        }

#line 7575
        result_3[i_3] = (F32_max((_slang_vector_get_element(x_3, i_3)), (_slang_vector_get_element(y_2, i_3))));

#line 7575
        i_3 = i_3 + int(1);

#line 7575
    }

#line 7575
    return result_3;
}


#line 7575
static Vector<float, 2>  gripImageCoord_0(Vector<float, 2>  _S1, KernelContext_0 * kernelContext_0)
{

#line 7575
    Vector<float, 4>  _S2 = kernelContext_0->globalParams_0->tile_0->imageBounds_0;

#line 85 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    Vector<float, 2>  _S3 = Vector<float, 2> {_S2.x, _S2.y};

#line 85
    Vector<float, 4>  _S4 = kernelContext_0->globalParams_0->tile_0->imageBounds_0;

#line 85
    return (_S1 - _S3) / max_1(Vector<float, 2> {_S4.z, _S4.w} - _S3, (Vector<float, 2> )1.0f);
}


#line 42 "BoxKernel.slang"
static Vector<float, 4>  boxColor_0(Vector<float, 2>  pixel_0, KernelContext_0 * kernelContext_1)
{

#line 42
    Vector<float, 2>  _S5 = gripImageCoord_0(pixel_0, kernelContext_1);

    Vector<float, 2>  place_0 = _S5 * (Vector<float, 2> )2.0f - (Vector<float, 2> )1.0f;

#line 44
    Vector<float, 4>  _S6 = kernelContext_1->globalParams_0->values_0->rayPerX_0;

#line 44
    Vector<float, 4>  _S7 = kernelContext_1->globalParams_0->values_0->rayPerY_0;

#line 44
    Vector<float, 4>  _S8 = kernelContext_1->globalParams_0->values_0->rayBase_0;
    Vector<float, 3>  ray_0 = Vector<float, 3> {_S6.x, _S6.y, _S6.z} * (Vector<float, 3> )place_0.x + Vector<float, 3> {_S7.x, _S7.y, _S7.z} * (Vector<float, 3> )place_0.y + Vector<float, 3> {_S8.x, _S8.y, _S8.z};

    Vector<float, 3>  ray_1 = _slang_select((abs_0(ray_0)) < ((Vector<float, 3> )9.99999971718068537e-10f), (Vector<float, 3> )9.99999971718068537e-10f,ray_0);

#line 47
    Vector<float, 4>  _S9 = kernelContext_1->globalParams_0->values_0->low_0;

#line 47
    Vector<float, 4>  _S10 = kernelContext_1->globalParams_0->values_0->eye_0;
    Vector<float, 3>  toLow_0 = (Vector<float, 3> {_S9.x, _S9.y, _S9.z} - Vector<float, 3> {_S10.x, _S10.y, _S10.z}) / ray_1;

#line 48
    Vector<float, 4>  _S11 = kernelContext_1->globalParams_0->values_0->high_0;

#line 48
    Vector<float, 4>  _S12 = kernelContext_1->globalParams_0->values_0->eye_0;
    Vector<float, 3>  toHigh_0 = (Vector<float, 3> {_S11.x, _S11.y, _S11.z} - Vector<float, 3> {_S12.x, _S12.y, _S12.z}) / ray_1;
    Vector<float, 3>  enter_0 = min_0(toLow_0, toHigh_0);
    Vector<float, 3>  leave_0 = max_0(toLow_0, toHigh_0);
    float _S13 = enter_0.x;

#line 52
    float _S14 = enter_0.y;

#line 52
    float _S15 = (F32_max((_S13), ((F32_max((_S14), (enter_0.z))))));

#line 52
    bool _S16;
    if(_S15 > (F32_min((leave_0.x), ((F32_min((leave_0.y), (leave_0.z)))))))
    {

#line 53
        _S16 = true;

#line 53
    }
    else
    {

#line 53
        _S16 = _S15 < (kernelContext_1->globalParams_0->values_0->eye_0.w);

#line 53
    }

#line 53
    if(_S16)
    {

#line 53
        _S16 = true;

#line 53
    }
    else
    {

#line 53
        _S16 = _S15 > (kernelContext_1->globalParams_0->values_0->rayBase_0.w);

#line 53
    }

#line 53
    if(_S16)
    {
        return (Vector<float, 4> )0.0f;
    }

#line 55
    Vector<float, 4>  _S17;

    if(_S15 == _S13)
    {
        if((ray_1.x) < 0.0f)
        {

#line 59
            _S17 = Vector<float, 4> (1.0f, 0.0f, 0.0f, 1.0f);

#line 59
        }
        else
        {

#line 59
            _S17 = Vector<float, 4> (0.25f, 0.0f, 0.0f, 1.0f);

#line 59
        }

#line 59
        return _S17;
    }
    if(_S15 == _S14)
    {
        if((ray_1.y) < 0.0f)
        {

#line 63
            _S17 = Vector<float, 4> (0.0f, 1.0f, 0.0f, 1.0f);

#line 63
        }
        else
        {

#line 63
            _S17 = Vector<float, 4> (0.0f, 0.25f, 0.0f, 1.0f);

#line 63
        }

#line 63
        return _S17;
    }
    if((ray_1.z) < 0.0f)
    {

#line 65
        _S17 = Vector<float, 4> (0.0f, 0.0f, 1.0f, 1.0f);

#line 65
    }
    else
    {

#line 65
        _S17 = Vector<float, 4> (0.0f, 0.0f, 0.25f, 1.0f);

#line 65
    }

#line 65
    return _S17;
}


#line 65
static Vector<uint32_t, 2>  gripTileSize_0(KernelContext_0 * kernelContext_2)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return Vector<uint32_t, 2> (uint32_t(kernelContext_2->globalParams_0->tile_0->destinationBounds_0.z - kernelContext_2->globalParams_0->tile_0->destinationBounds_0.x), uint32_t(kernelContext_2->globalParams_0->tile_0->destinationBounds_0.w - kernelContext_2->globalParams_0->tile_0->destinationBounds_0.y));
}


#line 57
static bool gripInsideTile_0(Vector<uint32_t, 2>  _S18, KernelContext_0 * kernelContext_3)
{

#line 57
    Vector<uint32_t, 2>  _S19 = gripTileSize_0(kernelContext_3);

#line 57
    bool _S20;

#line 65
    if((_S18.x) < (_S19.x))
    {

#line 65
        _S20 = (_S18.y) < (_S19.y);

#line 65
    }
    else
    {

#line 65
        _S20 = false;

#line 65
    }

#line 65
    return _S20;
}


#line 65
static Vector<float, 2>  gripImagePixel_0(Vector<uint32_t, 2>  _S21, KernelContext_0 * kernelContext_4)
{

#line 65
    Vector<float, 4>  d_0 = kernelContext_4->globalParams_0->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_4->globalParams_0->tile_0->reserved_0) & 1U) != 0U)
    {
        return Vector<float, 2> (d_0.x + float(_S21.x) + 0.5f, d_0.y + float(_S21.y) + 0.5f);
    }
    return Vector<float, 2> (d_0.x + float(_S21.x) + 0.5f, d_0.w - float(_S21.y) - 0.5f);
}


#line 70 "BoxKernel.slang"
void _drawBox(void* _S22, void* entryPointParams_0, void* globalParams_1)
{

#line 70
    ComputeThreadVaryingInput * _S23 = (slang_bit_cast<ComputeThreadVaryingInput *>(_S22));

#line 70
    KernelContext_0 kernelContext_5;

#line 70
    (&kernelContext_5)->globalParams_0 = (slang_bit_cast<GlobalParams_0*>(globalParams_1));

#line 70
    Vector<uint32_t, 3>  _S24 = _S23->groupID * Vector<uint32_t, 3> (8U, 8U, 1U) + _S23->groupThreadID;

    Vector<uint32_t, 2>  _S25 = Vector<uint32_t, 2> {_S24.x, _S24.y};

#line 72
    bool _S26 = gripInsideTile_0(_S25, &kernelContext_5);

#line 72
    if(!_S26)
    {
        return;
    }

#line 74
    Vector<float, 2>  _S27 = gripImagePixel_0(_S25, &kernelContext_5);

#line 74
    Vector<float, 4>  _S28 = boxColor_0(_S27 + Vector<float, 2> (-0.125f, -0.375f), &kernelContext_5);

#line 74
    Vector<float, 4>  _S29 = boxColor_0(_S27 + Vector<float, 2> (0.375f, -0.125f), &kernelContext_5);



    Vector<float, 4>  sum_0 = _S28 + _S29;

#line 78
    Vector<float, 4>  _S30 = boxColor_0(_S27 + Vector<float, 2> (-0.375f, 0.125f), &kernelContext_5);
    Vector<float, 4>  sum_1 = sum_0 + _S30;

#line 79
    Vector<float, 4>  _S31 = boxColor_0(_S27 + Vector<float, 2> (0.125f, 0.375f), &kernelContext_5);

    (&kernelContext_5)->globalParams_0->destination_0[_S25] = (sum_1 + _S31) / (Vector<float, 4> )4.0f;
    return;
}

// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void drawBox_Thread(ComputeThreadVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    _drawBox(varyingInput, entryPointParams, globalParams);
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void drawBox_Group(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
{
    ComputeThreadVaryingInput threadInput = {};
    threadInput.groupID = varyingInput->startGroupID;
    for (uint32_t y = 0; y < 8; ++y)
    {
        threadInput.groupThreadID.y = y;
        for (uint32_t x = 0; x < 8; ++x)
        {
            threadInput.groupThreadID.x = x;
            _drawBox(&threadInput, entryPointParams, globalParams);
        }
    }
}
// [numthreads(8, 8, 1)]
SLANG_PRELUDE_EXPORT
void drawBox(ComputeVaryingInput* varyingInput, void* entryPointParams, void* globalParams)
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
                drawBox_Group(&groupVaryingInput, entryPointParams, globalParams);
            }
        }
    }
}
