#include <SDL3/SDL.h>
#include <android/dlext.h>
#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>
#include <string>

namespace {

constexpr const char* kTag = "Dirt2Turnip";

std::string get_native_library_dir() {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (!env || !activity) {
        return {};
    }

    std::string result;
    jclass activity_cls = env->GetObjectClass(activity);
    jmethodID get_app_info = env->GetMethodID(
        activity_cls, "getApplicationInfo", "()Landroid/content/pm/ApplicationInfo;");
    jobject app_info = get_app_info ? env->CallObjectMethod(activity, get_app_info) : nullptr;

    if (app_info && !env->ExceptionCheck()) {
        jclass app_info_cls = env->GetObjectClass(app_info);
        jfieldID native_dir_field = env->GetFieldID(
            app_info_cls, "nativeLibraryDir", "Ljava/lang/String;");
        auto native_dir_str = native_dir_field
            ? static_cast<jstring>(env->GetObjectField(app_info, native_dir_field))
            : nullptr;

        if (native_dir_str && !env->ExceptionCheck()) {
            const char* chars = env->GetStringUTFChars(native_dir_str, nullptr);
            if (chars) {
                result = chars;
                env->ReleaseStringUTFChars(native_dir_str, chars);
            }
            env->DeleteLocalRef(native_dir_str);
        }
        env->DeleteLocalRef(app_info_cls);
        env->DeleteLocalRef(app_info);
    }

    if (env->ExceptionCheck()) {
        env->ExceptionClear();
    }
    env->DeleteLocalRef(activity_cls);
    env->DeleteLocalRef(activity);
    return result;
}

__attribute__((constructor))
void preload_turnip_driver() {
    std::string native_dir = get_native_library_dir();
    if (native_dir.empty()) {
        __android_log_print(ANDROID_LOG_WARN, kTag, "nativeLibraryDir unavailable; skipping Turnip preload");
        return;
    }

    std::string turnip_path = native_dir + "/libvulkan_turnip.so";
    void* handle = dlopen(turnip_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        __android_log_print(
            ANDROID_LOG_WARN,
            kTag,
            "dlopen(%s) failed: %s",
            turnip_path.c_str(),
            dlerror());
    } else {
        __android_log_print(ANDROID_LOG_INFO, kTag, "Preloaded %s", turnip_path.c_str());
    }
}

}  // namespace
