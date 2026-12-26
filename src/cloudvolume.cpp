// cloudvolume (2026-12-27): clouds with a body, lit by the sun through it.
//
// A map of the whole sky above the horizon (a paraboloid: the zenith in the middle, the horizon the unit circle, where it
// is finest) holds what a march through the cloud layer found: how much of the sun reaches what is seen, how high in the
// cloud that is, how far away, and how solid. The colours are given when it is drawn, so a sunset does not wait for it.
// A sixty-fourth of the next map is marched each frame, from one moment's wind; the sky shows the two maps before it,
// one fading into the other, each moved along the wind to where it would be now. Looking round costs nothing more, and
// the march's cost does not depend on the screen.
//
// The shape: the cover is the noise the cumulus style reads, at the same sizes and wind, so the shade on the land
// (land.cpp) is these clouds'. Where the noise stands over the threshold a column rises from a flat base, higher the more
// it stands over it, and round puffs from a small 3D noise carve its sides and top. The bright rim toward the sun and the
// erosion of the edges about the detail's mean when drawn follow WarcraftXL's clouds by iThorgrim, by way of the Benilla
// forks.
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>

#include "cloudvolume.h"
#include "clouds.h"
#include "common.h"
#include "config.h"
#include "shadercache.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
    constexpr int kMap = 1536, kSide = 8, kTiles = kSide * kSide, kTile = kMap / kSide;

    const char* kMarchHlsl = R"HLSL(
sampler2D sNoise : register(s0);
sampler3D sPuffs : register(s1);  // tiling: r round puffs at three sizes, g finer ones
float4 gL0  : register(c0);    // the billows' and the cover's layers: xy offset, z 1 / size
float4 gL1  : register(c1);
float4 gL3  : register(c2);
float4 gC   : register(c3);    // the base's height, the layer's thickness, the cover, 1 / the edge
float4 gSun : register(c4);    // to the sun
float4 gP3  : register(c5);    // the puffs: xy the offset, z 1 / their period in yards
float Column(float2 p, float lod)
{
    float a = tex2Dlod(sNoise, float4(p * gL0.z + gL0.xy, 0, lod)).r;
    float b = tex2Dlod(sNoise, float4(p * gL1.z + gL1.xy, 0, lod)).g;
    float big = tex2Dlod(sNoise, float4(p * gL3.z + gL3.xy, 0, 0)).a;
    float over = a * 0.62 + b * 0.38 - (1.0 - max(0.0, gC.z + (big - 0.5) * 0.6));
    return saturate(over * 1.7);            // 0..1: how far inside the cover it is
}
float Density(float2 p, float h, float col)
{
    // A dome over the cover: thick in its middle, thin at its rim, flat below. The puffs carve it, more so high up.
    float3 q = float3(p * gP3.z + gP3.xy, h * gC.y * gP3.z);
    float  puff = tex3Dlod(sPuffs, float4(q, 0)).r;
    float  fine = tex3Dlod(sPuffs, float4(q * 3.7, 0)).g;
    float  top = sqrt(col);
    float  d = saturate(col * 2.2) * smoothstep(0.0, 0.14, h) * (1.0 - smoothstep(top * 0.35, top * 1.05 + 0.05, h));
    float  bite = (1.0 - puff) * lerp(0.62, 0.92, saturate(h * 1.5)) + (1.0 - fine) * 0.14;
    return saturate((d - bite) / max(1.0 - bite, 0.15) * 1.5);
}
float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float2 q = uv * 2.0 - 1.0;
    float  r2 = dot(q, q);
    [branch] if (r2 > 1.03)
        return 0.0;
    float3 dir = float3(2.0 * q, 1.0 - r2) / (1.0 + r2);
    float  dz  = max(dir.z + 0.045, 0.045);   // the layer bends down to the horizon
    float  t0  = gC.x / dz, t1 = (gC.x + gC.y) / dz;
    t1 = min(t1, t0 + gC.y * 5.0);
    const int N = 44;
    float  stp = (t1 - t0) / N;
    float  jit = 0.5 + 0.22 * (frac(52.9829189 * frac(dot(uv * 1536.0, float2(0.06711056, 0.00583715)))) - 0.5);
    float  trans = 1.0, light = 0.0, high = 0.0, seen = 0.0, dist = 0.0;
    float3 ss = gSun.xyz / max(gSun.z, 0.25) * (gC.y * 0.16);
    [loop] for (int i = 0; i < N; ++i)
    {
        float t = t0 + (i + jit) * stp;
        float h = (t * dz - gC.x) / gC.y;
        float2 p = dir.xy * t;
        [branch] if (trans > 0.02)
        {
            float col = Column(p, 3.0);
            [branch] if (col > 0.0 && h < sqrt(col) + 0.08)
            {
                float den = Density(p, h, col);
                [branch] if (den > 0.003)
                {
                    float through = 0.0;
                    [unroll] for (int k = 1; k <= 4; ++k)
                    {
                        float3 o = ss * (k * k * 0.42);
                        float  hh = h + o.z / gC.y;
                        float  cc = Column(p + o.xy, 3.0);
                        float  pf = tex3Dlod(sPuffs, float4((p + o.xy) * gP3.z + gP3.xy, hh * gC.y * gP3.z, 0)).r;
                        through += saturate((saturate(cc * 2.2) * (1.0 - smoothstep(sqrt(cc) * 0.35, sqrt(cc) * 1.05 + 0.05, hh)) - (1.0 - pf) * 0.8) * 2.5) *
                                   (0.35 + 0.35 * k);
                    }
                    float sunny = max(exp(-1.35 * through), 0.55 * exp(-0.35 * through));
                    float a = 1.0 - exp(-den * stp * 0.018);
                    light += trans * a * sunny;
                    high  += trans * a * saturate(h * 1.3 + 0.15);
                    dist  += trans * a * t;
                    seen  += trans * a;
                    trans *= 1.0 - a;
                }
            }
        }
    }
    float k = 1.0 / max(seen, 1e-4);
    return float4(light * k, high * k, saturate(dist * k / 20000.0), saturate(seen * 1.02));
}
)HLSL";

    const char* kDrawHlsl = R"HLSL(
sampler2D sA : register(s0);
sampler2D sB : register(s1);
sampler2D sNoise : register(s2);
float4 gInv0 : register(c0);
float4 gInv1 : register(c1);
float4 gInv2 : register(c2);
float4 gInv3 : register(c3);
float4 gSun   : register(c4);   // to the sun; w the opacity
float4 gLit   : register(c5);   // w how far B has faded in
float4 gShade : register(c6);   // w the rain
float4 gHaze  : register(c7);   // the horizon's colour, w 1 / the yards
float4 gMove  : register(c8);   // what the wind has moved each map since, yards over the base's height
float4 gM     : register(c9);   // x the horizon's sine, y 1 / the detail's size (over the height), zw its offset
float4 Map(sampler2D s, float2 p)
{
    // p: the point on the layer's base over its height; back to the direction it is seen in, and to the map.
    float r = length(p);
    float z = 1.0 / sqrt(1.0 + r * r);
    float up = max(z - 0.045 * (1.0 - z), 0.0);
    float3 d = normalize(float3(p * z, up));
    return tex2Dlod(s, float4(d.xy / (1.0 + d.z) * 0.5 + 0.5, 0, 0));
}
float4 main(float2 uv : TEXCOORD0) : COLOR
{
    float4 h = (uv.x * 2.0 - 1.0) * gInv0 + (1.0 - uv.y * 2.0) * gInv1 + 0.5 * gInv2 + gInv3;
    float3 d = normalize(h.xyz / h.w);
    float  fade = smoothstep(0.0, gM.x, d.z);
    [branch] if (fade <= 0.0)
        return 0.0;
    // Where this line meets the layer; near the horizon the wind's move there would be less than a texel: left out.
    float2 q = d.xy / (1.0 + d.z);
    float  near = smoothstep(0.06, 0.16, d.z);
    float  dz = max(d.z, 0.05);
    float2 mv = near / (1.0 + d.z) * dz;
    float2 ua = (q + (gMove.xy - d.xy * dot(gMove.xy, d.xy) * 0.5) * mv) * 0.5 + 0.5;
    float2 ub = (q + (gMove.zw - d.xy * dot(gMove.zw, d.xy) * 0.5) * mv) * 0.5 + 0.5;
    float4 m = lerp(tex2Dlod(sA, float4(ua, 0, 0)), tex2Dlod(sB, float4(ub, 0, 0)), gLit.w);
    [branch] if (m.a < 0.004)
        return 0.0;
    // The edges eaten finer than the map holds, about the detail's mean: the cover stays what it was.
    float2 p = d.xy / dz * gM.y + gM.zw;
    float  n = tex2D(sNoise, p).g * 0.6 + tex2D(sNoise, p * 2.7).b * 0.4;
    float  a = saturate(m.a + (n - 0.5) * 0.75 * m.a * (1.0 - m.a) * 2.0 * near);
    a = smoothstep(0.02, 0.92, a);
    float  sun = saturate(m.r * (0.93 + 0.14 * n));
    float3 col = lerp(gShade.rgb * (0.80 + 0.35 * m.g), gLit.rgb, sun);
    // Toward the sun: through the thin parts, and a bright rim round the thick ones.
    float  c = saturate(dot(d, gSun.xyz));
    float  c2 = c * c, c8 = c2 * c2; c8 *= c8;
    float  rim = a * (1.0 - a) * 4.0;
    col += gLit.rgb * (c8 * (0.55 * rim + 0.25 * (1.0 - a)) + c2 * 0.10 * sun) * (1.0 - gShade.w);
    float  hz = saturate(m.b * 20000.0 * gHaze.w);
    hz *= hz;
    col = lerp(col, gHaze.rgb, hz * 0.8);
    col *= 1.0 - gShade.w * (0.22 + 0.30 * (1.0 - sun));
    col = col / max(1.0, max(col.r, max(col.g, col.b)));
    a *= gSun.w * fade * (1.0 - hz * 0.5);
    return float4(col * a, a);
}
)HLSL";

    template <typename T> void SafeRelease(T*& p)
    {
        if (p) { p->lpVtbl->Release(p); p = nullptr; }
    }

    struct Map
    {
        IDirect3DTexture9* tex = nullptr;
        double at[2] = {};    // the camera less the wind when it was begun
        float  layer[3][4] = {};
    };
    Map    g_maps[3];         // shown first, shown next, being made
    int    g_tile = -1;       // the next part; -1: nothing made yet
    bool   g_tried = false, g_failed = false;
    double g_lastAt[2] = {};
    IDirect3DPixelShader9* g_march = nullptr;
    IDirect3DVolumeTexture9* g_puffs = nullptr;
    constexpr int kPuffs = 64;
    constexpr double kPuffSpan = 2300.0;   // yards the puffs repeat over
    std::vector<uint8_t> g_puffBits;       // A8L8: fine, puffs
    std::atomic<int> g_puffState{ 0 };     // 0 not asked, 1 being made, 2 made

    float PuffHash(int x, int y, int z, int n, uint32_t salt)
    {
        uint32_t h = static_cast<uint32_t>(((x % n) + n) % n) * 73856093u ^ static_cast<uint32_t>(((y % n) + n) % n) * 19349663u ^
                     static_cast<uint32_t>(((z % n) + n) % n) * 83492791u ^ salt * 2654435761u;
        h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
        return (h & 0xFFFFFF) / 16777216.0f;
    }

    // 1 at the middle of a round cell, 0 between them; n cells a side, tiling.
    float Puff(float x, float y, float z, int n, uint32_t salt)
    {
        x *= n; y *= n; z *= n;
        const int ix = static_cast<int>(floorf(x)), iy = static_cast<int>(floorf(y)), iz = static_cast<int>(floorf(z));
        float best = 4.0f;
        for (int k = -1; k <= 1; ++k)
            for (int j = -1; j <= 1; ++j)
                for (int i = -1; i <= 1; ++i)
                {
                    const float dx = ix + i + PuffHash(ix + i, iy + j, iz + k, n, salt) - x;
                    const float dy = iy + j + PuffHash(ix + i, iy + j, iz + k, n, salt + 1) - y;
                    const float dz = iz + k + PuffHash(ix + i, iy + j, iz + k, n, salt + 2) - z;
                    best = (std::min)(best, dx * dx + dy * dy + dz * dz);
                }
        return (std::max)(1.0f - sqrtf(best), 0.0f);
    }

    DWORD WINAPI BuildPuffs(void*)
    {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        const double t = Now();
        g_puffBits.resize(static_cast<size_t>(kPuffs) * kPuffs * kPuffs * 2);
        std::vector<float> v(g_puffBits.size());
        float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
        size_t o = 0;
        for (int z = 0; z < kPuffs; ++z)
            for (int y = 0; y < kPuffs; ++y)
                for (int x = 0; x < kPuffs; ++x, o += 2)
                {
                    const float u = (x + 0.5f) / kPuffs, w = (y + 0.5f) / kPuffs, s = (z + 0.5f) / kPuffs;
                    v[o] = Puff(u, w, s, 5, 1) * 0.60f + Puff(u, w, s, 10, 7) * 0.27f + Puff(u, w, s, 20, 13) * 0.13f;
                    v[o + 1] = Puff(u, w, s, 8, 19) * 0.62f + Puff(u, w, s, 16, 29) * 0.38f;
                    for (int c = 0; c < 2; ++c)
                    {
                        lo[c] = (std::min)(lo[c], v[o + c]);
                        hi[c] = (std::max)(hi[c], v[o + c]);
                    }
                }
        for (size_t i = 0; i < v.size(); ++i)
            g_puffBits[i] = static_cast<uint8_t>((v[i] - lo[i & 1]) / (hi[i & 1] - lo[i & 1]) * 255.0f + 0.5f);
        Log("clouds: the volumetric clouds' puffs made in %.0f ms", (Now() - t) * 1000.0);
        g_puffState = 2;
        return 0;
    }

    bool MakePuffs(IDirect3DDevice9* dev)
    {
        int none = 0;
        if (g_puffState.compare_exchange_strong(none, 1))
        {
            if (HANDLE t = CreateThread(nullptr, 0, BuildPuffs, nullptr, 0, nullptr))
                CloseHandle(t);
            else
                BuildPuffs(nullptr);
        }
        if (g_puffState != 2)
            return false;
        if (FAILED(dev->lpVtbl->CreateVolumeTexture(dev, kPuffs, kPuffs, kPuffs, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_puffs, nullptr)))
            return false;
        D3DLOCKED_BOX b;
        if (FAILED(g_puffs->lpVtbl->LockBox(g_puffs, 0, &b, nullptr, 0)))
        {
            SafeRelease(g_puffs);
            return false;
        }
        const uint8_t* s = g_puffBits.data();
        for (int z = 0; z < kPuffs; ++z)
            for (int y = 0; y < kPuffs; ++y)
            {
                uint8_t* d = static_cast<uint8_t*>(b.pBits) + z * b.SlicePitch + y * b.RowPitch;
                for (int x = 0; x < kPuffs; ++x, s += 2, d += 4)
                {
                    d[0] = 0; d[1] = s[1]; d[2] = s[0]; d[3] = 255;
                }
            }
        g_puffs->lpVtbl->UnlockBox(g_puffs, 0);
        return true;
    }
    IDirect3DPixelShader9* g_draw = nullptr;
    unsigned g_full = 0;

    IDirect3DPixelShader9* Make(IDirect3DDevice9* dev, const char* src, const char* name)
    {
        auto compile = reinterpret_cast<PFN_D3DCompile>(CompilerProc("D3DCompile"));
        OgBlob* code = nullptr;
        OgBlob* errs = nullptr;
        IDirect3DPixelShader9* out = nullptr;
        if (compile && SUCCEEDED(compile(src, strlen(src), name, nullptr, nullptr, "main", "ps_3_0", 0, 0, &code, &errs)) && code)
            dev->lpVtbl->CreatePixelShader(dev, static_cast<const DWORD*>(code->lpVtbl->GetBufferPointer(code)), &out);
        else
            Log("clouds: %s failed to compile: %s", name,
                errs ? static_cast<const char*>(errs->lpVtbl->GetBufferPointer(errs)) : "(no message)");
        if (code) code->lpVtbl->Release(code);
        if (errs) errs->lpVtbl->Release(errs);
        return out;
    }

    bool Ensure(IDirect3DDevice9* dev)
    {
        if (g_tried)
            return !g_failed;
        g_tried = true;
        g_march = Make(dev, kMarchHlsl, "cloudvolume_march_ps");
        g_draw  = Make(dev, kDrawHlsl, "cloudvolume_ps");
        bool ok = g_march && g_draw;
        for (Map& m : g_maps)
            ok = ok && SUCCEEDED(dev->lpVtbl->CreateTexture(dev, kMap, kMap, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8,
                                                            D3DPOOL_DEFAULT, &m.tex, nullptr));
        g_failed = !ok;
        Log("clouds: the volumetric clouds' maps %s", ok ? "made" : "could not be made");
        return ok;
    }

    struct Vertex { float x, y, z, u, v; };

    // Parts from..to of the map being made.
    void March(IDirect3DDevice9* dev, IDirect3DVertexShader9* vs, const CloudCoverNow& cover, const CloudVolumeLook& look,
               int from, int to)
    {
        auto* d = dev->lpVtbl;
        Map& m = g_maps[2];
        IDirect3DSurface9 *rt = nullptr, *ds = nullptr, *mine = nullptr;
        d->GetRenderTarget(dev, 0, &rt);
        d->GetDepthStencilSurface(dev, &ds);
        D3DVIEWPORT9 vp;
        d->GetViewport(dev, &vp);
        DWORD mask = 0, blend = 0;
        d->GetRenderState(dev, D3DRS_COLORWRITEENABLE, &mask);
        d->GetRenderState(dev, D3DRS_ALPHABLENDENABLE, &blend);
        if (SUCCEEDED(m.tex->lpVtbl->GetSurfaceLevel(m.tex, 0, &mine)))
        {
            d->SetTexture(dev, 1, reinterpret_cast<IDirect3DBaseTexture9*>(g_puffs));
            for (D3DSAMPLERSTATETYPE a : { D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_ADDRESSW })
                d->SetSamplerState(dev, 1, a, D3DTADDRESS_WRAP);
            d->SetSamplerState(dev, 1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            d->SetSamplerState(dev, 1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            d->SetSamplerState(dev, 1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d->SetDepthStencilSurface(dev, nullptr);
            d->SetRenderTarget(dev, 0, mine);
            d->SetRenderState(dev, D3DRS_COLORWRITEENABLE, 0xF);
            d->SetRenderState(dev, D3DRS_ALPHABLENDENABLE, FALSE);
            d->SetTexture(dev, 0, reinterpret_cast<IDirect3DBaseTexture9*>(cover.noise));
            d->SetSamplerState(dev, 0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
            d->SetSamplerState(dev, 0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
            d->SetVertexShader(dev, vs);
            d->SetPixelShader(dev, g_march);
            float pc[6 * 4] = {};
            memcpy(pc, m.layer, 48);
            pc[12] = cover.height; pc[13] = look.thickness; pc[14] = cover.cover; pc[15] = 1.0f / cover.edge;
            memcpy(pc + 16, look.sun, 12);
            pc[18] = (std::max)(pc[18], 0.08f);
            for (int i = 0; i < 2; ++i)
                pc[20 + i] = static_cast<float>(m.at[i] / kPuffSpan - floor(m.at[i] / kPuffSpan));
            pc[22] = static_cast<float>(1.0 / kPuffSpan);
            d->SetPixelShaderConstantF(dev, 0, pc, 6);
            const float half[4] = { -1.0f / kMap, 1.0f / kMap, 0.0f, 0.0f };
            d->SetVertexShaderConstantF(dev, 0, half, 1);
            d->SetFVF(dev, D3DFVF_XYZ | D3DFVF_TEX1);
            for (int t = from; t < to; ++t)
            {
                const float s = 1.0f / kSide, u0 = (t % kSide) * s, v0 = (t / kSide) * s, u1 = u0 + s, v1 = v0 + s;
                const Vertex q[4] = { { u0 * 2 - 1, 1 - v0 * 2, 0, u0, v0 }, { u1 * 2 - 1, 1 - v0 * 2, 0, u1, v0 },
                                      { u0 * 2 - 1, 1 - v1 * 2, 0, u0, v1 }, { u1 * 2 - 1, 1 - v1 * 2, 0, u1, v1 } };
                d->DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, q, sizeof(Vertex));
            }
            mine->lpVtbl->Release(mine);
        }
        d->SetRenderTarget(dev, 0, rt);
        d->SetDepthStencilSurface(dev, ds);
        d->SetViewport(dev, &vp);
        d->SetRenderState(dev, D3DRS_COLORWRITEENABLE, mask);
        d->SetRenderState(dev, D3DRS_ALPHABLENDENABLE, blend);
        SafeRelease(rt);
        SafeRelease(ds);
    }

    void Begin(const CloudCoverNow& cover, const double at[2])
    {
        g_maps[2].at[0] = at[0];
        g_maps[2].at[1] = at[1];
        memcpy(g_maps[2].layer, cover.layer, sizeof(g_maps[2].layer));
        g_tile = 0;
    }

    void Turn()
    {
        const Map old = g_maps[0];
        g_maps[0] = g_maps[1];
        g_maps[1] = g_maps[2];
        g_maps[2] = old;
    }
}

bool CloudVolumeDraw(IDirect3DDevice9* dev, IDirect3DVertexShader9* vs, const D3DMATRIX& inv, const CloudCoverNow& cover,
                     const CloudVolumeLook& look, UINT w, UINT h, float quadZ)
{
    if (!cover.noise || !Ensure(dev) || (!g_puffs && !MakePuffs(dev)))
        return false;
    const double at[2] = { cover.at[0], cover.at[1] };
    const double jump = fabs(at[0] - g_lastAt[0]) + fabs(at[1] - g_lastAt[1]);
    g_lastAt[0] = at[0];
    g_lastAt[1] = at[1];
    if (g_tile < 0 || jump > 400.0)   // the first, or another place: all of it now
    {
        Begin(cover, at);
        March(dev, vs, cover, look, 0, kTiles);
        Turn();
        Begin(cover, at);
        March(dev, vs, cover, look, 0, kTiles);
        Turn();
        Begin(cover, at);
        ++g_full;
    }
    else
    {
        March(dev, vs, cover, look, g_tile, g_tile + 1);
        if (++g_tile >= kTiles)
        {
            Turn();
            Begin(cover, at);
        }
    }
    auto* d = dev->lpVtbl;
    IDirect3DTexture9* tex[3] = { g_maps[0].tex, g_maps[1].tex, cover.noise };
    for (DWORD s = 0; s < 3; ++s)
    {
        d->SetTexture(dev, s, reinterpret_cast<IDirect3DBaseTexture9*>(tex[s]));
        d->SetSamplerState(dev, s, D3DSAMP_ADDRESSU, s == 2 ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
        d->SetSamplerState(dev, s, D3DSAMP_ADDRESSV, s == 2 ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
        d->SetSamplerState(dev, s, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d->SetSamplerState(dev, s, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d->SetSamplerState(dev, s, D3DSAMP_MIPFILTER, s == 2 ? D3DTEXF_LINEAR : D3DTEXF_NONE);
        d->SetSamplerState(dev, s, D3DSAMP_SRGBTEXTURE, 0);
    }
    float pc[10 * 4] = {};
    memcpy(pc, &inv, 64);
    memcpy(pc + 16, look.sun, 12);
    pc[19] = look.opacity;
    memcpy(pc + 20, look.lit, 12);
    pc[23] = static_cast<float>(g_tile) / kTiles;
    memcpy(pc + 24, look.shade, 12);
    pc[27] = look.rain;
    memcpy(pc + 28, look.fog, 12);
    pc[31] = 1.0f / look.haze;
    for (int m = 0; m < 2; ++m)
        for (int i = 0; i < 2; ++i)
            pc[32 + m * 2 + i] = static_cast<float>((at[i] - g_maps[m].at[i]) / cover.height);
    pc[36] = look.horizon;
    pc[37] = cover.height * cover.layer[1][2] * 6.0f;
    pc[38] = static_cast<float>(cover.layer[1][0] * 6.0 - floor(cover.layer[1][0] * 6.0));
    pc[39] = static_cast<float>(cover.layer[1][1] * 6.0 - floor(cover.layer[1][1] * 6.0));
    d->SetRenderState(dev, D3DRS_SRCBLEND, D3DBLEND_ONE);
    d->SetRenderState(dev, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    d->SetVertexShader(dev, vs);
    d->SetPixelShader(dev, g_draw);
    d->SetPixelShaderConstantF(dev, 0, pc, 10);
    const float half[4] = { -1.0f / w, 1.0f / h, quadZ, 0.0f };
    d->SetVertexShaderConstantF(dev, 0, half, 1);
    d->SetFVF(dev, D3DFVF_XYZ | D3DFVF_TEX1);
    const Vertex q[4] = { { -1, 1, 0, 0, 0 }, { 1, 1, 0, 1, 0 }, { -1, -1, 0, 0, 1 }, { 1, -1, 0, 1, 1 } };
    d->DrawPrimitiveUP(dev, D3DPT_TRIANGLESTRIP, 2, q, sizeof(Vertex));
    d->SetTexture(dev, 1, nullptr);
    d->SetTexture(dev, 2, nullptr);
    return true;
}

void CloudVolumeForget() { g_tile = -1; }

void CloudVolumeReset()
{
    for (Map& m : g_maps)
        SafeRelease(m.tex);
    SafeRelease(g_march);
    SafeRelease(g_draw);
    SafeRelease(g_puffs);
    g_tried = g_failed = false;
    g_tile = -1;
}

void CloudVolumeStatus(char* out, int size)
{
    snprintf(out, size, "volumetric: part %d of %d, %u whole maps made", g_tile, kTiles, g_full);
}

void CloudVolumeShaderList()
{
    ShaderPrecompile("cloudvolume_march_ps", kMarchHlsl, "ps_3_0");
    ShaderPrecompile("cloudvolume_ps", kDrawHlsl, "ps_3_0");
}
