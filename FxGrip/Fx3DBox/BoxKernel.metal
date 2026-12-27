#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 30 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
struct GripTileMap_0
{
    float4 u_0;
    float4 v_0;
};


#line 43
struct GripTile_0
{
    float4 destinationBounds_0;
    float2 pixelScale_0;
    uint textureCount_0;
    uint reserved_0;
    array<GripTileMap_0, int(16)> textures_0;
    float4 imageBounds_0;
};


#line 28 "BoxKernel.slang"
struct BoxValues_0
{
    float4 eye_0;
    float4 rayPerX_0;
    float4 rayPerY_0;
    float4 rayBase_0;
    float4 low_0;
    float4 high_0;
};


#line 5423 "hlsl.meta.slang"
struct KernelContext_0
{
    GripTile_0 constant* tile_0;
    BoxValues_0 constant* values_0;
    texture2d<float, access::read_write> destination_0;
};


#line 484 "core"
float2 gripImageCoord_0(float2 _S1, KernelContext_0 thread* kernelContext_0)
{

#line 85 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    float2 _S2 = kernelContext_0->tile_0->imageBounds_0.xy;

#line 85
    return (_S1 - _S2) / max(kernelContext_0->tile_0->imageBounds_0.zw - _S2, float2(1.0f) );
}


#line 42 "BoxKernel.slang"
float4 boxColor_0(float2 pixel_0, KernelContext_0 thread* kernelContext_1)
{

#line 42
    float2 _S3 = gripImageCoord_0(pixel_0, kernelContext_1);

    float2 place_0 = _S3 * float2(2.0f)  - float2(1.0f) ;
    float3 ray_0 = kernelContext_1->values_0->rayPerX_0.xyz * float3(place_0.x)  + kernelContext_1->values_0->rayPerY_0.xyz * float3(place_0.y)  + kernelContext_1->values_0->rayBase_0.xyz;

    float3 ray_1 = select(ray_0, float3(9.99999971718068537e-10f) , (abs(ray_0)) < (float3(9.99999971718068537e-10f) ));
    float3 toLow_0 = (kernelContext_1->values_0->low_0.xyz - kernelContext_1->values_0->eye_0.xyz) / ray_1;
    float3 toHigh_0 = (kernelContext_1->values_0->high_0.xyz - kernelContext_1->values_0->eye_0.xyz) / ray_1;
    float3 enter_0 = min(toLow_0, toHigh_0);
    float3 leave_0 = max(toLow_0, toHigh_0);
    float _S4 = enter_0.x;

#line 52
    float _S5 = enter_0.y;

#line 52
    float _S6 = max(_S4, max(_S5, enter_0.z));

#line 52
    bool _S7;
    if(_S6 > (min(leave_0.x, min(leave_0.y, leave_0.z))))
    {

#line 53
        _S7 = true;

#line 53
    }
    else
    {

#line 53
        _S7 = _S6 < (kernelContext_1->values_0->eye_0.w);

#line 53
    }

#line 53
    if(_S7)
    {

#line 53
        _S7 = true;

#line 53
    }
    else
    {

#line 53
        _S7 = _S6 > (kernelContext_1->values_0->rayBase_0.w);

#line 53
    }

#line 53
    if(_S7)
    {
        return float4(0.0f) ;
    }

#line 55
    float4 _S8;

    if(_S6 == _S4)
    {
        if((ray_1.x) < 0.0f)
        {

#line 59
            _S8 = float4(1.0f, 0.0f, 0.0f, 1.0f);

#line 59
        }
        else
        {

#line 59
            _S8 = float4(0.25f, 0.0f, 0.0f, 1.0f);

#line 59
        }

#line 59
        return _S8;
    }
    if(_S6 == _S5)
    {
        if((ray_1.y) < 0.0f)
        {

#line 63
            _S8 = float4(0.0f, 1.0f, 0.0f, 1.0f);

#line 63
        }
        else
        {

#line 63
            _S8 = float4(0.0f, 0.25f, 0.0f, 1.0f);

#line 63
        }

#line 63
        return _S8;
    }
    if((ray_1.z) < 0.0f)
    {

#line 65
        _S8 = float4(0.0f, 0.0f, 1.0f, 1.0f);

#line 65
    }
    else
    {

#line 65
        _S8 = float4(0.0f, 0.0f, 0.25f, 1.0f);

#line 65
    }

#line 65
    return _S8;
}


#line 2839 "core.meta.slang"
uint2 gripTileSize_0(KernelContext_0 thread* kernelContext_2)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return uint2(uint(kernelContext_2->tile_0->destinationBounds_0.z - kernelContext_2->tile_0->destinationBounds_0.x), uint(kernelContext_2->tile_0->destinationBounds_0.w - kernelContext_2->tile_0->destinationBounds_0.y));
}


#line 57
bool gripInsideTile_0(uint2 _S9, KernelContext_0 thread* kernelContext_3)
{

#line 57
    uint2 _S10 = gripTileSize_0(kernelContext_3);

#line 57
    bool _S11;

#line 65
    if((_S9.x) < (_S10.x))
    {

#line 65
        _S11 = (_S9.y) < (_S10.y);

#line 65
    }
    else
    {

#line 65
        _S11 = false;

#line 65
    }

#line 65
    return _S11;
}


#line 65
float2 gripImagePixel_0(uint2 _S12, KernelContext_0 thread* kernelContext_4)
{

#line 65
    float4 d_0 = kernelContext_4->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_4->tile_0->reserved_0) & 1U) != 0U)
    {
        return float2(d_0.x + float(_S12.x) + 0.5f, d_0.y + float(_S12.y) + 0.5f);
    }
    return float2(d_0.x + float(_S12.x) + 0.5f, d_0.w - float(_S12.y) - 0.5f);
}


#line 70 "BoxKernel.slang"
[[kernel]] void drawBox(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(1)]], BoxValues_0 constant* values_1 [[buffer(0)]], texture2d<float, access::read_write> destination_1 [[texture(0)]])
{

#line 70
    thread KernelContext_0 kernelContext_5;

#line 70
    (&kernelContext_5)->tile_0 = tile_1;

#line 70
    (&kernelContext_5)->values_0 = values_1;

#line 70
    (&kernelContext_5)->destination_0 = destination_1;

    uint2 _S13 = tid_0.xy;

#line 72
    bool _S14 = gripInsideTile_0(_S13, &kernelContext_5);

#line 72
    if(!_S14)
    {
        return;
    }

#line 74
    float2 _S15 = gripImagePixel_0(_S13, &kernelContext_5);

#line 74
    float4 _S16 = boxColor_0(_S15 + float2(-0.125f, -0.375f), &kernelContext_5);

#line 74
    float4 _S17 = boxColor_0(_S15 + float2(0.375f, -0.125f), &kernelContext_5);



    float4 sum_0 = _S16 + _S17;

#line 78
    float4 _S18 = boxColor_0(_S15 + float2(-0.375f, 0.125f), &kernelContext_5);
    float4 sum_1 = sum_0 + _S18;

#line 79
    float4 _S19 = boxColor_0(_S15 + float2(0.125f, 0.375f), &kernelContext_5);

    (&kernelContext_5)->destination_0.write((sum_1 + _S19) / float4(4.0f) ,_S13);
    return;
}

