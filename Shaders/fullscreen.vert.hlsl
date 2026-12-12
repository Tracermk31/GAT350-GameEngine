#include "Uniforms.hlsli"

cbuffer FrameUniforms : register(FRAME_SLOT, VERTEX_UNIFORM_SPACE) {
    Frame frame;
}

struct Input {
    float3 position : TEXCOORD0;
    float2 uv : TEXCOORD1;
};

struct Output {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

Output main(Input input) {
    Output output;
    
    output.uv = input.uv;
    output.position = float4(input.position.xy, 0, 1);

    return output;
}