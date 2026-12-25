#pragma once

// The synthetic directional record is black in Source's light constants.
// Only the CSM variant evaluates its lit endpoint with the map sun color.
static constexpr char csmVertexLight[] = R"(
cbuffer Cascades : register(b2) {
    float4 csmSun : packoffset(c12);
    float4 csmParams : packoffset(c13);
};
float4 vertexLight(float4 data, int index, bool removeSun) {
    if (index == 27 + 5*csmParams.w) {
        if (removeSun) data.rgb = 0;
        else if (csmParams.z < 0) data.rgb = csmSun.rgb;
    }
    return data;
}
)";

// Apply visibility at the lightmap fetch or the model's directional light.
// Material tint, detail, ambient light and fog stay in the Source shader.
static constexpr char csmShader[] = R"(
cbuffer Cascades : register(b2) {
    row_major float4x4 csmMatrix[3];
    float4 csmSun;     // direct light in lightmap or model units, inverse size
    float4 csmParams;  // receiver bias, debug mode, source (-1 added sun, 1 legacy map), sun index
};
Texture2D<float> csmDepth[3] : register(t16);
SamplerComparisonState csmSampler : register(CSM_SAMPLER);

float4 sampleCascades(float4 position) {
    float visibility = 0, remaining = 1;
    float3 bands = 0;
    [unroll] for (int i=0; i<3; ++i) {
        float4 projected = mul(csmMatrix[i], position);
        float3 uv = projected.xyz / projected.w;
        float2 edge = min(uv.xy, 1-uv.xy);
        float blend = saturate((min(edge.x,edge.y)-2*csmSun.w)*20);
        [branch] if (remaining > 0 && blend > 0 && uv.z > 0 && uv.z < 1) {
            float weight = remaining * blend;
            float compare = uv.z - csmParams.x * (1+i);
            float lit = 0;
            [unroll] for (int j=0; j<4; ++j) {
                float2 tap = float2(j & 1,j >> 1)-0.5;
                lit += csmDepth[i].SampleCmpLevelZero(csmSampler,uv.xy + tap*csmSun.w,compare);
            }
            visibility += weight * lit * 0.25;
            bands[i] = weight;
            remaining -= weight;
        }
    }
    // Uncovered pixels keep the original light list. An added sun has
    // no contribution beyond the cascades, including in the edge fade.
    return float4(bands,visibility+(csmParams.z < 0 ? 0 : remaining));
}
// CompilePixelShaderLocalLights packs RGB in alternating registers
// and stores the fourth color across the first three W components.
float4 shadowLight(float4 data, int offset, float visibility) {
    if (offset == 2*csmParams.w)
        data.rgb = (csmParams.z < 0 ? csmSun.rgb : data.rgb) * visibility;
    if (csmParams.w == 3 && offset < 3)
        data.w = (csmParams.z < 0 ? csmSun[min(offset,2)] : data.w) * visibility;
    return data;
}
float4 shadowLightmap(float4 lm,float4 shadow) {
    if (csmParams.y == 4) return float4(lm.aaa * 3, lm.a);
    float3 direct = (csmParams.z > 0 ? lm.rgb : csmSun.rgb) * lm.a;
    return float4(max(0, lm.rgb - direct*(1-shadow.a)),lm.a);
}
)";
