#include "Uniforms.hlsli"

cbuffer FrameUniforms : register(FRAME_SLOT, VERTEX_UNIFORM_SPACE) {
    Frame frame;
}

struct Input {
    float3 position : TEXCOORD0;
};

struct Output {
    float4 position : SV_Position;
    float3 uv : TEXCOORD0;
};

Output main(Input input) {
    Output output;
    
    output.uv = input.position;
    
    float3 direction = mul((float3x3) frame.view, input.position);
    float4 position = mul(frame.projection, float4(direction, 1.0));
    
    output.position = position.xyww;

    return output;
}