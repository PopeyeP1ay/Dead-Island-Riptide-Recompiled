#include <SDL.h>
#include <SDL_syswm.h>

#include <EngineFactoryVk.h>
#include <GraphicsTypes.h>
#include <RenderDevice.h>
#include <DeviceContext.h>
#include <Texture.h>
#include <PipelineState.h>
#include <Shader.h>
#include <SwapChain.h>
#include <RefCntAutoPtr.hpp>

#include <android/log.h>
#include <android/native_window.h>
#include <mobile_renderer/android_window_lease.h>
#include "embedded_shaders.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MobileRendererV1", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MobileRendererV1", __VA_ARGS__)

namespace {
using namespace Diligent;

struct Renderer {
  RefCntAutoPtr<IRenderDevice> device;
  RefCntAutoPtr<IDeviceContext> context;
  RefCntAutoPtr<ISwapChain> swap_chain;
  RefCntAutoPtr<IPipelineState> pipeline;
  RefCntAutoPtr<IShaderResourceBinding> binding;
  RefCntAutoPtr<ITexture> checker;
  mobile_renderer::AndroidWindowLease window_lease;
  SwapChainDesc swap_desc;
  SDL_Window* window = nullptr;
  SDL_AudioDeviceID audio_device = 0;
  IEngineFactoryVk* factory = nullptr;
  uint64_t surface_generation = 0;
  bool background = false;
};

const char* AdapterDescription(Renderer& renderer) {
  return renderer.device ? renderer.device->GetAdapterInfo().Description : "unavailable";
}

bool CreateSwapChain(Renderer& r) {
  if (r.swap_chain) r.swap_chain.Release();
  if (r.device) r.device->IdleGPU();

  SDL_SysWMinfo wm{};
  SDL_VERSION(&wm.version);
  if (!SDL_GetWindowWMInfo(r.window, &wm) || wm.subsystem != SDL_SYSWM_ANDROID || !wm.info.android.window) {
    r.window_lease.Clear();
    LOGE("SDL did not provide an Android native window: %s", SDL_GetError());
    return false;
  }

  ANativeWindow* native_window = wm.info.android.window;
  r.surface_generation = r.window_lease.Publish(native_window);
  AndroidNativeWindow diligent_window{};
  diligent_window.pAWindow = native_window;
  r.factory->CreateSwapChainVk(r.device, r.context, r.swap_desc, diligent_window, &r.swap_chain);
  if (!r.swap_chain) {
    LOGE("Diligent Vulkan swapchain creation failed for surface generation %llu",
         static_cast<unsigned long long>(r.surface_generation));
    r.window_lease.Clear();
    return false;
  }
  const auto& desc = r.swap_chain->GetDesc();
  LOGI("Vulkan swapchain %ux%u, generation %llu, adapter=%s", desc.Width, desc.Height,
       static_cast<unsigned long long>(r.surface_generation), AdapterDescription(r));
  return true;
}

bool CreateResources(Renderer& r) {
  RefCntAutoPtr<IShader> vs;
  RefCntAutoPtr<IShader> ps;
  ShaderCreateInfo shader_ci;
  shader_ci.Desc.ShaderType = SHADER_TYPE_VERTEX;
  shader_ci.Desc.Name = "MobileRenderer checker vertex";
  shader_ci.EntryPoint = "main";
  shader_ci.ByteCode = mobile_renderer::shaders::kTexturedVertex;
  shader_ci.ByteCodeSize = sizeof(mobile_renderer::shaders::kTexturedVertex);
  r.device->CreateShader(shader_ci, &vs);
  if (!vs) return false;

  shader_ci.Desc.ShaderType = SHADER_TYPE_PIXEL;
  shader_ci.Desc.Name = "MobileRenderer checker fragment";
  shader_ci.ByteCode = mobile_renderer::shaders::kTexturedFragment;
  shader_ci.ByteCodeSize = sizeof(mobile_renderer::shaders::kTexturedFragment);
  r.device->CreateShader(shader_ci, &ps);
  if (!ps) return false;

  static constexpr std::array<uint8_t, 16> pixels{
      235, 35, 35, 255,  25, 205, 65, 255,
      35, 80, 235, 255, 240, 220, 35, 255};
  TextureDesc texture_desc;
  texture_desc.Name = "MobileRenderer persistent checker texture";
  texture_desc.Type = RESOURCE_DIM_TEX_2D;
  texture_desc.Width = 2;
  texture_desc.Height = 2;
  texture_desc.MipLevels = 1;
  texture_desc.Format = TEX_FORMAT_RGBA8_UNORM;
  texture_desc.Usage = USAGE_IMMUTABLE;
  texture_desc.BindFlags = BIND_SHADER_RESOURCE;
  TextureSubResData subresource{};
  subresource.pData = pixels.data();
  subresource.Stride = 8;
  TextureData texture_data{&subresource, 1};
  r.device->CreateTexture(texture_desc, &texture_data, &r.checker);
  if (!r.checker) return false;

  GraphicsPipelineStateCreateInfo pso_ci;
  pso_ci.PSODesc.Name = "MobileRenderer textured checker pipeline";
  pso_ci.PSODesc.PipelineType = PIPELINE_TYPE_GRAPHICS;
  pso_ci.GraphicsPipeline.NumRenderTargets = 1;
  pso_ci.GraphicsPipeline.RTVFormats[0] = r.swap_desc.ColorBufferFormat;
  pso_ci.GraphicsPipeline.DSVFormat = TEX_FORMAT_UNKNOWN;
  pso_ci.GraphicsPipeline.PrimitiveTopology = PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  pso_ci.GraphicsPipeline.RasterizerDesc.CullMode = CULL_MODE_NONE;
  pso_ci.GraphicsPipeline.DepthStencilDesc.DepthEnable = False;
  pso_ci.GraphicsPipeline.DepthStencilDesc.DepthWriteEnable = False;
  pso_ci.pVS = vs;
  pso_ci.pPS = ps;
  ShaderResourceVariableDesc variable{SHADER_TYPE_PIXEL, "checker_texture", SHADER_RESOURCE_VARIABLE_TYPE_MUTABLE};
  SamplerDesc sampler;
  sampler.MinFilter = sampler.MagFilter = sampler.MipFilter = FILTER_TYPE_POINT;
  sampler.AddressU = sampler.AddressV = sampler.AddressW = TEXTURE_ADDRESS_WRAP;
  ImmutableSamplerDesc immutable{SHADER_TYPE_PIXEL, "checker_texture", sampler};
  pso_ci.PSODesc.ResourceLayout.DefaultVariableType = SHADER_RESOURCE_VARIABLE_TYPE_STATIC;
  pso_ci.PSODesc.ResourceLayout.Variables = &variable;
  pso_ci.PSODesc.ResourceLayout.NumVariables = 1;
  pso_ci.PSODesc.ResourceLayout.ImmutableSamplers = &immutable;
  pso_ci.PSODesc.ResourceLayout.NumImmutableSamplers = 1;
  r.device->CreateGraphicsPipelineState(pso_ci, &r.pipeline);
  if (!r.pipeline) return false;
  r.pipeline->CreateShaderResourceBinding(&r.binding, true);
  if (!r.binding) return false;
  auto* texture_var = r.binding->GetVariableByName(SHADER_TYPE_PIXEL, "checker_texture");
  if (!texture_var) return false;
  texture_var->Set(r.checker->GetDefaultView(TEXTURE_VIEW_SHADER_RESOURCE));
  return true;
}

bool Initialize(Renderer& r) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) != 0) {
    LOGE("SDL_Init failed: %s", SDL_GetError());
    return false;
  }
  r.window = SDL_CreateWindow("MobileRenderer Vulkan foundation", SDL_WINDOWPOS_UNDEFINED,
                              SDL_WINDOWPOS_UNDEFINED, 1280, 720,
                              SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
  if (!r.window) {
    LOGE("SDL_CreateWindow failed: %s", SDL_GetError());
    return false;
  }
  r.factory = GetEngineFactoryVk();
  if (!r.factory) {
    LOGE("Diligent GetEngineFactoryVk returned null");
    return false;
  }
  EngineVkCreateInfo engine_ci;
  engine_ci.EnableValidation = false;
  IDeviceContext* contexts[] = {nullptr};
  r.factory->CreateDeviceAndContextsVk(engine_ci, &r.device, contexts);
  r.context.Attach(contexts[0]);
  if (!r.device || !r.context) {
    LOGE("Diligent Vulkan device initialization failed");
    return false;
  }
  LOGI("Diligent Vulkan initialized, adapter=%s", AdapterDescription(r));

  r.swap_desc.ColorBufferFormat = TEX_FORMAT_RGBA8_UNORM;
  r.swap_desc.DepthBufferFormat = TEX_FORMAT_UNKNOWN;
  r.swap_desc.BufferCount = 2;
  if (!CreateSwapChain(r) || !CreateResources(r)) return false;

  // Open Android's native SDL audio path. This quiet tone is a foundation smoke check only;
  // original game audio remains owned and mixed by the ReXGlue SDL3 build.
  SDL_AudioSpec want{};
  want.freq = 48000;
  want.format = AUDIO_F32SYS;
  want.channels = 1;
  want.samples = 512;
  want.callback = [](void*, Uint8* stream, int len) {
    static double phase = 0.0;
    auto* samples = reinterpret_cast<float*>(stream);
    const int count = len / static_cast<int>(sizeof(float));
    for (int i = 0; i < count; ++i) {
      samples[i] = static_cast<float>(0.012 * std::sin(phase));
      phase += 2.0 * 3.141592653589793 * 330.0 / 48000.0;
      if (phase >= 2.0 * 3.141592653589793) phase -= 2.0 * 3.141592653589793;
    }
  };
  SDL_AudioSpec have{};
  r.audio_device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
  if (r.audio_device) {
    SDL_PauseAudioDevice(r.audio_device, 0);
    LOGI("SDL Android audio device opened: %d Hz, %d channels", have.freq, have.channels);
  } else {
    LOGE("SDL Android audio open failed: %s", SDL_GetError());
  }
  return true;
}

void Draw(Renderer& r) {
  if (!r.swap_chain) return;
  ITextureView* target = r.swap_chain->GetCurrentBackBufferRTV();
  if (!target) return;
  const float clear_color[4] = {0.03f, 0.03f, 0.04f, 1.0f};
  r.context->SetRenderTargets(1, &target, nullptr, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
  r.context->ClearRenderTarget(target, clear_color, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
  const auto& desc = r.swap_chain->GetDesc();
  Viewport viewport{0.0f, 0.0f, static_cast<float>(desc.Width), static_cast<float>(desc.Height), 0.0f, 1.0f};
  r.context->SetViewports(1, &viewport, desc.Width, desc.Height);
  r.context->SetPipelineState(r.pipeline);
  r.context->CommitShaderResources(r.binding, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
  DrawAttribs draw;
  draw.NumVertices = 3;
  draw.Flags = DRAW_FLAG_VERIFY_ALL;
  r.context->Draw(draw);
  r.swap_chain->Present(0);
}

void SuspendSurface(Renderer& r) {
  if (r.swap_chain) r.swap_chain.Release();
  if (r.device) r.device->IdleGPU();
  r.window_lease.Clear();
  if (r.audio_device) SDL_PauseAudioDevice(r.audio_device, 1);
  r.background = true;
  LOGI("surface suspended; Vulkan device/resources retained, generation=%llu",
       static_cast<unsigned long long>(r.surface_generation));
}

void Shutdown(Renderer& r) {
  if (r.swap_chain) r.swap_chain.Release();
  if (r.device) r.device->IdleGPU();
  r.window_lease.Clear();
  r.binding.Release();
  r.pipeline.Release();
  r.checker.Release();
  if (r.audio_device) SDL_CloseAudioDevice(r.audio_device);
  r.context.Release();
  r.device.Release();
  if (r.window) SDL_DestroyWindow(r.window);
  SDL_Quit();
}
}  // namespace

extern "C" int SDL_main(int, char**) {
  Renderer renderer;
  if (!Initialize(renderer)) {
    LOGE("foundation initialization failed; aborting SDL main");
    Shutdown(renderer);
    return 1;
  }

  bool running = true;
  uint64_t frames = 0;
  auto report_start = std::chrono::steady_clock::now();
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
        case SDL_QUIT: running = false; break;
        case SDL_APP_WILLENTERBACKGROUND:
        case SDL_APP_DIDENTERBACKGROUND:
          if (!renderer.background) SuspendSurface(renderer);
          break;
        case SDL_APP_WILLENTERFOREGROUND:
        case SDL_APP_DIDENTERFOREGROUND:
          if (renderer.background) {
            renderer.background = false;
            if (!CreateSwapChain(renderer)) {
              renderer.background = true;
            } else if (renderer.audio_device) {
              SDL_PauseAudioDevice(renderer.audio_device, 0);
            }
          }
          break;
        case SDL_WINDOWEVENT:
          if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
              event.window.event == SDL_WINDOWEVENT_RESTORED) {
            if (!renderer.background && !CreateSwapChain(renderer)) renderer.background = true;
          }
          break;
        case SDL_FINGERDOWN:
          LOGI("touch event x=%.3f y=%.3f finger=%lld", event.tfinger.x, event.tfinger.y,
               static_cast<long long>(event.tfinger.fingerId));
          break;
        default: break;
      }
    }
    if (running && !renderer.background && renderer.swap_chain) {
      Draw(renderer);
      ++frames;
    } else {
      SDL_Delay(100);
    }
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration<double>(now - report_start).count();
    if (elapsed >= 2.0) {
      LOGI("foundation frames=%llu present_calls_per_sec=%.2f interval=%.3fs (not guest FPS)",
           static_cast<unsigned long long>(frames), static_cast<double>(frames) / elapsed, elapsed);
      frames = 0;
      report_start = now;
    }
  }
  Shutdown(renderer);
  return 0;
}
