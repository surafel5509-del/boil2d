#include <boil2d/platform/Platform.hpp>
#include <boil2d/core/Logger.hpp>

#if defined(SFML_SYSTEM_ANDROID)
#include <SFML/System/NativeActivity.hpp>
#include <android/native_activity.h>
#include <jni.h>
#endif

namespace boil2d
{
namespace platform
{

bool isAndroid()
{
#if defined(SFML_SYSTEM_ANDROID)
    return true;
#else
    return false;
#endif
}

void vibrate(int milliseconds)
{
#if defined(SFML_SYSTEM_ANDROID)
    ANativeActivity* activity = sf::getNativeActivity();
    if (!activity || !activity->vm || !activity->clazz) return;

    JavaVM* vm = activity->vm;
    JNIEnv* env = nullptr;
    JavaVMAttachArgs attachArgs;
    attachArgs.version = JNI_VERSION_1_6;
    attachArgs.name = "boil2d-vibrate";
    attachArgs.group = nullptr;
    if (vm->AttachCurrentThread(&env, &attachArgs) == JNI_ERR) return;

    jclass nativeActivityClass = env->FindClass("android/app/NativeActivity");
    jclass contextClass = env->FindClass("android/content/Context");
    jfieldID serviceField = env->GetStaticFieldID(contextClass, "VIBRATOR_SERVICE",
                                                  "Ljava/lang/String;");
    jobject serviceName = env->GetStaticObjectField(contextClass, serviceField);
    jmethodID getService = env->GetMethodID(nativeActivityClass, "getSystemService",
                                            "(Ljava/lang/String;)Ljava/lang/Object;");
    jobject vibrator = env->CallObjectMethod(activity->clazz, getService, serviceName);

    jclass vibratorClass = env->FindClass("android/os/Vibrator");
    jmethodID vibrateMethod = env->GetMethodID(vibratorClass, "vibrate", "(J)V");
    env->CallVoidMethod(vibrator, vibrateMethod, static_cast<jlong>(milliseconds));

    vm->DetachCurrentThread();
#else
    (void)milliseconds;
#endif
}

void keepScreenOn(bool enabled)
{
#if defined(SFML_SYSTEM_ANDROID)
    // activity.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
    // FLAG_KEEP_SCREEN_ON = 0x00000080
    ANativeActivity* activity = sf::getNativeActivity();
    if (!activity || !activity->vm || !activity->clazz) return;

    JavaVM* vm = activity->vm;
    JNIEnv* env = nullptr;
    JavaVMAttachArgs attachArgs;
    attachArgs.version = JNI_VERSION_1_6;
    attachArgs.name = "boil2d-keepscreen";
    attachArgs.group = nullptr;
    if (vm->AttachCurrentThread(&env, &attachArgs) == JNI_ERR) return;

    jclass activityClass = env->GetObjectClass(activity->clazz);
    jmethodID getWindow = env->GetMethodID(activityClass, "getWindow", "()Landroid/view/Window;");
    jobject window = env->CallObjectMethod(activity->clazz, getWindow);

    jclass windowClass = env->FindClass("android/view/Window");
    jmethodID addFlags = env->GetMethodID(windowClass, "addFlags", "(I)V");
    jmethodID clearFlags = env->GetMethodID(windowClass, "clearFlags", "(I)V");
    if (enabled)
        env->CallVoidMethod(window, addFlags, static_cast<jint>(0x00000080));
    else
        env->CallVoidMethod(window, clearFlags, static_cast<jint>(0x00000080));

    vm->DetachCurrentThread();
#else
    (void)enabled;
#endif
}

std::string externalStoragePath()
{
#if defined(SFML_SYSTEM_ANDROID)
    ANativeActivity* activity = sf::getNativeActivity();
    return activity ? std::string(activity->internalDataPath ? activity->internalDataPath : "") : std::string();
#else
    return std::string();
#endif
}

} // namespace platform
} // namespace boil2d
