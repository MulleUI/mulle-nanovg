## 0.2.0








* API reference now covers `nvgClipPath`/`nvgResetClipPath` for arbitrary-shape clipping via a mask texture
* documents `nvgCreateGradientLUT`/`nvgLinearGradientLUT` for multi-stop gradients and the new `gradientImage` field in `NVGpaint`
* documents `nvgPush`/`nvgPop` for nestable render-target switching without flushing
* new struct fields and callbacks spelled out: `NVGscissor.clipImage`, optional `NVGparams.renderClipMask`, `NVGLUframebuffer.depthRbo`
* ``NVG_IMAGE_DEPTH`,` ``NVG_IMAGE_STENCIL_LESS`` and the remaining image flags are now listed



* Point `stb_image_resize2.h` at the `nothings/stb_image_resize` repository instead of nothings/stb
* Refresh the generated overview diagram with the updated link and highlighting
* Add the MulleUI banner line to the README










* `stb_image` updated to 2.32: adds the `stbi_info2` query API and fixes several decoder bugs; Softimage PIC support is removed
* `stb_truetype` updated to 1.28: adds vertical layout, underline and font-name support, plus glyph lookup and kerning fixes
* `stb_image_resize2` updated to 2.50 with SIMD/quality improvements
* new demo renders multi-stop linear gradients (fills, thick strokes, hard stops, alpha) into an offscreen framebuffer


feature: add multi-stop gradients and path clipping

* add nvgCreateGradientLUT and nvgLinearGradientLUT to render linear gradients with any number of color stops, including hard (coincident) stops
* add nvgClipPath and nvgResetClipPath to clip drawing to an arbitrary path using an anti-aliased mask, preserved across nvgSave/nvgRestore
* both render paths work on GL/GLES by baking gradient stops into a 1D LUT texture and clip shapes into per-frame mask textures


feature: add nested frame push/pop and framebuffer depth support

* new nvgPush/nvgPop APIs to save the current frame and start a clean nested one for another render target, nestable up to `NVG_MAX_FRAMES`
* new `NVG_IMAGE_DEPTH` flag makes nvgluCreateFramebuffer attach a separate depth renderbuffer
* `NVG_IMAGE_STENCIL_LESS` added as an alias for `NVG_IMAGE_RBO_LESS,` which now clearly controls only the stencil renderbuffer
* opaque full-view rectangle fills are detected and collapsed into a framebuffer clear


### 0.1.1












feature: add platform-specific backend routing and Android support

* Metal, DirectX 11 and Vulkan backend sources are now selected automatically per platform
* backend public headers (GL, rlgl, Metal, D3D11, Vulkan) are classified and installed individually
* Android is documented as supported, with the library cross-compiling via `mulle-sde craft --platform android`
* add `android/debug.sh` to attach the NDK lldb to the running demo on an emulator


feature: add platform-specific backend routing and Android support

* Metal, DirectX 11 and Vulkan backend sources are now selected automatically per platform
* backend public headers (GL, rlgl, Metal, D3D11, Vulkan) are classified and installed individually
* Android is documented as supported, with the library cross-compiling via `mulle-sde craft --platform android`
* add `android/debug.sh` to attach the NDK lldb to the running demo on an emulator

## 0.1.0



feature: add color emoji/ClearType support and external texture ownership across backends

* Vulkan backend can now wrap caller-owned textures (`renderDefineTexture`, `renderForgetTexture`, `renderGetTextureInfo`) and gains ``NVG_IMAGE_NODELETE`` so external resources are never destroyed
* Metal backend exposes ClearType and color-emoji create flags `(`NVG_CLEARTYPE`,` ``NVG_EMOJI`)`
* emoji texture rendering now premultiplies alpha, fixing blending on antialiased edges
* font fallback prefers a color font over an earlier monochrome fallback for emoji-range codepoints
* unified shader-type numbering (SIMPLE=2, IMG=3, CLEARTYPE=4, EMOJI=5) across GL, DirectX 11, Metal and Vulkan backends









  add type 4/5 branches to shader/fill.frag, regenerate fill.frag.inc (SPIR-V).
  both fragmentShader and fragmentShaderAA, regenerate `mnvg_bitcode/macos.h.`
  D3D11PixelShader(.AA).hlsl sources with the branches (fxc regen on Windows).
