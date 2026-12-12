#include "Uniforms.hlsli"

TextureCube<float4> cubemap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState cubemap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

struct Input {
    float3 uv : TEXCOORD0;
};
    
struct Output {
    float4 cubemapSample : SV_Target0;
};

Output main(Input input) {
    Output output;
    
    output.cubemapSample = cubemap_texture.Sample(cubemap_sampler, input.uv);
    
    return output;
}