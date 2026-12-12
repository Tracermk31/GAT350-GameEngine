#include "Lighting.hlsli"
#include "Uniforms.hlsli"

TextureCube<float4> cubemap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState cubemap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

cbuffer MaterialUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE) {
    Material material;
}

struct Input {
    float3 uv : TEXCOORD0;
    float3 reflection : TEXCOORD1;
    float3 refraction : TEXCOORD2;
};
    
struct Output {
    float4 cubemapSample : SV_Target0;
};

Output main(Input input) {
    Output output;
    
    float3 reflectionColor = cubemap_texture.Sample(cubemap_sampler, input.reflection).rgb;
    float3 refractionColor = cubemap_texture.Sample(cubemap_sampler, input.refraction).rgb;
    
    output.cubemapSample = float4(lerp(reflectionColor, refractionColor, material.floatParameters[1]), 1.0f);
    
    return output;
}