#include "Lighting.hlsli"
#include "Uniforms.hlsli"

Texture2D<float4> base_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState base_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

Texture2D<float4> specular_texture : register(t1, FRAGMENT_TEXTURE_SPACE);
SamplerState specular_sampler : register(s1, FRAGMENT_TEXTURE_SPACE);

Texture2D<float4> emissive_texture : register(t2, FRAGMENT_TEXTURE_SPACE);
SamplerState emissive_sampler : register(s2, FRAGMENT_TEXTURE_SPACE);

Texture2D<float4> normal_texture : register(t3, FRAGMENT_TEXTURE_SPACE);
SamplerState normal_sampler : register(s3, FRAGMENT_TEXTURE_SPACE);

TextureCube<float4> cubemap_texture : register(t4, FRAGMENT_TEXTURE_SPACE);
SamplerState cubemap_sampler : register(s4, FRAGMENT_TEXTURE_SPACE);

cbuffer FrameUniforms : register(FRAME_SLOT, FRAGMENT_UNIFORM_SPACE) {
    Frame frame;
}

cbuffer LightUniforms : register(LIGHT_SLOT, FRAGMENT_UNIFORM_SPACE) {
    Lighting lights;
}

cbuffer MaterialUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE) {
    Material material;
}

struct Input {
    float2 uv : TEXCOORD0;
    float3 normal : TEXCOORD001;
    float3 tangent : TEXCOORD002;
    float3 worldPosition : TEXCOORD003;
};

struct Output {
	float4 color : SV_Target0;
};

Output main(Input input) {
	Output output;
    
    float specularMap = specular_texture.Sample(specular_sampler, input.uv).r;
    float3 emissiveMap = (emissive_texture.Sample(emissive_sampler, input.uv).rgb * material.emissiveColor);
    
    float3 normalMap = (normal_texture.Sample(normal_sampler, input.uv).rgb * 2.0) - 1.0;
    normalMap.xy *= material.normalStrength;
    
    float4 albedo = base_texture.Sample(base_sampler, input.uv) * material.baseColor;
    float3 diffuseLighting = lights.ambient;
    float3 specularLighting = 0;
    
    float3 normalizedNormal = normalize(input.normal);
    
    float3 tangent = normalize(input.tangent - (normalizedNormal * dot(input.tangent, normalizedNormal)));
    float3 biTangent = cross(normalizedNormal, tangent);
    float3x3 TBN = float3x3(tangent, biTangent, normalizedNormal);
    
    float3 worldNormal = normalize(mul(normalMap, TBN));
    float3 viewDirection = normalize(frame.cameraPosition - input.worldPosition);
    
    for (uint index = 0; index < lights.numLights; index++) {
        calculateLighting(lights.lights[index], material, input.worldPosition, worldNormal, viewDirection, diffuseLighting, specularLighting);
    }
    
    output.color = float4((albedo.rgb * diffuseLighting) + (specularLighting * material.specularColor * specularMap) + emissiveMap, albedo.a);
  
	return output;
}
