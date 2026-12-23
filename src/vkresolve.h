#pragma once
#include <d3d9.h>

bool VkResolveDepth(IDirect3DDevice9* dev, IDirect3DSurface9* source, IDirect3DSurface9* target);
void VkResolveReset();
