# Optional Modern GPU host presentation handoff

The adapter now exposes a viewport-only `dm1_modern_gl_adapter_present` call after `dm1_modern_gl_adapter_render`. Render still fills the caller's HDR/depth/normal/velocity/material frame, so the existing CPU exposure histogram and adaptation remain authoritative. The caller passes that exposure value to presentation; the adapter owns the hidden GL context during the call, restores the caller context, and returns RGBA8 viewport pixels. The existing HUD compositor can copy those pixels into the same viewport rectangle and leave all HUD pixels untouched. No host mode or default is changed.

The adapter can now apply primitive floor contacts in linear HDR before optional GPU temporal resolve, bloom, velocity blur and contact AO. The caller supplies camera-cut state. The adapter resets temporal history on scene pointer or material revision changes, and recreation on resize resets it as well. The live host remains limited to validated non-temporal scenes without primitive contacts; source-owned object visibility and final original-media HUD parity for the combined path still need live validation before that host gate can expand.

Ordinary V2.2 Modern selection enables the existing temporal resolver when
`FIRESTAFF_DM1_MODERN_3D` is unset. `FIRESTAFF_DM1_MODERN_TAA=0` disables it, and
V2.1 Upscaled retains its previous opt-in behavior. A normal original-PC34
T447 capture with default TAA and the same capture with the explicit off
override changed 4,446 viewport pixels at 640×400, with full-frame RGB
MAE 0.033/255 and identical HUD pixels. GPU rendering and GPU-native
presentation remain explicit opt-ins: live source-door and item guards
still require CPU fallback, and the GPU presenter has a narrower admission
gate than GPU scene rendering.

A hidden 448×272 fixture compares CPU tone mapping and adapter GPU presentation from the same HDR frame at fixed and adapted exposure. RGB MAE was 0.030/255 and 0.042/255 respectively; a synthetic HUD region stayed byte-identical. Thirty warm software GL runs measured HDR render plus readback at 1.6–1.7 ms, CPU tone map at 1.8–1.9 ms, and adapter GPU LDR presentation plus readback at 0.44–0.48 ms. These are isolated corridor timings, not a full live frame budget. The focused test also checks TAA reset on material revision, unsupported contact-plus-TAA fallback, and context restoration.
