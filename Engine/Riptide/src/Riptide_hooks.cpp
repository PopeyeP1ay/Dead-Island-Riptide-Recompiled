// Riptide - ReXGlue Recompiled Project

#include "generated/default/Riptide_funcs.h"

#ifdef RIPTIDE_MOBILE_RENDERER_EXPERIMENT
#include <native_x_renderer/hooks.h>

// XDK 2.0.21250.0: entry points established from device writes, PM4 packet
// output and the generated engine caller census in Analysis/Riptide.
NATIVE_X_RENDERER_HOOK(8274F7D0, DrawIndexedVertices)
NATIVE_X_RENDERER_HOOK(8274F3B8, DrawVertices)
// Begin returns writable vertex storage and saves the pending packet end at
// device+13844. End commits that pointer to device+48 after vertices are filled.
NATIVE_X_RENDERER_HOOK(8274EEF8, BeginVertices)
NATIVE_X_RENDERER_HOOK(8274EEE8, EndVertices)
NATIVE_X_RENDERER_HOOK(82740860, SetRenderTarget)
NATIVE_X_RENDERER_HOOK(82740BF0, SetDepthStencilSurface)
NATIVE_X_RENDERER_HOOK(82740720, SetIndices)
NATIVE_X_RENDERER_HOOK(82744A10, SetStreamSource)
NATIVE_X_RENDERER_HOOK(827432D0, SetPixelShader)
NATIVE_X_RENDERER_HOOK(827434D8, SetVertexShader)
NATIVE_X_RENDERER_HOOK(827436F0, SetVertexDeclaration)
NATIVE_X_RENDERER_HOOK(82749AB0, SetTexture)
NATIVE_X_RENDERER_HOOK(8274CF60, Clear)
NATIVE_X_RENDERER_HOOK(8274CE28, ClearF)
NATIVE_X_RENDERER_HOOK(8274EE98, Resolve)
NATIVE_X_RENDERER_HOOK(82747298, KickSegment)
NATIVE_X_RENDERER_HOOK(82746170, NewSegment)
NATIVE_X_RENDERER_HOOK(82741E60, Present)

// These game wrappers add the dirty-mask argument required by the XDK's
// lower-level constant upload helpers, while preserving the public D3D call ABI.
NATIVE_X_RENDERER_HOOK(8303D548, SetVertexShaderConstantF)
NATIVE_X_RENDERER_HOOK(8303D578, SetPixelShaderConstantF)
#endif
