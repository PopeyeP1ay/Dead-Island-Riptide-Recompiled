#if defined(__APPLE__) && !defined(_XOPEN_SOURCE)
// Darwin exposes ucontext only with a feature level set before <ucontext.h>.
#define _XOPEN_SOURCE 700
#endif

#include <rex/platform.h>
#if REX_PLATFORM_LINUX || REX_PLATFORM_MAC

#include <rex/platform/thread.h>

#if defined(__APPLE__)
#pragma clang diagnostic ignored "-Wdeprecated-declarations"  // Darwin deprecates the ucontext API
#endif

#include <cassert>
#include <memory>


#if REX_PLATFORM_ANDROID
#include <array>
#include <cstdlib>
#include <cstring>

#if !defined(__aarch64__)
#error Android fiber backend requires ARM64
#endif

extern "C" void rex_android_fiber_swap(void**, void*);

asm(R"ASM(
.text
.p2align 2
.global rex_android_fiber_swap
.hidden rex_android_fiber_swap
.type rex_android_fiber_swap, %function
rex_android_fiber_swap:
    sub sp, sp, #176
    stp x19, x20, [sp, #0]
    stp x21, x22, [sp, #16]
    stp x23, x24, [sp, #32]
    stp x25, x26, [sp, #48]
    stp x27, x28, [sp, #64]
    stp x29, x30, [sp, #80]
    stp d8, d9,   [sp, #96]
    stp d10, d11, [sp, #112]
    stp d12, d13, [sp, #128]
    stp d14, d15, [sp, #144]
    mrs x9, fpcr
    mrs x10, fpsr
    stp x9, x10, [sp, #160]

    mov x9, sp
    str x9, [x0]
    mov sp, x1

    ldp x19, x20, [sp, #0]
    ldp x21, x22, [sp, #16]
    ldp x23, x24, [sp, #32]
    ldp x25, x26, [sp, #48]
    ldp x27, x28, [sp, #64]
    ldp x29, x30, [sp, #80]
    ldp d8, d9,   [sp, #96]
    ldp d10, d11, [sp, #112]
    ldp d12, d13, [sp, #128]
    ldp d14, d15, [sp, #144]
    ldp x9, x10, [sp, #160]
    msr fpcr, x9
    msr fpsr, x10
    add sp, sp, #176
    ret
.size rex_android_fiber_swap, .-rex_android_fiber_swap
)ASM");
#endif


namespace rex::platform {

namespace {
thread_local Fiber* g_current_fiber = nullptr;
}  // namespace

Fiber* Fiber::GetCurrent() {
  return g_current_fiber;
}

Fiber* Fiber::ConvertCurrentThread() {
  auto f = std::make_unique<Fiber>();
#if !REX_PLATFORM_ANDROID
  if (getcontext(&f->context_) == -1) {
    return nullptr;
  }
#endif
  f->is_thread_fiber_ = true;
  g_current_fiber = f.get();
  return f.release();
}

Fiber* Fiber::Create(size_t stack_size, void (*entry)(void*), void* arg) {
  auto f = std::make_unique<Fiber>();
  f->entry_ = entry;
  f->arg_ = arg;
#if REX_PLATFORM_ANDROID
  f->stack_.resize(std::max<size_t>(stack_size, 65536));

  uintptr_t top = reinterpret_cast<uintptr_t>(
      f->stack_.data() + f->stack_.size());
  top &= ~uintptr_t(15);

  std::array<uint64_t, 22> frame{};
  frame[11] = reinterpret_cast<uintptr_t>(&Fiber::Trampoline);
  asm volatile("mrs %0, fpcr" : "=r"(frame[20]));
  asm volatile("mrs %0, fpsr" : "=r"(frame[21]));

  f->context_ = reinterpret_cast<void*>(top - sizeof(frame));
  std::memcpy(f->context_, frame.data(), sizeof(frame));
#else
  f->stack_.resize(stack_size);

  if (getcontext(&f->context_) == -1) {
    return nullptr;
  }
  f->context_.uc_stack.ss_sp = f->stack_.data();
  f->context_.uc_stack.ss_size = f->stack_.size();
  f->context_.uc_link = nullptr;
  makecontext(&f->context_, &Fiber::Trampoline, 0);
#endif
  return f.release();
}

/*static*/ void Fiber::Trampoline() {
  Fiber* f = g_current_fiber;
  f->entry_(f->arg_);
#if REX_PLATFORM_ANDROID
  std::abort();
#endif
}

void Fiber::SwitchTo(Fiber* target) {
  Fiber* from = g_current_fiber;
  g_current_fiber = target;
#if REX_PLATFORM_ANDROID
  rex_android_fiber_swap(&from->context_, target->context_);
#else
  swapcontext(&from->context_, &target->context_);
#endif
}

void Fiber::Destroy() {
  if (is_thread_fiber_) {
    if (g_current_fiber == this) {
      g_current_fiber = nullptr;
    }
  } else {
    assert(this != g_current_fiber && "Destroy called on the currently running fiber");
  }
  delete this;
}

}  // namespace rex::platform

#endif  // REX_PLATFORM_LINUX || REX_PLATFORM_MAC
