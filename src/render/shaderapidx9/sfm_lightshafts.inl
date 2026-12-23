// Adapted from an0nymooose's Optifilm volumetricSinglePass.cpp.
// Retain this notice with the shader and the matrix inverse in sfm_frame.cpp.
/*
Copyright 2026 ficool2

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

// ---- shader ----
// SFM's constants keep their registers (c0..c40, s0..s3), ours go above them:
//   c41-44 world to light texture, c45-48 view proj, c49-52 inverse view proj (rows), c53-58 clip planes in world space
//   c59 plane normal + first plane offset, c60 plane step + count, c61 viewport x, y, 2/w, 2/h
//   c62 randrot uv change per pixel (x, y) + 1/depth texture size, s4 scene depth (INTZ)
static const char* kPS = R"HLSL(
float4 c0 : register(c0);  float4 c1 : register(c1);  float4 c2 : register(c2);
float4 c13 : register(c13); float4 c14 : register(c14); float4 c28 : register(c28); float4 c30 : register(c30);
float4 c31 : register(c31); float4 c33 : register(c33); float4 c35 : register(c35); float4 c36 : register(c36);
float4 c37 : register(c37); float4 c38 : register(c38); float4 c39 : register(c39); float4 c40 : register(c40);
float4 w2t[4] : register(c41); float4 ivp[4] : register(c49);
float4 clipW[6] : register(c53); float4 plane : register(c59); float4 steps : register(c60);
float4 view : register(c61); float4 px : register(c62);
sampler2D cookieS : register(s0); sampler2D shadowS : register(s1); sampler2D randS : register(s2);
sampler2D noiseS : register(s3); sampler2D depthS : register(s4);

float4 Xf4(float4 r0, float4 r1, float4 r2, float4 r3, float4 p) { return float4(dot(r0, p), dot(r1, p), dot(r2, p), dot(r3, p)); }

// world point on the pixel's ray at depth 0 + the direction to depth 1
void Ray(float2 ndc, out float3 o, out float3 d)
{
    float4 a = Xf4(ivp[0], ivp[1], ivp[2], ivp[3], float4(ndc, 0, 1));
    float4 b = Xf4(ivp[0], ivp[1], ivp[2], ivp[3], float4(ndc, 1, 1));
    o = a.xyz / a.w;
    d = b.xyz / b.w - o;
}

// light texture uv of plane dk on a ray, for the texture gradients (what the GPU would get between neighbour pixels)
float2 LightUV(float3 o, float3 d, float dk)
{
    float3 w = o + d * ((dk - dot(plane.xyz, o)) / dot(plane.xyz, d));
    float4 t = Xf4(w2t[0], w2t[1], w2t[2], w2t[3], float4(w, 1));
    return t.xy / t.w;
}

float4 main(float2 vpos : VPOS) : COLOR
{
    // d3d9: pixel i's center is at window coordinate i
    float2 ndc = float2((vpos.x - view.x) * view.z - 1, 1 - (vpos.y - view.y) * view.w);
    float3 o, d, ox, dx, oy, dy;
    Ray(ndc, o, d);
    Ray(ndc + float2(view.z, 0), ox, dx);
    Ray(ndc - float2(0, view.w), oy, dy);

    // ray range inside the 6 clip planes, between the near and far plane and in front of the scene (= the depth test)
    float t0 = 0, t1 = 1;
    for (int i = 0; i < 6; i++)
    {
        float a = dot(clipW[i].xyz, o) + clipW[i].w, b = dot(clipW[i].xyz, d);
        if (b > 0) t0 = max(t0, -a / b);
        else if (b < 0) t1 = min(t1, -a / b);
        else if (a < 0) t1 = -1;
    }
    float z = tex2Dlod(depthS, float4((vpos + 0.5) * px.zw, 0, 0)).r;
    float4 s = Xf4(ivp[0], ivp[1], ivp[2], ivp[3], float4(ndc, z, 1));
    t1 = min(t1, dot(s.xyz / s.w - o, d) / dot(d, d));
    if (t0 > t1) discard;

    // plane k = where dot(n, x) = first + k * step, as a range of k along the ray
    float nd = dot(plane.xyz, d), no = dot(plane.xyz, o);
    if (abs(nd) < 1e-9) discard;
    float ka = (no + nd * t0 - plane.w) / steps.x, kb = (no + nd * t1 - plane.w) / steps.x;
    float k0 = max(0, ceil(min(ka, kb))), k1 = min(steps.y - 1, floor(max(ka, kb)));
    if (k0 > k1) discard;

#ifdef SHADOWS
    // the random rotation only depends on the pixel
    float2 ruv = (ndc * 0.5 + 0.5) * c31.xy + c2.zw;
    float2 rot = (tex2Dgrad(randS, ruv, float2(px.x, 0), float2(0, px.y)).xy * 2 - 1) * (c2.x + c2.x);
    float2 rotY = float2(-rot.y, rot.x);
#endif
    float3 sum = 0;
    [loop] for (float k = k0; k <= k1; k++)
    {
        float dk = plane.w + k * steps.x;
        float3 W = o + d * ((dk - no) / nd);
        float4 T = Xf4(w2t[0], w2t[1], w2t[2], w2t[3], float4(W, 1));
        float it = 1 / T.w;
        float3 P = T.xyz * it;
        float2 gx = LightUV(ox, dx, dk) - P.xy, gy = LightUV(oy, dy, dk) - P.xy;

        // uberlight shape
        float uber = 1;
#ifdef UBER
        float4 w1 = float4(W, 1);
        float lx = dot(w1, c39), ly = dot(w1, c40), lz = dot(w1, c38);
        float2 zw = float2(lx, ly) * (1 / lz) - c36.xy;
        float4 q = abs(zw.xxyy) * c37.zwxy;
        float s1 = pow(pow(q.x, c36.z) + pow(q.z, c36.z), c36.w);
        float s2 = pow(pow(q.y, c36.z) + pow(q.w, c36.z), c36.w);
        float u0 = s1 * c37.x * c37.z;
        float den = s2 * c37.y * c37.w - u0;
        float3 e = saturate(float3((1 - u0) * (1 / den), (lz - c33.y) * c35.y, (lz - c33.z) * c35.z));
        float3 ee = e * e;
        float3 tt = 3 - 2 * e;
        uber = (1 - ee.x * tt.x) * (ee.y * tt.y) * (1 - ee.z * tt.z);
#endif
        float3 D = c14.xyz - W;
        float dist2 = dot(D, D);
        float rs = rsqrt(dist2);
        float atten = saturate(dot(c13.xyz, float3(1, rs, 1 / dist2)));
        float dist = 1 / rs;
        float front = -T.w >= 0 ? 0 : 1;
        float3 col = tex2Dgrad(cookieS, P.xy, gx, gy).xyz * front * c28.xyz;
#ifdef SHADOWS
        float sz = T.z * it - 0.99998999 >= 0 ? 0.99998999 : P.z;
        float2 suv = float2(dot(rot, float2(0.8806, 0.343)), dot(rotY, float2(0.8806, 0.343))) + P.xy;
        float sh = tex2Dlod(shadowS, float4(suv, sz, 0)).x;
        float ss = saturate(sh);
        float shAtt = c2.y * (1 - ss) + ss;
        col *= saturate(atten * (sh - shAtt) + shAtt);
#endif
        col *= atten * saturate(1 + c28.w);
        col *= saturate((dist - c13.w) * (1 / (-0.4 * c13.w)));
        col *= uber;
        col *= c0.y;
        float n1 = tex2Dgrad(noiseS, P.xy + c1.xy, gx, gy).x;
        float n2 = tex2Dgrad(noiseS, P.xy + c1.zw, gx, gy).y;
        col *= c0.x * (n1 * n2 - 1) + 1;
        sum += col * c30.x * 0.005;
    }
    return float4(sum, 1);
}
)HLSL";

static const char* kVS = "float4 main(float4 p : POSITION) : POSITION { return p; }";

