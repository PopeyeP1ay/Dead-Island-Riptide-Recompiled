// Riptide - ReXGlue Recompiled Project

#include <rex/app/title_app.h>

#include "generated/default/Riptide_init.h"

#ifdef RIPTIDE_MOBILE_RENDERER_EXPERIMENT
#include <native_x_renderer/native_x_renderer.h>
#if defined(__ANDROID__) && defined(RIPTIDE_NATIVE_X_TRACE)
#include <sys/system_properties.h>
#endif
#endif

#ifdef RIPTIDE_MOBILE_RENDERER_EXPERIMENT
namespace {

const native_x_renderer::Profile kRiptideNativeXProfile = [] {
  native_x_renderer::Profile profile;
  profile.game = "Dead Island Riptide";
  profile.xdk_version = "2.0.21250.0";

  auto& device = profile.device;
  device.command_buffer_write = 48;
  device.vs_constants_dirty = 0;
  device.ps_constants_dirty = 8;
  device.fetch_constants_dirty = 24;
  device.fetch_dirty_slot0_bit = 31;
  device.fetch_constants = 1152;
  device.vs_float_constants = 1920;
  device.ps_float_constants = 6016;
  device.bool_loop_constants = 10112;
  device.index_buffer = 12288;
  device.vertex_buffers = 10392;
  device.vertex_declaration = 12240;
  device.vertex_shader = 13072;
  device.pixel_shader = 13068;
  device.textures = 12920;
  device.render_targets = 12816;
  device.depth_stencil = 12832;
  device.register_groups[0] = {10368, 0x2000, 19};
  device.register_groups[1] = {10444, 0x2100, 21};
  device.register_groups[2] = {10528, 0x2180, 5};
  device.register_groups[3] = {10548, 0x2200, 12};
  device.register_groups[4] = {10596, 0x2280, 21};
  device.register_groups[5] = {10680, 0x2300, 38};
  device.register_groups[6] = {10832, 0x2380, 8};

  // Confirmed from sub_827407D0, sub_82740860, sub_82740BF0 and
  // sub_82749AB0. Texture fetch words are at texture+28; bool/loop constants
  // are the four words beginning at device+10112.
  profile.objects.texture_fetch = 28;
  profile.objects.surface_info = 24;
  profile.objects.surface_color_depth_info = 28;
  profile.objects.surface_size = 36;
  // Surface headers differ from texture fetch descriptors. The surface header
  // writer at 0x82749384 packs width at bit 18 and height at bit 3; ClearF
  // (0x8274CE54) extracts those same fields. The texture layout made a 1280x720
  // surface appear as 8161x5753.
  profile.objects.surface_width_minus_one = {18, 14};
  profile.objects.surface_height_minus_one = {3, 15};
  return profile;
}();

}  // namespace
#endif

class RiptideApp : public rex::app::TitleApp {
 public:
  RiptideApp() : TitleApp("Riptide", kPPCImageConfig) {
#ifdef RIPTIDE_MOBILE_RENDERER_EXPERIMENT
    native_x_renderer::SetProfile(kRiptideNativeXProfile);
#endif
  }

#ifdef RIPTIDE_MOBILE_RENDERER_EXPERIMENT
 protected:
  [[nodiscard]] rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    REX_TRY_VOID(TitleApp::OnConfigure(settings));
    REX_TRY_VOID(native_x_renderer::RegisterSettings(settings));
    // NativeXRenderer is init-only and defaults off in the reusable library.
    // This separate experimental Riptide build has the mapped profile and opts in here.
    // RIPTIDE041: The activity supplies the selected renderer at launch.
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "native_x_renderer.enabled", "false"));
    // The launcher supplies both internal scales. Keep them configurable.
#if defined(__ANDROID__) && defined(RIPTIDE_NATIVE_X_TRACE)
    char trace[PROP_VALUE_MAX]{};
    if (__system_property_get("debug.riptide.trace", trace) == 1 && trace[0] == '1') {
    // Temporary, one-frame XDK call capture for bring-up APKs. Keep this disabled
    // in playable/performance builds; it adds per-call instrumentation overhead.
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kLock, "native_x_renderer.trace", "true"));
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kLock, "native_x_renderer.trace_interval", "30"));
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kLock, "native_x_renderer.trace_dump_at", "90"));
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kLock, "native_x_renderer.verify", "true"));
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kLock, "native_x_renderer.verify_at", "120"));
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kLock, "native_x_renderer.verify_frames", "1"));
    }
#endif
    return settings.SetText(rex::SettingLayer::kTitle, "gpu.driver", "vulkan");
  }

  rex::AppSysRequirements GetRequirements() const override {
    // The normal ReXGlue/Xenos build is unchanged when this experiment is off.
    return TitleApp::GetRequirements();
  }

  void OnRegisterModules(std::vector<rex::IModule*>& modules) override {
    TitleApp::OnRegisterModules(modules);
    native_x_renderer::RegisterModules(modules);
  }
#endif
};

REX_TITLE_APP(RiptideApp)
