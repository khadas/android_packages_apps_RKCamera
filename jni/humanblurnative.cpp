#include "jni.h"
#include <stdlib.h>
#include "humanblur.h"
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <android/hardware_buffer.h>
#include <android/hardware_buffer_jni.h>


#define TAG "humanblur_jni"

#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG,TAG ,__VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,TAG ,__VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN,TAG ,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,TAG ,__VA_ARGS__)
#define LOGF(...) __android_log_print(ANDROID_LOG_FATAL,TAG ,__VA_ARGS__)

#ifdef __cplusplus
extern "C" {
#endif
JNIEXPORT void JNICALL
Java_com_android_camera_HumanBlur_nativeInit(JNIEnv* env, jobject thiz,jbyteArray data) {
    // LOGD("%s %d",__FUNCTION__,__LINE__);
    jbyte* bufferPtr = env->GetByteArrayElements(data, NULL);
    int size = env->GetArrayLength(data);
    // LOGD("%s %d size:%d",__FUNCTION__,__LINE__,size);
    initHumanBlur((unsigned char *)bufferPtr,size);
}

JNIEXPORT void JNICALL
Java_com_android_camera_HumanBlur_nativeDeInit(JNIEnv* env) {
    // LOGD("%s",__FUNCTION__);
    destroyHumanBlur();
}

JNIEXPORT void JNICALL
Java_com_android_camera_HumanBlur_nativeProcess(JNIEnv* env,jobject thiz,jobject hardware_buffer,jbyteArray data) {
    // LOGD("%s",__FUNCTION__);
    // LOGD("%s %d",__FUNCTION__,__LINE__);
    jbyte* outbuf = env->GetByteArrayElements(data, NULL);
    int size = env->GetArrayLength(data);
    // LOGD("%s %d size:%d",__FUNCTION__,__LINE__,size);
    AHardwareBuffer *hardwareBuffer = AHardwareBuffer_fromHardwareBuffer(env, hardware_buffer);
    if(hardwareBuffer != nullptr){
        applyHumanBlur(hardwareBuffer,(void*)outbuf,size);
    }
}
#ifdef __cplusplus
}
#endif


