#include "Lighting.hlsli"
#include "Uniforms.hlsli"
#include "Utilities.hlsli"

Texture2D<float4> baseMap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState baseMap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

cbuffer FrameUniforms : register(FRAME_SLOT, FRAGMENT_UNIFORM_SPACE) {
    Frame frame;
}

cbuffer MaterialUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE) {
    Material material;
}

struct Input {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};
    
struct Output {
    float4 fullScreen : SV_Target0;
};

Output main(Input input) {
    Output output;
    
    float2 uv = input.uv;
    
    // Wave
    if (material.intParameters[0] & WAVE) {
        uv.y = 1 - uv.y;
        uv.x += (sin(frame.time + (uv.y * 0.5)) * 0.5 + 1);
    }
    
    // Pixelate
    if (material.intParameters[0] & PIXELATE) {
        uv = floor(uv * 400.0) / 400.0;
    }
    float3 screenColor = baseMap_texture.Sample(baseMap_sampler, uv).rgb;
    
    // Invert
    if (material.intParameters[0] & INVERT) {
        screenColor = float3(1, 1, 1) - screenColor;
    }
    
    // Tint
    if (material.intParameters[0] & TINT) {
        screenColor *= material.baseColor.rgb;
    }
    
    // Brightness
    screenColor *= material.floatParameters[2];
    
    // GrayScale
    if (material.intParameters[0] & GRAYSCALE) {
        screenColor = dot(screenColor, float3(0.299, 0.587, 0.114));
    }
    
    // Grain
    if (material.intParameters[0] & GRAIN) {
        float noise = Random(input.position.xy + frame.time);
        screenColor += (noise - 0.5) * 0.25;
    }
    
    // Scanline
    if (material.intParameters[0] & SCANLINE) {
        if (fmod(input.position.y, 4.0) < 2.0) { screenColor *= 0.75; }
    }
    
    // Vignette
    if (material.intParameters[0] & VIGNETTE) {
        float vignetteDistance = distance(uv, float2(0.5, 0.5));
        screenColor *= 1.0 - smoothstep(0.3, 0.8, vignetteDistance);
    }
    
    // Posterize
    if (material.intParameters[0] & POSTERIZE) {
        float levels = max(2.0, (float) material.intParameters[1]);
        screenColor = floor(screenColor * (levels - 1.0) + 0.5) / (levels - 1.0);
    }
    
    output.fullScreen = float4(screenColor, 1);
    
    return output;
}