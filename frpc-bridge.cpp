#include <jni.h>
#include <cstdint>
#include <android/log.h>

#include "libfrpc.h"

#define LOG_TAG "FrpcBridgeJNI"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static JavaVM* g_vm = nullptr;
static jobject g_callback = nullptr;
static jmethodID g_invoke = nullptr;

static void onStatusChanged(const char* event, const char* configPath) {
    if (g_vm == nullptr || g_callback == nullptr || g_invoke == nullptr) {
        LOGE("callback invoked before initialization");
        return;
    }

    JNIEnv* env = nullptr;
    bool attached = false;
    if (g_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            LOGE("AttachCurrentThread failed");
            return;
        }
        attached = true;
    }

    jstring jEvent = env->NewStringUTF(event ? event : "");
    jstring jPath  = env->NewStringUTF(configPath ? configPath : "");

    env->CallVoidMethod(g_callback, g_invoke, jEvent, jPath);

    env->DeleteLocalRef(jEvent);
    env->DeleteLocalRef(jPath);

    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
    }

    if (attached) g_vm->DetachCurrentThread();
}

JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void* /*reserved*/) {
    g_vm = vm;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT jlong JNICALL
Java_cc_cybereflex_frpc_ui_core_platform_NativeFrpcBridge_newClientManager(
    JNIEnv* env, jobject /*thiz*/, jstring level, jobject callback
) {
    const char* levelStr = env->GetStringUTFChars(level, nullptr);
    if(g_callback != nullptr) {
        env->DeleteGlobalRef(g_callback);
        g_callback = nullptr;
        g_invoke = nullptr;
    }

    g_callback = env->NewGlobalRef(callback);
    jclass cbClass = env->GetObjectClass(callback);
    g_invoke = env->GetMethodID(cbClass, "invoke", "(Ljava/lang/String;Ljava/lang/String;)V");
    env->DeleteLocalRef(cbClass);

    if (g_invoke == nullptr) {
        LOGE("GetMethodID for invoke failed");
        env->DeleteGlobalRef(g_callback);
        g_callback = nullptr;
        env->ReleaseStringUTFChars(level, levelStr);
        return 0;
    }

    uintptr_t handle = NewClientManager(const_cast<char*>(levelStr), onStatusChanged);
    env->ReleaseStringUTFChars(level, levelStr);
    return static_cast<jlong>(handle);
}

extern "C" JNIEXPORT void JNICALL
Java_cc_cybereflex_frpc_ui_core_platform_NativeFrpcBridge_destroyClientManager(
    JNIEnv* env, jobject /*thiz*/, jlong handle
) {
    if (handle != 0) {
        DestroyClientManager(static_cast<uintptr_t>(handle));
    }
    if (g_callback != nullptr) {
        env->DeleteGlobalRef(g_callback);
        g_callback = nullptr;
        g_invoke = nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_cc_cybereflex_frpc_ui_core_platform_NativeFrpcBridge_startClient(
    JNIEnv* env, jobject /*thiz*/, jlong handle, jstring configPath
) {
    const char* path = env->GetStringUTFChars(configPath, nullptr);
    StartClient(static_cast<uintptr_t>(handle), const_cast<char*>(path));
    env->ReleaseStringUTFChars(configPath, path);
}

extern "C" JNIEXPORT void JNICALL
Java_cc_cybereflex_frpc_ui_core_platform_NativeFrpcBridge_stopClient(
    JNIEnv* env, jobject /*thiz*/, jlong handle, jstring configPath
) {
    const char* path = env->GetStringUTFChars(configPath, nullptr);
    StopClient(static_cast<uintptr_t>(handle), const_cast<char*>(path));
    env->ReleaseStringUTFChars(configPath, path);
}

extern "C" JNIEXPORT void JNICALL
Java_cc_cybereflex_frpc_ui_core_platform_NativeFrpcBridge_stopAllClients(
    JNIEnv* env, jobject /*thiz*/, jlong handle
) {
    StopAllClients(static_cast<uintptr_t>(handle));
}