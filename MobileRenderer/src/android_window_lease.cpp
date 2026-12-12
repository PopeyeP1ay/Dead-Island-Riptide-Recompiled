#include "mobile_renderer/android_window_lease.h"

namespace mobile_renderer {

AndroidWindowLease::~AndroidWindowLease() {
#if defined(__ANDROID__)
  Clear();
#endif
}

#if defined(__ANDROID__)
uint64_t AndroidWindowLease::Publish(ANativeWindow* window) {
  if (window) ANativeWindow_acquire(window);
  ANativeWindow* previous;
  uint64_t result;
  {
    std::lock_guard lock(mutex_);
    previous = window_;
    window_ = window;
    result = ++generation_;
  }
  if (previous) ANativeWindow_release(previous);
  return result;
}

uint64_t AndroidWindowLease::Clear() { return Publish(nullptr); }

ANativeWindow* AndroidWindowLease::AcquireCurrent(uint64_t* generation) const {
  std::lock_guard lock(mutex_);
  if (generation) *generation = generation_;
  if (window_) ANativeWindow_acquire(window_);
  return window_;
}

void AndroidWindowLease::Release(ANativeWindow* window) {
  if (window) ANativeWindow_release(window);
}
#endif

uint64_t AndroidWindowLease::generation() const {
#if defined(__ANDROID__)
  std::lock_guard lock(mutex_);
#endif
  return generation_;
}

}  // namespace mobile_renderer
