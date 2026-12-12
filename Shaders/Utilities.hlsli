#pragma once

float Random(float2 uv) {
    // expand the input to three components and scramble the values.
    float3 pixel3 = frac(float3(uv.xyx) * 0.1031);
 
    // mix the components to reduce repeating patterns.
    pixel3 += dot(pixel3, pixel3.yzx + 33.33);
 
    // combine the components and return the fractional part.
    return frac((pixel3.x + pixel3.y) * pixel3.z);
}