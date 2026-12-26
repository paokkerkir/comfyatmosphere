// depth: a depth buffer the shaders can read.
//
// Volumetric light needs to know, for every pixel, how far the view ray travels through the fog before
// it hits something: the scene's depth. D3D9 depth buffers cannot be sampled, but the driver-level
// INTZ format is a depth-stencil (24-bit depth, 8-bit stencil) that is ALSO a texture, and DXVK supports
// it. So the client's depth buffer is swapped for an INTZ one of the same size: the client draws into it
// exactly as before, and afterwards the pass can read it.
//
// The swap: at BeginScene, and whenever the client binds a depth surface, a client D24S8-style surface is
// replaced by an INTZ texture's surface of the same size (made once per client surface, kept in a small
// map). Every INTZ texture is released before Reset.
//
// A multisampled client surface (anti-aliasing on, gxMultisample above 1) cannot become a texture: a
// texture cannot be multisampled, and the depth buffer must match the render target's sample count. It is
// swapped for a multisampled INTZ SURFACE instead, which the client draws into, and when the world ends
// StretchRect resolves that into a plain INTZ texture of the same size. DXVK takes a StretchRect between
// two surfaces of the same format as a Vulkan depth resolve. It refuses a depth StretchRect inside a scene,
// so the scene is ended for it and begun again. When a texture destination is rejected, try RESZ on
// adapters that expose it (AMD on DXVK 3.2.1). Water uses the same resolve before its first draw.
//
// NOTES.md deferred this as the risky part of the work; it is behind [depth] enabled so it can be
// switched off with F11 if it ever misbehaves.

#define CINTERFACE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <d3d9.h>

#include "common.h"
#include "config.h"
#include "depth.h"
#include "vkresolve.h"

namespace
{
    const D3DFORMAT kINTZ = static_cast<D3DFORMAT>(MAKEFOURCC('I', 'N', 'T', 'Z'));

    struct Swap
    {
        IDirect3DSurface9* client = nullptr;   // retained until the original binding can be restored
        // Its size and sample count, so a new surface that reuses a freed address is caught.
        UINT               w = 0, h = 0;
        D3DMULTISAMPLE_TYPE ms = D3DMULTISAMPLE_NONE;
        IDirect3DTexture9* tex    = nullptr;   // what the light reads
        IDirect3DSurface9* surf   = nullptr;   // tex's level 0
        IDirect3DSurface9* msaa   = nullptr;   // for a multisampled client surface: what the client draws into,
                                               // resolved into surf when the world ends. Null otherwise
        D3DFORMAT          drawFormat = kINTZ;
        DWORD              quality = 0;        // the client surface's multisample quality
        // A stealthed unit's scratch (DepthScratchBegin): the same size, format and samples as Bound().
        IDirect3DTexture9* scratchTex = nullptr;
        IDirect3DSurface9* scratch    = nullptr;
        bool               scratchFailed = false;
        unsigned           resolveFailures = 0;
        DWORD              lastFailure = 0;
        DWORD              used   = 0;         // GetTickCount when the client last bound it
        IDirect3DSurface9* Bound() const { return msaa ? msaa : surf; }
    };

    constexpr int kMaxSwaps = 8;
    Swap  g_swaps[kMaxSwaps];
    int   g_swapCount = 0;
    bool  g_checked   = false;
    bool  g_supported = false;
    bool  g_reszSupported = false;
    bool  g_preferResz = false;
    bool  g_preferVk = false;
    bool  g_logNext   = false;
    IDirect3DTexture9* g_worldTex = nullptr;   // not referenced separately: owned by g_swaps
    Swap* g_scratchFrom = nullptr;              // the swap whose scratch is bound (DepthScratchBegin)

    // A client surface that could not be swapped, so it is not tried (and logged) again at every
    // BeginScene and every bind.
    IDirect3DSurface9* g_refused = nullptr;
    D3DSURFACE_DESC    g_refusedDesc = {};
    DWORD              g_refusedAt = 0;

    template <typename T> void SafeRelease(T*& p)
    {
        if (p) { p->lpVtbl->Release(p); p = nullptr; }
    }

    // Frees the stand-ins the client has not bound for 3 seconds. The client makes new depth surfaces when
    // the window changes size, often with no Reset. Release the retained original at the same time.
    // Measured on 2026-09-25: three size changes without a Reset, and each left its
    // stand-ins behind (at 4x and 2560x1440, some 75 MB of video memory each), until kMaxSwaps ran out and
    // new surfaces went without one. The client binds a live depth surface every frame. A stand-in still
    // bound when freed is safe: the device holds its own reference.
    void PruneSwaps()
    {
        static DWORD lastPrune = 0;
        const DWORD now = GetTickCount();
        if (now - lastPrune < 1000)
            return;
        lastPrune = now;
        for (int i = 0; i < g_swapCount;)
        {
            Swap& s = g_swaps[i];
            if (now - s.used > 3000)
            {
                Log("depth: freed the stand-in for client depth %p (%ux%u), not bound for 3 seconds", s.client, s.w, s.h);
                if (g_worldTex == s.tex)
                    g_worldTex = nullptr;
                SafeRelease(s.scratch);
                SafeRelease(s.scratchTex);
                SafeRelease(s.msaa);
                SafeRelease(s.surf);
                SafeRelease(s.tex);
                SafeRelease(s.client);
                s = g_swaps[--g_swapCount];
                g_swaps[g_swapCount] = Swap();
            }
            else
            {
                ++i;
            }
        }
    }

    bool CheckSupport(IDirect3DDevice9* dev)
    {
        if (g_checked)
            return g_supported;

        IDirect3D9* d3d = nullptr;
        D3DDISPLAYMODE mode = {};
        D3DDEVICE_CREATION_PARAMETERS cp = {};
        if (FAILED(dev->lpVtbl->GetDirect3D(dev, &d3d)) || !d3d)
            return false;
        if (FAILED(dev->lpVtbl->GetCreationParameters(dev, &cp)) || FAILED(dev->lpVtbl->GetDisplayMode(dev, 0, &mode)))
        {
            SafeRelease(d3d);
            return false;
        }
        g_checked = true;
        constexpr D3DFORMAT resz = static_cast<D3DFORMAT>(MAKEFOURCC('R', 'E', 'S', 'Z'));
        D3DADAPTER_IDENTIFIER9 adapter = {};
        g_reszSupported = SUCCEEDED(d3d->lpVtbl->GetAdapterIdentifier(d3d, cp.AdapterOrdinal, 0, &adapter)) &&
            adapter.VendorId == 0x1002 && SUCCEEDED(d3d->lpVtbl->CheckDeviceFormat(d3d, cp.AdapterOrdinal,
                cp.DeviceType, mode.Format, D3DUSAGE_RENDERTARGET, D3DRTYPE_SURFACE, resz));
        Log("depth: AMD RESZ fallback %s", g_reszSupported ? "available" : "unavailable");
        const HRESULT hr = d3d->lpVtbl->CheckDeviceFormat(d3d, cp.AdapterOrdinal, cp.DeviceType, mode.Format,
                                                          D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_TEXTURE, kINTZ);
        d3d->lpVtbl->Release(d3d);
        g_supported = SUCCEEDED(hr);
        Log("depth: INTZ %s (hr=0x%08X)", g_supported ? "supported" : "NOT supported, depth stays unreadable", hr);
        return g_supported;
    }

    bool IsOurs(IDirect3DSurface9* s)
    {
        for (int i = 0; i < g_swapCount; ++i)
            if (g_swaps[i].Bound() == s)
                return true;
        return false;
    }

    Swap* Find(IDirect3DSurface9* client)
    {
        for (int i = 0; i < g_swapCount; ++i)
            if (g_swaps[i].client == client)
                return &g_swaps[i];
        return nullptr;
    }

    // The INTZ stand-in for a client surface, made on first sight. Null when it cannot or should not be.
    Swap* ForClient(IDirect3DDevice9* dev, IDirect3DSurface9* client)
    {
        for (int i = 0; i < g_swapCount; ++i)
            if (client && g_swaps[i].scratch == client)
                return nullptr;
        if (!client || IsOurs(client))
            return nullptr;
        D3DSURFACE_DESC desc = {};
        if (FAILED(client->lpVtbl->GetDesc(client, &desc)))
            return nullptr;
        if (Swap* s = Find(client))
        {
            if (s->w == desc.Width && s->h == desc.Height && s->ms == desc.MultiSampleType &&
                s->quality == desc.MultiSampleQuality)
            {
                s->used = GetTickCount();
                return s;
            }
            // Same address, different surface: the old one was freed. Rebuild in place.
            if (g_worldTex == s->tex)
                g_worldTex = nullptr;
            SafeRelease(s->scratch);
            SafeRelease(s->scratchTex);
            SafeRelease(s->msaa);
            SafeRelease(s->surf);
            SafeRelease(s->tex);
            SafeRelease(s->client);
            *s = g_swaps[--g_swapCount];
            g_swaps[g_swapCount] = Swap();
        }
        if (client == g_refused && desc.Width == g_refusedDesc.Width && desc.Height == g_refusedDesc.Height &&
            desc.MultiSampleType == g_refusedDesc.MultiSampleType &&
            desc.MultiSampleQuality == g_refusedDesc.MultiSampleQuality && GetTickCount() - g_refusedAt < 3000)
            return nullptr;
        if (g_swapCount >= kMaxSwaps || !CheckSupport(dev))
            return nullptr;

        const bool multisampled = desc.MultiSampleType != D3DMULTISAMPLE_NONE;
        Swap s;
        s.client = client;
        s.w = desc.Width; s.h = desc.Height; s.ms = desc.MultiSampleType; s.quality = desc.MultiSampleQuality;
        s.used = GetTickCount();
        HRESULT hr = dev->lpVtbl->CreateTexture(dev, desc.Width, desc.Height, 1, D3DUSAGE_DEPTHSTENCIL, kINTZ,
                                                D3DPOOL_DEFAULT, &s.tex, nullptr);
        if (SUCCEEDED(hr))
            hr = s.tex->lpVtbl->GetSurfaceLevel(s.tex, 0, &s.surf);
        if (SUCCEEDED(hr) && multisampled)
        {
            hr = dev->lpVtbl->CreateDepthStencilSurface(dev, desc.Width, desc.Height, kINTZ, desc.MultiSampleType,
                                                        desc.MultiSampleQuality, FALSE, &s.msaa, nullptr);
            // DXVK can expose INTZ textures but reject multisampled INTZ surfaces.
            // D24S8 shares the Vulkan depth/stencil format of the INTZ destination.
            if (FAILED(hr) && g_cfg.depth.dxvkResolve)
            {
                s.drawFormat = D3DFMT_D24S8;
                hr = dev->lpVtbl->CreateDepthStencilSurface(dev, s.w, s.h, s.drawFormat, s.ms,
                                                            s.quality, FALSE, &s.msaa, nullptr);
            }
        }
        if (FAILED(hr))
        {
            Log("depth: could not create an INTZ %ux%u stand-in for %p (multisample %d, hr=0x%08X): depth stays unreadable",
                desc.Width, desc.Height, client, static_cast<int>(desc.MultiSampleType), hr);
            SafeRelease(s.msaa);
            SafeRelease(s.surf);
            SafeRelease(s.tex);
            g_refused = client;
            g_refusedDesc = desc;
            g_refusedAt = GetTickCount();
            return nullptr;
        }
        // The addon can yield the renderer before WoW changes video settings.
        // Keep the original valid even if the client unbound its last reference.
        client->lpVtbl->AddRef(client);
        g_swaps[g_swapCount] = s;
        if (multisampled)
            Log("depth: client depth %p (%ux%u, format %d, multisample %d) now drawn into multisampled %s %p, "
                "resolved into INTZ texture %p", client, desc.Width, desc.Height, static_cast<int>(desc.Format),
                static_cast<int>(desc.MultiSampleType), s.drawFormat == kINTZ ? "INTZ" : "D24S8", s.msaa, s.tex);
        else
            Log("depth: client depth %p (%ux%u, format %d) now drawn into INTZ texture %p",
                client, desc.Width, desc.Height, static_cast<int>(desc.Format), s.tex);
        return &g_swaps[g_swapCount++];
    }
}

IDirect3DSurface9* DepthSubstitute(IDirect3DDevice9* dev, IDirect3DSurface9* clientSurface)
{
    if (!g_cfg.depth.enabled)
        return clientSurface;
    Swap* s = ForClient(dev, clientSurface);
    return s ? s->Bound() : clientSurface;
}

bool DepthOwnsMSAA(IDirect3DSurface9* surface)
{
    for (int i = 0; surface && i < g_swapCount; ++i)
        if (g_swaps[i].msaa == surface)
            return true;
    return false;
}

void DepthBeginScene(IDirect3DDevice9* dev)
{
    IDirect3DSurface9* cur = nullptr;
    if (FAILED(dev->lpVtbl->GetDepthStencilSurface(dev, &cur)) || !cur)
        return;
    if (!g_cfg.depth.enabled)
    {
        // Switched off mid-session: hand the client its own surface back. It may never rebind it itself.
        for (int i = 0; i < g_swapCount; ++i)
            if (g_swaps[i].Bound() == cur)
                dev->lpVtbl->SetDepthStencilSurface(dev, g_swaps[i].client);
        cur->lpVtbl->Release(cur);
        return;
    }
    if (!IsOurs(cur))
    {
        // Goes through our SetDepthStencilSurface hook, which passes our own surfaces straight on.
        if (Swap* s = ForClient(dev, cur))
            dev->lpVtbl->SetDepthStencilSurface(dev, s->Bound());
    }
    else
    {
        for (int i = 0; i < g_swapCount; ++i)   // still bound from the last frame: the client did not rebind it
            if (g_swaps[i].Bound() == cur)
                g_swaps[i].used = GetTickCount();
    }
    cur->lpVtbl->Release(cur);
    PruneSwaps();
}

// DXVK 3.2.1 ResolveZ reads the bound depth and texture zero. A successful
// POINTSIZE write alone does not establish support. CheckSupport gates it.
static bool TryResz(IDirect3DDevice9* dev, IDirect3DTexture9* texture)
{
    auto* d = dev->lpVtbl;
    IDirect3DBaseTexture9* old = nullptr;
    DWORD size = 0;
    constexpr DWORD trigger = 0x7fa05000;
    if (FAILED(d->GetRenderState(dev, D3DRS_POINTSIZE, &size)) || size == trigger ||
        FAILED(d->GetTexture(dev, 0, &old)))
        return false;
    const bool ok = SUCCEEDED(d->SetTexture(dev, 0, reinterpret_cast<IDirect3DBaseTexture9*>(texture))) &&
                    SUCCEEDED(d->SetRenderState(dev, D3DRS_POINTSIZE, trigger));
    const HRESULT restoreSize = d->SetRenderState(dev, D3DRS_POINTSIZE, size);
    const HRESULT restoreTex = d->SetTexture(dev, 0, old);
    SafeRelease(old);
    return ok && SUCCEEDED(restoreSize) && SUCCEEDED(restoreTex);
}

HRESULT DepthResolveMSAA(IDirect3DDevice9* dev, IDirect3DSurface9* source,
                         IDirect3DTexture9* texture, IDirect3DSurface9* target)
{
    if (g_cfg.depth.dxvkResolve && source)
    {
        for (int i = 0; i < g_swapCount; ++i)
            if (g_swaps[i].msaa == source && g_swaps[i].drawFormat == D3DFMT_D24S8)
            {
                if (!VkResolveDepth(dev, source, target))
                    return D3DERR_INVALIDCALL;
                if (!g_preferVk)
                    Log("depth: DXVK Vulkan MSAA resolve active (D24S8 to INTZ)");
                g_preferVk = true;
                return S_OK;
            }
    }
    if (g_preferVk && g_cfg.depth.dxvkResolve)
    {
        if (VkResolveDepth(dev, source, target))
            return S_OK;
        g_preferVk = false;
    }
    if (g_preferResz && TryResz(dev, texture))
        return S_OK;
    auto* d = dev->lpVtbl;
    const bool inScene = SUCCEEDED(d->EndScene(dev));
    const HRESULT hr = d->StretchRect(dev, source, nullptr, target, nullptr, D3DTEXF_NONE);
    if (inScene && FAILED(d->BeginScene(dev)))
        return D3DERR_INVALIDCALL;
    if (FAILED(hr) && g_reszSupported && !g_preferResz && TryResz(dev, texture))
    {
        g_preferResz = true;
        Log("depth: using AMD RESZ for water and world depth after StretchRect failed (hr=0x%08X)", hr);
        return S_OK;
    }
    if (hr == D3DERR_INVALIDCALL && g_cfg.depth.dxvkResolve && VkResolveDepth(dev, source, target))
    {
        g_preferVk = true;
        Log("depth: DXVK Vulkan MSAA resolve active for world and water");
        return S_OK;
    }
    return hr;
}

IDirect3DSurface9* DepthSingleSample(IDirect3DDevice9* dev)
{
    IDirect3DSurface9* cur = nullptr;
    if (FAILED(dev->lpVtbl->GetDepthStencilSurface(dev, &cur)) || !cur)
        return nullptr;
    IDirect3DSurface9* out = nullptr;
    for (int i = 0; i < g_swapCount && !out; ++i)
    {
        Swap& s = g_swaps[i];
        if (s.Bound() != cur)
            continue;
        if (!s.msaa)
            out = s.surf;
        else if (s.resolveFailures < 2 && SUCCEEDED(DepthResolveMSAA(dev, s.msaa, s.tex, s.surf)))
            out = s.surf;
        break;
    }
    cur->lpVtbl->Release(cur);
    return out;
}

void DepthWorldEnded(IDirect3DDevice9* dev, bool resolve)
{
    g_worldTex = nullptr;
    IDirect3DSurface9* cur = nullptr;
    if (FAILED(dev->lpVtbl->GetDepthStencilSurface(dev, &cur)) || !cur)
    {
        if (g_logNext) { g_logNext = false; Log("depth: no depth surface bound when the world ended"); }
        return;
    }
    Swap* s = nullptr;
    for (int i = 0; i < g_swapCount; ++i)
        if (g_swaps[i].Bound() == cur)
            s = &g_swaps[i];
    if (s && !s->msaa)
    {
        g_worldTex = s->tex;
    }
    // Retry an isolated failure next frame. Rate-limit persistent failures on
    // this surface only, including across GetTickCount wraparound.
    else if (s && resolve && (s->resolveFailures < 2 || GetTickCount() - s->lastFailure >= 1000))
    {
        const HRESULT hr = DepthResolveMSAA(dev, s->msaa, s->tex, s->surf);
        if (SUCCEEDED(hr))
        {
            if (s->resolveFailures)
                Log("depth: MSAA resolve recovered for %ux%u", s->w, s->h);
            s->resolveFailures = 0;
            g_worldTex = s->tex;
        }
        else
        {
            s->lastFailure = GetTickCount();
            if (++s->resolveFailures == 1)
                Log("depth: MSAA resolve failed for %ux%u (samples=%d quality=%lu hr=0x%08X), retrying. "
                    "If persistent, test with client multisampling off.", s->w, s->h,
                    static_cast<int>(s->ms), s->quality, hr);
        }
    }
    if (g_logNext)
    {
        g_logNext = false;
        D3DSURFACE_DESC d = {};
        cur->lpVtbl->GetDesc(cur, &d);
        Log("depth: world ended with depth %p (%ux%u, format 0x%08X, multisample %d): %s", cur, d.Width, d.Height,
            static_cast<unsigned>(d.Format), static_cast<int>(d.MultiSampleType),
            !s ? "NOT ours, unreadable" : g_worldTex ? (s->msaa ? "ours, resolved, readable" : "our INTZ, readable") :
            "ours, not resolved this frame");
    }
    cur->lpVtbl->Release(cur);
}

// A stealthed unit's two passes go into a scratch copy of the depth (2026-10-04). The client draws a stealthed
// unit into depth alone, then blended in colour over that depth, so only its nearest surface shows: flat, one
// layer of it. Its depth in the world's buffer outlined it in the fog, the light and the shadows, so the depth
// pass was skipped and the colour pass wrote no depth; then every layer blended, and a leg over the body gave a
// dark spot. In the scratch both passes run as the client means them, against the world's depth as it stood,
// and the world's depth never holds the unit. A copy of depth is refused inside a scene (DXVK), so the scene
// ends for it and begins again, as the multisampled resolve does.
bool DepthScratchBegin(IDirect3DDevice9* dev, bool copy)
{
    if (!g_cfg.depth.enabled)
        return false;
    IDirect3DSurface9* cur = nullptr;
    if (FAILED(dev->lpVtbl->GetDepthStencilSurface(dev, &cur)) || !cur)
        return false;
    Swap* s = nullptr;
    for (int i = 0; i < g_swapCount; ++i)
        if (g_swaps[i].Bound() == cur)
            s = &g_swaps[i];
    cur->lpVtbl->Release(cur);
    if (!s || s->scratchFailed)
        return false;
    auto* d = dev->lpVtbl;
    if (!s->scratch)
    {
        HRESULT hr;
        if (s->msaa)
            hr = d->CreateDepthStencilSurface(dev, s->w, s->h, s->drawFormat, s->ms, s->quality, FALSE, &s->scratch, nullptr);
        else
        {
            hr = d->CreateTexture(dev, s->w, s->h, 1, D3DUSAGE_DEPTHSTENCIL, kINTZ, D3DPOOL_DEFAULT, &s->scratchTex,
                                  nullptr);
            if (SUCCEEDED(hr))
                hr = s->scratchTex->lpVtbl->GetSurfaceLevel(s->scratchTex, 0, &s->scratch);
        }
        if (FAILED(hr))
        {
            SafeRelease(s->scratch);
            SafeRelease(s->scratchTex);
            s->scratchFailed = true;
            Log("depth: no scratch depth for stealthed units (hr=0x%08X): their depth pass is skipped instead", hr);
            return false;
        }
        Log("depth: scratch depth %p (%ux%u, multisample %d) for stealthed units", s->scratch, s->w, s->h,
            static_cast<int>(s->ms));
    }
    if (copy)
    {
        const bool inScene = SUCCEEDED(d->EndScene(dev));
        const HRESULT hr = d->StretchRect(dev, s->Bound(), nullptr, s->scratch, nullptr, D3DTEXF_NONE);
        if (inScene)
            d->BeginScene(dev);
        if (FAILED(hr))
        {
            s->scratchFailed = true;
            Log("depth: copying the depth into the scratch failed (hr=0x%08X): stealthed units' depth pass is "
                "skipped instead", hr);
            return false;
        }
    }
    d->SetDepthStencilSurface(dev, s->scratch);
    g_scratchFrom = s;
    return true;
}

void DepthScratchEnd(IDirect3DDevice9* dev)
{
    if (!g_scratchFrom)
        return;
    dev->lpVtbl->SetDepthStencilSurface(dev, g_scratchFrom->Bound());
    g_scratchFrom = nullptr;
}

IDirect3DTexture9* DepthSurfaceTexture(IDirect3DSurface9* surface)
{
    for (int i = 0; i < g_swapCount; ++i)
        if (!g_swaps[i].msaa && g_swaps[i].surf == surface)
            return g_swaps[i].tex;
    return nullptr;
}

IDirect3DTexture9* DepthWorldTexture()
{
    return g_cfg.depth.enabled ? g_worldTex : nullptr;
}

void DepthReset(IDirect3DDevice9* dev)
{
    VkResolveReset();
    g_preferVk = false;
    // Unbind first, so the device does not keep ours alive through the Reset. Null for a device the client
    // has let go of (CheckDevice in comfyatmos.cpp): nothing is called on it, ours are only released.
    IDirect3DSurface9* cur = nullptr;
    if (dev && SUCCEEDED(dev->lpVtbl->GetDepthStencilSurface(dev, &cur)) && cur)
    {
        if (IsOurs(cur))
            dev->lpVtbl->SetDepthStencilSurface(dev, nullptr);
        cur->lpVtbl->Release(cur);
    }
    g_scratchFrom = nullptr;
    for (int i = 0; i < g_swapCount; ++i)
    {
        SafeRelease(g_swaps[i].scratch);
        SafeRelease(g_swaps[i].scratchTex);
        SafeRelease(g_swaps[i].msaa);
        SafeRelease(g_swaps[i].surf);
        SafeRelease(g_swaps[i].tex);
        SafeRelease(g_swaps[i].client);
    }
    g_checked = g_supported = g_reszSupported = g_preferResz = false;
    g_swapCount = 0;
    g_worldTex  = nullptr;
    g_refused = nullptr;
}

// The hot reload (2026-10-09): the client may never bind its own surface again, so it is bound here before ours go.
void DepthDetach(IDirect3DDevice9* dev)
{
    IDirect3DSurface9* cur = nullptr;
    if (SUCCEEDED(dev->lpVtbl->GetDepthStencilSurface(dev, &cur)) && cur)
    {
        for (int i = 0; i < g_swapCount; ++i)
            if (g_swaps[i].client && (g_swaps[i].Bound() == cur || g_swaps[i].scratch == cur))
                dev->lpVtbl->SetDepthStencilSurface(dev, g_swaps[i].client);
        cur->lpVtbl->Release(cur);
    }
    DepthReset(dev);
}

void DepthProbe()
{
    g_logNext = true;
}
