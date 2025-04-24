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

#include <jni.h>
#include <android/log.h>
#include "humanblur.h"
#include <chrono>
#define TAG "facedetector_jni"

#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

#ifdef __cplusplus
extern "C" {
#endif

JNIEXPORT void JNICALL
Java_com_android_camera_FaceDetector_nativeInit(JNIEnv *env, jobject thiz, jstring modelFilePath) {
    auto start = std::chrono::high_resolution_clock::now();
    const char *modelFilePathStr = env->GetStringUTFChars(modelFilePath, NULL);
    LOGD("modelFilePath:%s", modelFilePathStr);

    // LOGD("Initializing face detector");
    initFaceDetector(modelFilePathStr);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    // LOGD("nativeInit execution time: %.2f ms", elapsed.count());
}

JNIEXPORT void JNICALL
Java_com_android_camera_FaceDetector_nativeDeInit(JNIEnv *env, jobject thiz) {
    auto start = std::chrono::high_resolution_clock::now();
    // LOGD("Deinitializing face detector");
    destroyFaceDetector();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    // LOGD("nativeDeInit execution time: %.2f ms", elapsed.count());
}

JNIEXPORT jint JNICALL
Java_com_android_camera_FaceDetector_nativeDetectFaces(JNIEnv *env, jobject thiz, jobject inHardwareBuffer) {
    auto start = std::chrono::high_resolution_clock::now();
    // LOGD("Detecting faces");
    AHardwareBuffer *hardwareBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBuffer);
    if(hardwareBuffer == nullptr){
        LOGD("Hardware buffer is null");
        return 0;
    }
    int faceCount = findFaces(hardwareBuffer);
    // LOGD("Face count: %d", faceCount);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    // LOGD("nativeDetectFaces execution time: %.2f ms", elapsed.count());
    return faceCount;
}

#ifdef __cplusplus
}
#endif 
