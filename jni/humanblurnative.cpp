/*
 * Copyright 2025 Rockchip Electronics S.LSI Co. LTD
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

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
    jbyte* bufferPtr = env->GetByteArrayElements(data, NULL);
    int size = env->GetArrayLength(data);
    initHumanBlur((unsigned char *)bufferPtr,size);
}

JNIEXPORT void JNICALL
Java_com_android_camera_HumanBlur_nativeDeInit(JNIEnv* env) {
    destroyHumanBlur();
}

JNIEXPORT void JNICALL
Java_com_android_camera_HumanBlur_nativeProcess(JNIEnv* env, jobject thiz, jobject hardware_buffer, jbyteArray data) {
    jbyte* outbuf = env->GetByteArrayElements(data, NULL);
    int size = env->GetArrayLength(data);
    AHardwareBuffer *hardwareBuffer = AHardwareBuffer_fromHardwareBuffer(env, hardware_buffer);
    if(hardwareBuffer != nullptr){
        applyHumanBlur(hardwareBuffer, (void*)outbuf, size);
    }
    env->ReleaseByteArrayElements(data, outbuf, 0);
}

JNIEXPORT void JNICALL
Java_com_android_camera_PreviewHumanBlur_nativeInit(JNIEnv* env, jobject thiz,jbyteArray data) {
    jbyte* bufferPtr = env->GetByteArrayElements(data, NULL);
    int size = env->GetArrayLength(data);
    initPreview((unsigned char *)bufferPtr,size);
}

JNIEXPORT void JNICALL
Java_com_android_camera_PreviewHumanBlur_nativeDeInit(JNIEnv* env) {
    destroyPreview();
}

JNIEXPORT jobject JNICALL
Java_com_android_camera_PreviewHumanBlur_nativeProcessPreview(JNIEnv* env, jobject thiz, jobject hardware_buffer) {
    AHardwareBuffer *hardwareBuffer = AHardwareBuffer_fromHardwareBuffer(env, hardware_buffer);
    if(hardwareBuffer != nullptr){
        return AHardwareBuffer_toHardwareBuffer(env, processPreview(hardwareBuffer));
    }
    return nullptr;
}

#ifdef __cplusplus
}
#endif


