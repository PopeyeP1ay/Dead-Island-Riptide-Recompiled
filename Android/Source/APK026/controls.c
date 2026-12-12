#include <jni.h>
#include <SDL3/SDL.h>
#include <android/log.h>
#include <stdint.h>
#include <dlfcn.h>
static SDL_Joystick *pad;
static SDL_JoystickID id;
#define JNI(name) Java_com_popeyeplay_riptide_RiptideActivity_##name
JNIEXPORT jboolean JNICALL JNI(padReady)(JNIEnv *e,jclass cls){
    if(!(SDL_WasInit(SDL_INIT_GAMEPAD)&SDL_INIT_GAMEPAD)) return JNI_FALSE;
    if(pad) return JNI_TRUE;
    SDL_VirtualJoystickDesc d; SDL_INIT_INTERFACE(&d);
    d.type=SDL_JOYSTICK_TYPE_GAMEPAD;d.naxes=6;d.nbuttons=15;
    d.axis_mask=0x3f;d.button_mask=0x7fff;d.name="POPEYEPLAY Touch Controller";
    id=SDL_AttachVirtualJoystick(&d);
    if(!id){__android_log_print(ANDROID_LOG_ERROR,"Riptide025","Attach: %s",SDL_GetError());return JNI_FALSE;}
    pad=SDL_OpenJoystick(id);
    if(!pad||!SDL_IsGamepad(id)){if(pad)SDL_CloseJoystick(pad);pad=NULL;SDL_DetachVirtualJoystick(id);return JNI_FALSE;}
    SDL_SetJoystickVirtualAxis(pad,4,-32768);SDL_SetJoystickVirtualAxis(pad,5,-32768);
    __android_log_print(ANDROID_LOG_INFO,"Riptide025","Virtual Xbox controller attached id=%u",id);
    return JNI_TRUE;
}
JNIEXPORT void JNICALL JNI(padAxis)(JNIEnv*e,jclass cls,jint a,jint v){if(pad&&(SDL_WasInit(SDL_INIT_GAMEPAD)&SDL_INIT_GAMEPAD)&&a>=0&&a<6) SDL_SetJoystickVirtualAxis(pad,a,(Sint16)v);}
JNIEXPORT void JNICALL JNI(padButton)(JNIEnv*e,jclass cls,jint b,jboolean d){if(pad&&(SDL_WasInit(SDL_INIT_GAMEPAD)&SDL_INIT_GAMEPAD)&&b>=0&&b<15)SDL_SetJoystickVirtualButton(pad,b,d);}
JNIEXPORT jlong JNICALL JNI(presentCount)(JNIEnv*e,jclass cls){void *h=dlopen("librexgpu-xenos-vulkan.so",RTLD_NOW|RTLD_NOLOAD);if(!h)return -1;uint64_t(*count)(void)=(uint64_t(*)(void))dlsym(h,"popeye_present_count");jlong n=count?(jlong)count():-1;dlclose(h);return n;}
