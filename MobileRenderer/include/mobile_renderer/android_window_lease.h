#pragma once

#if defined(__ANDROID__)
#include <android/native_window.h>
#endif

#include <cstdint>
#include <mutex>

namespace mobile_renderer {

// Owns a reference to SDL's current Android window. SDL may drop its reference
// as soon as a surface is destroyed, so renderer work must hold its own lease.
// A generation changes on every publish/clear and lets the render thread detect
// stale swapchains without retaining pointers into Java activity state.
class AndroidWindowLease final {
 public:
  AndroidWindowLease() = default;
  ~AndroidWindowLease();
  AndroidWindowLease(const AndroidWindowLease&) = delete;
  AndroidWindowLease& operator=(const AndroidWindowLease&) = delete;

#if defined(__ANDROID__)
  uint64_t Publish(ANativeWindow* window);
  uint64_t Clear();
  ANativeWindow* AcquireCurrent(uint64_t* generation = nullptr) const;
  static void Release(ANativeWindow* window);
#endif

  uint64_t generation() const;

 private:
#if defined(__ANDROID__)
  mutable std::mutex mutex_;
  ANativeWindow* window_ = nullptr;
#endif
  uint64_t generation_ = 0;
};

}  // namespace mobile_renderer
