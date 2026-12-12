#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>

JNIEXPORT void JNICALL Java_com_popeyeplay_riptide_RiptideActivity_readMetrics(
    JNIEnv* env, jclass cls, jlongArray values) {
    if (!values || (*env)->GetArrayLength(env, values) < 7) return;
    void* lib = dlopen("libRiptide.so", RTLD_NOW | RTLD_NOLOAD);
    if (!lib) return;
    void (*read)(uint64_t*) = (void (*)(uint64_t*))dlsym(lib, "riptide_frame_metrics");
    if (read) {
        uint64_t data[7];
        read(data);
        (*env)->SetLongArrayRegion(env, values, 0, 7, (const jlong*)data);
    }
    dlclose(lib);
}

JNIEXPORT jlong JNICALL Java_com_popeyeplay_riptide_RiptideActivity_renderedFrames(
    JNIEnv* env, jclass cls) {
    void* lib = dlopen("libRiptide.so", RTLD_NOW | RTLD_NOLOAD);
    if (!lib) return -1;
    uint64_t (*frames)(void) = (uint64_t (*)(void))dlsym(lib, "riptide_rendered_frames");
    jlong result = frames ? (jlong)frames() : -1;
    dlclose(lib);
    return result;
}
