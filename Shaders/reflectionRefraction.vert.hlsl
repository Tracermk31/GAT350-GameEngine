#include "Lighting.hlsli"
#include "Uniforms.hlsli"

cbuffer ObjectUniforms : register(OBJECT_SLOT, VERTEX_UNIFORM_SPACE) {
    Object object;
}

cbuffer FrameUniforms : register(FRAME_SLOT, VERTEX_UNIFORM_SPACE) {
    Frame frame;
}

cbuffer MaterialUniforms : register(MATERIAL_SLOT, VERTEX_UNIFORM_SPACE) {
    Material material;
}

struct Input {
    float3 position : TEXCOORD0;
    float2 texcoord : TEXCOORD1;
    float3 normal : TEXCOORD2;
};

struct Output {
    float4 position : SV_Position;
    float3 uv : TEXCOORD0;
    float3 reflection : TEXCOORD1;
    float3 refraction : TEXCOORD2;
};

Output main(Input input) {
    Output output;
    
    output.uv = input.position;
    
    float3 worldPosition = mul(object.model, float4(input.position, 1.0f)).xyz;
    float3 worldNormal = normalize(mul((float3x3) object.normalMatrix, input.normal));
    
    float3 viewDirection = normalize(worldPosition - frame.cameraPosition);
    
    output.reflection = reflect(viewDirection, worldNormal);
    output.refraction = refract(viewDirection, worldNormal, 1.0/ material.floatParameters[0]);
    
    output.position = mul(frame.viewProjection, float4(worldPosition, 1.0f));
    
    return output;
}