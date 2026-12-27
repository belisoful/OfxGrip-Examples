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


#line 24 "CheckerKernel.slang"
struct CheckerValues_0
{
    float checkerSize_0;
    float4 color1_0;
    float4 color2_0;
    int useGradient_0;
};




struct KernelContext_0
{
    GripTile_0 constant* tile_0;
    CheckerValues_0 constant* values_0;
    texture2d<float, access::sample> gradient_0;
    sampler bilinear_0;
    texture2d<float, access::read_write> destination_0;
};


#line 2839 "core.meta.slang"
uint2 gripTileSize_0(KernelContext_0 thread* kernelContext_0)
{

#line 57 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    return uint2(uint(kernelContext_0->tile_0->destinationBounds_0.z - kernelContext_0->tile_0->destinationBounds_0.x), uint(kernelContext_0->tile_0->destinationBounds_0.w - kernelContext_0->tile_0->destinationBounds_0.y));
}


#line 57
bool gripInsideTile_0(uint2 _S1, KernelContext_0 thread* kernelContext_1)
{

#line 57
    uint2 _S2 = gripTileSize_0(kernelContext_1);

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
float2 gripImagePixel_0(uint2 _S4, KernelContext_0 thread* kernelContext_2)
{

#line 65
    float4 d_0 = kernelContext_2->tile_0->destinationBounds_0;

#line 73
    if(((kernelContext_2->tile_0->reserved_0) & 1U) != 0U)
    {
        return float2(d_0.x + float(_S4.x) + 0.5f, d_0.y + float(_S4.y) + 0.5f);
    }
    return float2(d_0.x + float(_S4.x) + 0.5f, d_0.w - float(_S4.y) - 0.5f);
}


#line 484 "core"
float2 gripImageCoord_0(float2 _S5, KernelContext_0 thread* kernelContext_3)
{

#line 85 "../../../.worktrees/ofxgrip-examples-next/kernels/GripKernel.slang"
    float2 _S6 = kernelContext_3->tile_0->imageBounds_0.xy;

#line 85
    return (_S5 - _S6) / max(kernelContext_3->tile_0->imageBounds_0.zw - _S6, float2(1.0f) );
}


#line 40 "CheckerKernel.slang"
[[kernel]] void checker(uint3 tid_0 [[thread_position_in_grid]], GripTile_0 constant* tile_1 [[buffer(1)]], CheckerValues_0 constant* values_1 [[buffer(0)]], texture2d<float, access::sample> gradient_1 [[texture(0)]], sampler bilinear_1 [[sampler(0)]], texture2d<float, access::read_write> destination_1 [[texture(1)]])
{

#line 40
    thread KernelContext_0 kernelContext_4;

#line 40
    (&kernelContext_4)->tile_0 = tile_1;

#line 40
    (&kernelContext_4)->values_0 = values_1;

#line 40
    (&kernelContext_4)->gradient_0 = gradient_1;

#line 40
    (&kernelContext_4)->bilinear_0 = bilinear_1;

#line 40
    (&kernelContext_4)->destination_0 = destination_1;

    uint2 _S7 = tid_0.xy;

#line 42
    bool _S8 = gripInsideTile_0(_S7, &kernelContext_4);

#line 42
    if(!_S8)
    {
        return;
    }

#line 44
    float2 _S9 = gripImagePixel_0(_S7, &kernelContext_4);


    int2 _S10 = int2(floor((_S9 - (&kernelContext_4)->tile_0->imageBounds_0.xy) / float2((&kernelContext_4)->values_0->checkerSize_0) ));
    float4 _S11 = (&kernelContext_4)->values_0->color1_0;

#line 48
    float4 color_0;
    if(((_S10.x + _S10.y) & int(1)) != int(0))
    {
        if(((&kernelContext_4)->values_0->useGradient_0) != int(0))
        {

#line 51
            float2 _S12 = gripImageCoord_0(_S9, &kernelContext_4);

#line 51
            color_0 = (((&kernelContext_4)->gradient_0).sample(((&kernelContext_4)->bilinear_0), (float2(_S12.x, 0.5f)), level((0.0f))));

#line 51
        }
        else
        {

#line 51
            color_0 = (&kernelContext_4)->values_0->color2_0;

#line 51
        }

#line 49
    }
    else
    {

#line 49
        color_0 = _S11;

#line 49
    }



    float _S13 = color_0.w;

#line 53
    (&kernelContext_4)->destination_0.write(float4(color_0.xyz * float3(_S13) , _S13),_S7);
    return;
}

