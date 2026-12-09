# ADR-001: Rendering baseline — no Nanite, no Lumen, no Virtual Shadow Maps

- **Status:** Accepted
- **Date:** 2026-09-29
- **Milestone / chapter:** M1 · Vol. 1 ch. 8.4 (lighting design: Vol. 3 ch. 3)

## Context
The game must run on low-end PCs (GTX 1050 Ti class, 60 FPS at 1080p on Low) and on Android (stable 30 FPS on an upper-mid phone) from day one (`docs/budgets.md`).

The project was created from the UE 5.8 Blank template with the **Scalable** quality preset (`DefaultGraphicsPerformance=Scalable`), not Maximum. Even so, the 5.8 new-project generator turns high-end features on for *every* new project (`Engine/Source/Editor/GameProjectGeneration/Private/GameProjectUtils.cpp`: `AddLumenConfigValues`, `AddRaytracingConfigValues`, `AddSubstrateConfigValues`, `AddNewProjectDefaultShadowConfigValues`). The template therefore shipped with:
- Lumen GI and reflections, with Lumen hardware ray tracing.
- Mesh distance fields and Virtual Shadow Maps.
- Hardware ray tracing, RT proxies and the path tracer.
- Skin-cache shaders and Substrate.
- Mobile *deferred* shading.
- Anti-aliasing set to None.

The lighting design (Vol. 3 ch. 3): no day/night cycle, one directional light with 1–2 short cascades, a sky light captured once, no dynamic GI, AO painted into the assets, manual exposure, minimal post-processing, and **no lightmaps**. Baking with hundreds of modular pieces and World Partition means lightmap UVs everywhere, long bakes and streaming friction.

### Verified engine facts (5.8 source) that shape the config
1. **Cvar priority** (`IConsoleManager.h`): Scalability 0x02 < GameSetting 0x03 < ProjectSetting 0x04 < DeviceProfile 0x07. A higher priority blocks lower ones, and `ConsoleManager.cpp:286` logs "...was ignored as it is lower priority...".
2. `[/Script/Engine.RendererSettings]` keys are applied at ProjectSetting priority, and only the keys present in the ini (`LaunchEngineLoop.cpp:2817`).
3. The **options menu** path is `UGameUserSettings::ApplyNonResolutionSettings` → `Scalability::SetQualityLevels` → `SetQualityLevelCVar`, which sets `sg.*` at **Scalability** priority (`Scalability.cpp:880-910`). The group cvars (`:375/397/446`) and resolution quality (`:551`) use the same priority. So anything a device profile sets, whether an `sg.*` or a cvar a group owns, **can never be changed by the menu**. Base groups own `r.Streaming.PoolSize`, `r.ShadowQuality`, `r.Shadow.CSM.MaxCascades`, `r.Shadow.MaxCSMResolution`, `r.ViewDistanceScale`, `foliage.DensityScale`, and others.
4. **Scalability.ini may only set cvars flagged `ECVF_Scalability`/`ECVF_ScalabilityGroup`** (`ConfigUtilities.cpp:338-346`). Others are ensured and ignored. `r.AntiAliasingMethod` is *not* flagged, so per-preset AA cannot live in `DefaultScalability.ini`. We found this at the first test run.
5. Engine `Config/Android/AndroidScalability.ini` layers above our `DefaultScalability.ini` on Android.
6. In `.ini` arrays, `+Key=` is a unique add (duplicates dropped); `.Key=` allows duplicates.
7. `Android_Mid` and `Android_High` already exist in `BaseDeviceProfiles.ini` and are chosen by the engine's Android matching rules.
8. **Mobile AA is a separate cvar.**
   - At ES3.1, `GetDefaultAntiAliasingMethod` reads `r.Mobile.AntiAliasing`, not `r.AntiAliasingMethod` (`SceneUtils.cpp:79-86`; `r.AntiAliasingMethod` is only read in the `else` branch at `:91`).
   - The mobile renderer gets its MSAA sample count from the same resolver (`MobileShadingRenderer.cpp:435` → `GetDefaultMSAACount` → `SceneUtils.cpp:188`).
   - MSAA is kept when `r.MSAACount > 0` and mobile shading is **not** deferred (`:116-121`). The LDR check (`:83-86`) never removes MSAA.
   - The only other runtime reader of `r.AntiAliasingMethod` is a cvar sink (`RendererScene.cpp:888-921`) that recomputes the early-Z mode on change. Its mobile branch (`:4454-4468`) doesn't use the AA method.

## Decision
- **No Lumen, no Nanite, no VSM, no ray tracing, no Substrate, no static lighting.** Cheap dynamic direct light with CSM, legacy materials, and a classic LOD pipeline for PC and mobile.
- **Mobile:** forward shading, 4x MSAA (2x on `Android_Mid`), and Mobile HDR on with minimal post-processing.
- **Desktop anti-aliasing per preset:** Low = FXAA, Medium/High = TAA, Epic/Cine = TSR.
  - Because of facts 1, 2 and 4, `r.AntiAliasingMethod` is **not** in Project Settings and **not** in `DefaultScalability.ini`.
  - `UPTRenderingSettings` (PTCore, `UDeveloperSettings`, `DefaultGame.ini`) holds a per-level table.
  - The PTCore module applies it at startup and on every `Scalability::OnScalabilitySettingsChanged`, at GameSetting priority.
  - **Desktop only:** the hook is inside `#if PLATFORM_DESKTOP` (`PTCoreModule.cpp`). `PLATFORM_DESKTOP` is 1 on Windows, Mac and Linux and 0 on Android and iOS (`AndroidPlatform.h:33`, `WindowsPlatform.h:52`), so the hook is not compiled into mobile builds and never writes `r.AntiAliasingMethod` there. The test is guarded the same way. It is also skipped on dedicated servers.
  - In the editor, the Android preview runs in a desktop process, so the value is written there, but the ES3.1 resolver ignores it (fact 8).
- **Mobile AA:** `r.Mobile.AntiAliasing=3` (MSAA), `r.MSAACount=4` (2 on `Android_Mid`), `r.Mobile.ShadingPath=0` (forward). Per fact 8, Android keeps MSAA. This is verified in the 5.8 source only, not yet on a device.
  - The test `PT.Core.Rendering.AntiAliasingPerQuality` fails if Project Settings ever locks the cvar again.
- **Reflections:** project method None. The `PC_High` device profile sets `r.ReflectionMethod=2` (SSR). This cvar is not scalability-owned, so the menu's `r.SSR.Quality` (Low/Medium 0, High 2, Epic 3) still switches SSR on and off.
- **PC per-preset values live in `DefaultScalability.ini`**: shadows, view distance, foliage, texture pool and GPU particles. **PC device profiles set no `sg.*` and no scalability-owned cvar** (fact 3). `PC_Low` and `PC_Mid` are empty for now; the first-run PC quality comes from GameUserSettings (rule decided in Vol. 3 ch. 13).
- **Android profiles set `sg.*` and essentials directly** (`r.MSAACount`, `r.ShadowQuality`, `r.MobileContentScaleFactor`, `r.Streaming.PoolSize`, cascades). There is no mobile options menu yet, and AndroidScalability.ini overrides ours (fact 5). A future mobile options menu would hit fact 3 and must move these values out first.
- PSO precaching and the bundled PSO cache are on. Texture streaming is on.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Lumen GI/reflections | Far beyond the PC Low and Android budgets; the fixed-light art style doesn't need it. |
| Nanite | Not available on the Android target; one classic LOD pipeline serves every platform. |
| Virtual Shadow Maps | Expensive and PC-only; 1–2 short CSM cascades are enough for a top-down camera. |
| Baked lightmaps | Lightmap UVs on every modular piece, long bakes, friction with World Partition streaming (Vol. 3 ch. 3). |
| Substrate | Heavier GBuffer and shaders, less mature on mobile forward; free to turn off before the first material. |
| Mobile deferred | Costs more bandwidth; MSAA needs forward shading. |
| Per-preset AA in `DefaultScalability.ini` | Rejected by the engine (fact 4). |
| Fixed TAA in Project Settings, per-preset later | Would have to be undone in Vol. 3 ch. 13 anyway; the C++ hook is ~60 lines and tested. |
| `sg.*` in PC device profiles | Locks the options menu (fact 3). |

## Consequences
- **Positive:** small shader set, predictable cost, one content pipeline for PC and Android. The menu can change every PC preset value.
- **Negative / costs:**
  - No dynamic GI or ray-traced effects; the look depends on painted AO, LUTs and emissive "fake light".
  - Saving *Project Settings → Rendering* in the editor rewrites `[/Script/Engine.RendererSettings]` and **drops our comments**. Review the diff after touching that page, and never set *Anti-Aliasing Method* there.
- **Follow-ups:**
  - Vol. 3 ch. 13: automatic PC device-profile selection and the first-run quality rule. A mobile options menu must move the Android `sg.*` out of the profiles.
  - Android: devices matched to `Android_Low`/`Android_Epic` still use Base values; review when M10 targets real phones.
  - **Open (M10):** verify on a real Android device that MSAA is active (4x on Android_High, 2x on Android_Mid) and that desktop AA settings have no effect there. For now this is verified in engine source only (fact 8), and there is deliberately no automated mobile MSAA test.
  - Every milestone: Unreal Insights capture against `docs/budgets.md`.

## Config keys set
**`Config/DefaultEngine.ini` `[/Script/Engine.RendererSettings]`**

| Key | Value | Reason |
|---|---|---|
| r.DynamicGlobalIlluminationMethod | 0 | No Lumen GI |
| r.ReflectionMethod | 0 | None; PC_High raises it to SSR |
| r.Lumen.HardwareRayTracing | False | Lumen off |
| r.GenerateMeshDistanceFields | False | Only Lumen SWRT / DFAO need it |
| r.Shadow.Virtual.Enable | 0 | CSM instead of VSM |
| r.Nanite.ProjectEnabled | False | No Nanite; fewer shader permutations |
| r.RayTracing | False | No HW ray tracing |
| r.RayTracing.RayTracingProxies.ProjectEnabled | False | Useless without RT |
| r.PathTracing | False | No path-tracer permutations |
| r.SkinCache.CompileShaders | 0 | Skin cache only needed for RT |
| r.Substrate | False | Legacy materials |
| r.AllowStaticLighting | False | Dynamic light, no lightmaps |
| r.Mobile.AllowDistanceFieldShadows | False | Needs static lighting |
| r.AntiAliasingMethod | *absent on purpose* | Set per preset by PTCore |
| r.Mobile.ShadingPath | 0 | Mobile forward |
| r.Mobile.AntiAliasing | 3 | MSAA |
| r.MSAACount | 4 | Android_Mid lowers it to 2 |
| r.MobileHDR | True | Bloom and tone mapping |
| r.DefaultFeature.AmbientOcclusion | False | AO painted in assets |
| r.DefaultFeature.AutoExposure | False | Manual exposure |
| r.DefaultFeature.MotionBlur | False | No gain top-down |
| r.TextureStreaming | True | Memory control |
| r.PSOPrecaching | 1 | No runtime shader hitches |
| r.ShaderPipelineCache.Enabled | 1 | Bundled PSO cache |

**`Config/DefaultScalability.ini`** (every key is set at every level, 0..3 and Cine)

| Key | Low | Medium | High | Epic | Cine |
|---|---|---|---|---|---|
| r.ShadowQuality | 2 | 3 | 5 | 5 | 5 |
| r.Shadow.CSM.MaxCascades | 1 | 2 | 2 | 2 | 2 |
| r.Shadow.MaxCSMResolution | 1024 | 1024 | 2048 | 2048 | 2048 |
| r.Shadow.DistanceScale | 0.5 | 0.5 | 0.6 | 0.7 | 0.7 |
| r.ViewDistanceScale | 0.4 | 0.5 | 0.6 | 0.7 | 0.7 |
| foliage.DensityScale | 0.3 | 0.5 | 0.8 | 1.0 | 1.0 |
| grass.DensityScale | 0.3 | 0.5 | 0.8 | 1.0 | 1.0 |
| r.SSR.Quality | 0 | 0 | 2 | 3 | 3 |
| r.Streaming.PoolSize | 600 | 1000 | 1500 | 1500 | 1500 |
| fx.NiagaraAllowGPUParticles | 0 | 1 | 1 | 1 | 1 |

**`Config/DefaultGame.ini` `[/Script/PTCore.PTRenderingSettings]`**
- `AntiAliasingMethodPerQuality`: FXAA, TAA, TAA, TSR, TSR.
- The entries use the `.` prefix so the duplicates are kept.

**`Config/DefaultDeviceProfiles.ini`**

| Profile | Base | Cvars |
|---|---|---|
| PC_Low, PC_Mid | Windows | none (see decision) |
| PC_High | Windows | r.ReflectionMethod=2 |
| Android_Mid | Android | all `sg.*`=0 (Base's `sg.*`=1 removed with `-CVars`), r.MSAACount=2, r.ShadowQuality=0, r.MobileContentScaleFactor=0.8, r.Streaming.PoolSize=300 |
| Android_High | Android | all `sg.*`=1 (Base's `sg.*`=2 removed), r.MSAACount=4, r.Shadow.CSM.MaxCascades=1, r.Streaming.PoolSize=500 |

Every key above was checked against the 5.8 engine source. `grass.DensityScale` is registered as `grass.densityScale` (`LandscapeGrass.cpp:132`); cvar names are case-insensitive.
