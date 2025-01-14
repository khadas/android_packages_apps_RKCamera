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

#include "RkCameraAlgoJNI.h"

using namespace std;

rkxcam_context mContextFace = 0;
rkxcam_init_params mInitFaceParams;
rkxcam_proc_params mProcFaceParams;
rkxcam_imgbuf_info &mSrcFaceBufInfo = mProcFaceParams.stSrcImgInfos[0];
rkxcam_imgbuf_info &mDstFaceBufInfo = mProcFaceParams.stDstImgInfos[0];
rkxcam_bfc_cfg *mConfigFace = nullptr;
rkxcam_bfc_face_att mFaceAttr;
rkxcam_context mContextStyle = 0;
rkxcam_init_params mInitStyleParams;
rkxcam_proc_params mProcStyleParams;
rkxcam_imgbuf_info &mSrcStyleBufInfo = mProcStyleParams.stSrcImgInfos[0];
rkxcam_imgbuf_info &mDstStyleBufInfo = mProcStyleParams.stDstImgInfos[0];
rkxcam_bfc_cfg *mConfigStyle = nullptr;
rkxcam_bfc_style_attr mStyleAttr;
const char *mModelsPath = nullptr;
android::sp<android::GraphicBuffer> mFaceGraphicBuffer;
AHardwareBuffer* mFaceOutBuffer;
void* mFaceOutVirtualAddress;
int mFaceOutFd;
int nProcIdx = 0;

void saveNV12ToFile(void* outAddress, int width, int height, const std::string& filePath) {
    size_t ySize = width * height;
    size_t uvSize = width * height / 2;

    std::ofstream outFile(filePath, std::ios::out | std::ios::binary);
    if (!outFile) {
        LOGE("Failed to open file:%s", filePath.c_str());
        return;
    }

    outFile.write(reinterpret_cast<char*>(outAddress), ySize);
    outFile.write(reinterpret_cast<char*>(outAddress) + ySize, uvSize);

    outFile.close();
    LOGD("File saved successfully:%s", filePath.c_str());
}

void convertNV12ToNV21(void* outVirtualAddress, int width, int height) {
    int y_size = width * height;
    int uv_size = (width / 2) * (height / 2) * 2;

    uint8_t* data = static_cast<uint8_t*>(outVirtualAddress);

    for (int i = 0; i < uv_size; i += 2) {
        std::swap(data[y_size + i], data[y_size + i + 1]);
    }
}

JNIEXPORT jboolean JNICALL native_init_face(JNIEnv * env, jobject thiz, jstring modelsPath, jint width, jint height)
{
    LOGD("native_init_face");
    mModelsPath = env->GetStringUTFChars(modelsPath, 0);
    int ret = -1;
    //ret = rkxcam_set_cache_path(mContextFace, mModelsPath, 1);
    ret = rkxcam_set_cache_path(mContextFace, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    mFaceGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mFaceGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mFaceOutBuffer = AHardwareBuffer_from_GraphicBuffer(mFaceGraphicBuffer.get());
    if (mFaceOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mFaceOutFd = AHardwareBuffer_getNativeHandle(mFaceOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mFaceOutBuffer, &outDesc);
    LOGD("native_init_face out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mFaceOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mFaceOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    mInitFaceParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    mInitFaceParams.nExtenFlag = 0;
    int order = 0;
    mInitFaceParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_BFC;
    mInitFaceParams.nModNumInPipe = 1;
    LOGD("rkxcam_init face");
    ret = rkxcam_init(&mContextFace, &mInitFaceParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() face %d, Please check the API parameters!\n", ret);
        return false;
    }
    mConfigFace = (rkxcam_bfc_cfg *)rkxcam_get_default_cfg(mContextFace, 0, RKXCAM_MODULE_AI_BFC);
    mConfigFace->bEnableBFC = 1;
    mConfigFace->eMode = RKXCAM_BFC_MODE_FACE_VIDEO;
    LOGD("native_init_face success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_face(JNIEnv * env, jobject thiz, jobject rkFaceData) {
    LOGD("native_proc_face");
    int ret = -1;
    jclass clazz = env->GetObjectClass(rkFaceData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    jfieldID widthField = env->GetFieldID(clazz, "width", "I");
    jfieldID heightField = env->GetFieldID(clazz, "height", "I");
    jfieldID smoothField = env->GetFieldID(clazz, "smooth", "I");
    jfieldID faceWhiteningField = env->GetFieldID(clazz, "faceWhitening", "I");
    jfieldID faceSlimField = env->GetFieldID(clazz, "faceSlim", "I");
    jfieldID eyeZoomField = env->GetFieldID(clazz, "eyeZoom", "I");
    jfieldID lipStickField = env->GetFieldID(clazz, "lipStick", "I");
    jfieldID blusherField = env->GetFieldID(clazz, "blusher", "I");
    int width = env->GetIntField(rkFaceData, widthField);
    int height = env->GetIntField(rkFaceData, heightField);

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkFaceData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    //get in fd
    LOGE("in AHardwareBuffer_getNativeHandle start");
    int inFd = AHardwareBuffer_getNativeHandle(inBuffer)->data[0];
    LOGE("in AHardwareBuffer_getNativeHandle done");
    //get in address
    void* inVirtualAddress;
    LOGE("in AHardwareBuffer_lock start");
    int inResult = AHardwareBuffer_lock(inBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &inVirtualAddress);
    LOGE("in AHardwareBuffer_lock done");
    if (inResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return nullptr;
    }

    //get out fd
    //get out address

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inFd, mFaceOutFd, inVirtualAddress, mFaceOutVirtualAddress);

    mFaceAttr.nBlusher = env->GetIntField(rkFaceData, blusherField);
    mFaceAttr.nEyeZoom = env->GetIntField(rkFaceData, eyeZoomField);
    mFaceAttr.nFaceSlim = env->GetIntField(rkFaceData, faceSlimField);
    mFaceAttr.nFaceWhitening = env->GetIntField(rkFaceData, faceWhiteningField);
    mFaceAttr.nLipstick = env->GetIntField(rkFaceData, lipStickField);
    mFaceAttr.nSmooth = env->GetIntField(rkFaceData, smoothField);
    mConfigFace->sFaceAttr = mFaceAttr;

    mSrcFaceBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    mSrcFaceBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    mSrcFaceBufInfo.nPixWid = width;
    mSrcFaceBufInfo.nPixHgt = height;
    mSrcFaceBufInfo.nEleDepth = 8;
    mSrcFaceBufInfo.nAlignment = 1;
    mSrcFaceBufInfo.nPlaneNum = 2;
    mSrcFaceBufInfo.aWidStrides[0] = width;
    mSrcFaceBufInfo.aWidStrides[1] = width / 2;
    mSrcFaceBufInfo.aHgtStrides[0] = height;
    mSrcFaceBufInfo.aHgtStrides[1] = height / 2;
    mSrcFaceBufInfo.nFdValue = inFd;
    mSrcFaceBufInfo.nFdIndex++;
    mSrcFaceBufInfo.nBufferSize = width * height * 3 /2;
    mSrcFaceBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    mSrcFaceBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) +
            width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &mSrcFaceBufInfo);
    memcpy(&mDstFaceBufInfo, &mSrcFaceBufInfo, sizeof(rkxcam_imgbuf_info));

    mDstFaceBufInfo.nFdValue = mFaceOutFd;
    mDstFaceBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(mFaceOutVirtualAddress);
    mDstFaceBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(mFaceOutVirtualAddress) +
        width * height;

    mProcFaceParams.nSrcImgNum = 1;
    mProcFaceParams.nDstImgNum = 1;
    mProcFaceParams.nProcIdx = nProcIdx;
    nProcIdx++;
    mProcFaceParams.bEnablePropControl = 0;
    mProcFaceParams.bEnableSliderControl = 0;

    /*std::string inFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_in_nv12.yuv";
    LOGD("inFilePath:%s", inFilePath.c_str());
    saveNV12ToFile(inVirtualAddress, width, height, inFilePath);*/

    ret = rkxcam_proc(mContextFace, &mProcFaceParams);
    LOGD("rkxcam_proc mContextFace ret:%d", ret);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
        return nullptr;
    }

    /*std::string faceFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_face_nv12.yuv";
    LOGD("faceFilePath:%s", faceFilePath.c_str());
    saveNV12ToFile(outVirtualAddress, width, height, faceFilePath);*/
    convertNV12ToNV21(mFaceOutVirtualAddress, width, height);
    AHardwareBuffer_unlock(inBuffer, nullptr);
    //AHardwareBuffer_release(inBuffer);
    return AHardwareBuffer_toHardwareBuffer(env, mFaceOutBuffer);
}


JNIEXPORT jboolean JNICALL native_destroy_face(JNIEnv * env, jobject thiz) {
    LOGD("native_destroy_face");
    int ret = rkxcam_deinit(mContextFace);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() face %d\n", ret);
        return 0;
    }
    mContextFace = NULL;
    if (mSrcFaceBufInfo.aPlaneAddrs[0] != NULL) {
        free(mSrcFaceBufInfo.aPlaneAddrs[0]);
        mSrcFaceBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mSrcFaceBufInfo.aPlaneAddrs[1] != NULL) {
        free(mSrcFaceBufInfo.aPlaneAddrs[1]);
        mSrcFaceBufInfo.aPlaneAddrs[1] = NULL;
    }
    if (mDstFaceBufInfo.aPlaneAddrs[0] != NULL) {
        free(mDstFaceBufInfo.aPlaneAddrs[0]);
        mDstFaceBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mDstFaceBufInfo.aPlaneAddrs[1] != NULL) {
        free(mDstFaceBufInfo.aPlaneAddrs[1]);
        mDstFaceBufInfo.aPlaneAddrs[1] = NULL;
    }
    mConfigFace = nullptr;
    LOGD("native_destroy_face success");
    return true;
}

/*JNIEXPORT jboolean JNICALL native_init_style(JNIEnv * env, jobject thiz, jstring modelsPath)
{
    LOGD("native_init_style");
    mModelsPath = env->GetStringUTFChars(modelsPath, 0);
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextStyle, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() style %d, Please check the API parameters!\n", ret);
        return false;
    }
    mInitStyleParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    mInitStyleParams.nExtenFlag = 0;
    int order = 0;
    mInitStyleParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_BFC;
    mInitStyleParams.nModNumInPipe = 1;
    LOGD("rkxcam_init style");
    ret = rkxcam_init(&mContextStyle, &mInitStyleParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() style %d, Please check the API parameters!\n", ret);
        return false;
    }
    mConfigStyle = (rkxcam_bfc_cfg *)rkxcam_get_default_cfg(mContextStyle, 0, RKXCAM_MODULE_AI_BFC);
    mConfigStyle->bEnableBFC = 1;
    mConfigStyle->eMode = RKXCAM_BFC_MODE_STYLE_FILTER;
    LOGD("native_init_style success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_style(JNIEnv * env, jobject thiz, jobject rkStyleData) {
    LOGD("native_proc_style");
    int ret = -1;
    jclass clazz = env->GetObjectClass(rkStyleData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    jfieldID widthField = env->GetFieldID(clazz, "width", "I");
    jfieldID heightField = env->GetFieldID(clazz, "height", "I");
    jfieldID styleModeField = env->GetFieldID(clazz, "styleMode", "I");
    jfieldID saturationField = env->GetFieldID(clazz, "saturation", "I");
    jfieldID contrastField = env->GetFieldID(clazz, "contrast", "I");
    jfieldID brightnessield = env->GetFieldID(clazz, "brightness", "I");
    jfieldID temperatureField = env->GetFieldID(clazz, "temperature", "I");
    int width = env->GetIntField(rkStyleData, widthField);
    int height = env->GetIntField(rkStyleData, heightField);

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkStyleData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    //get in fd
    int inFd = AHardwareBuffer_getNativeHandle(inBuffer)->data[0];
    //get in address
    void* inVirtualAddress;
    AHardwareBuffer_Desc inDesc;
    AHardwareBuffer_describe(inBuffer, &inDesc);
    //LOGD("in buffer width is : %d, buffer height is : %d", inDesc.width, inDesc.height);
    int inResult = AHardwareBuffer_lock(inBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_RARELY, -1, nullptr, &inVirtualAddress);
    if (inResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return nullptr;
    }

    //get out AHardwareBuffer
    //HAL_PIXEL_FORMAT_YCrCb_420_SP --- NV21
    android::sp<android::GraphicBuffer> graphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    AHardwareBuffer* outBuffer = AHardwareBuffer_from_GraphicBuffer(graphicBuffer.get());
    if (outBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    //get out fd
    int outFd = AHardwareBuffer_getNativeHandle(outBuffer)->data[0];
    //get out address
    void* outVirtualAddress;
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(outBuffer, &outDesc);
    //LOGD("in buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(outBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_RARELY, -1, nullptr, &outVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return nullptr;
    }
    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inFd, outFd, inVirtualAddress, outVirtualAddress);

    rkxcam_bfc_style style = static_cast<rkxcam_bfc_style>(env->GetIntField(rkStyleData, styleModeField));
    mStyleAttr.eStyle = style;
    mStyleAttr.nSaturation = env->GetIntField(rkStyleData, saturationField);
    mStyleAttr.nContrast = env->GetIntField(rkStyleData, contrastField);
    mStyleAttr.nBrightness = env->GetIntField(rkStyleData, brightnessield);
    mStyleAttr.nTemperature = env->GetIntField(rkStyleData, temperatureField);
    mConfigStyle->sStyleAttr = mStyleAttr;

    mSrcStyleBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    mSrcStyleBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    mSrcStyleBufInfo.nPixWid = width;
    mSrcStyleBufInfo.nPixHgt = height;
    mSrcStyleBufInfo.nEleDepth = 8;
    mSrcStyleBufInfo.nAlignment = 1;
    mSrcStyleBufInfo.nPlaneNum = 2;
    mSrcStyleBufInfo.aWidStrides[0] = width;
    mSrcStyleBufInfo.aWidStrides[1] = width / 2;
    mSrcStyleBufInfo.aHgtStrides[0] = height;
    mSrcStyleBufInfo.aHgtStrides[1] = height / 2;
    mSrcStyleBufInfo.nFdValue = inFd;
    mSrcStyleBufInfo.nFdIndex++;
    mSrcStyleBufInfo.nBufferSize = width * height * 3 /2;
    mSrcStyleBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    mSrcStyleBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) +
            width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &mSrcStyleBufInfo);
    memcpy(&mDstStyleBufInfo, &mSrcStyleBufInfo, sizeof(rkxcam_imgbuf_info));

    mDstStyleBufInfo.nFdValue = outFd;
    mDstStyleBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(outVirtualAddress);
    mDstStyleBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(outVirtualAddress) +
        width * height;

    mProcStyleParams.nSrcImgNum = 1;
    mProcStyleParams.nDstImgNum = 1;
    mProcStyleParams.nProcIdx = nProcIdx;
    nProcIdx++;
    mProcStyleParams.bEnablePropControl = 0;
    mProcStyleParams.bEnableSliderControl = 0;

    std::string inFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_in_nv12.yuv";
    LOGD("inFilePath:%s", inFilePath.c_str());
    saveNV12ToFile(inVirtualAddress, width, height, inFilePath);

    ret = rkxcam_proc(mContextStyle, &mProcStyleParams);
    LOGD("rkxcam_proc mContextStyle ret:%d", ret);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_proc() style %d, Please check the API parameters!\n", ret);
        return nullptr;
    }
    convertNV12ToNV21(outVirtualAddress, width, height);
    return AHardwareBuffer_toHardwareBuffer(env, outBuffer);
}


JNIEXPORT jboolean JNICALL native_destroy_style(JNIEnv * env, jobject thiz) {
    LOGD("native_destroy_style");
    int ret = rkxcam_deinit(mContextStyle);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() style %d\n", ret);
        return 0;
    }
    mContextStyle = NULL;
    if (mSrcStyleBufInfo.aPlaneAddrs[0] != NULL) {
        free(mSrcStyleBufInfo.aPlaneAddrs[0]);
        mSrcStyleBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mSrcStyleBufInfo.aPlaneAddrs[1] != NULL) {
        free(mSrcStyleBufInfo.aPlaneAddrs[1]);
        mSrcStyleBufInfo.aPlaneAddrs[1] = NULL;
    }
    if (mDstStyleBufInfo.aPlaneAddrs[0] != NULL) {
        free(mDstStyleBufInfo.aPlaneAddrs[0]);
        mDstStyleBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mDstStyleBufInfo.aPlaneAddrs[1] != NULL) {
        free(mDstStyleBufInfo.aPlaneAddrs[1]);
        mDstStyleBufInfo.aPlaneAddrs[1] = NULL;
    }
    mConfigStyle = nullptr;
    LOGD("native_destroy_style success");
    return true;
}*/


//======================================================================================

static JNINativeMethod gMethods[] = {
    { "native_init_face", "(Ljava/lang/String;II)Z", (void*) native_init_face },
    { "native_proc_face", "(Lcom/android/camera/model/RkFaceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_face },
    { "native_destroy_face", "()Z", (void*) native_destroy_face },
    /*{ "native_init_style", "(Ljava/lang/String;)Z", (void*) native_init_style },
    { "native_proc_style", "(Lcom/android/camera/model/RkStyleData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_style },
    { "native_destroy_style", "()Z", (void*) native_destroy_style },*/
};

static int registerNativeMethods(JNIEnv* env, const char* className,
                                 JNINativeMethod* gMethods, int numMethods) {
    jclass clazz;
    clazz = env->FindClass(className);
    if (clazz == NULL) {
        LOGE("---------clazz is null");
        return JNI_FALSE;
    }
    if (env->RegisterNatives(clazz, gMethods, numMethods) < 0) {
        LOGE("---------RegisterNatives < 0");
        return JNI_FALSE;
    }

    return JNI_TRUE;
}


JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    LOGW("");
    JNIEnv* env = NULL;

    jint ret = vm->GetEnv((void**) &env, JNI_VERSION_1_6);
    if (ret != JNI_OK) {
        LOGE("GetEnv JNI_VERSION_1_6 failed");
        return JNI_ERR;
    }
    assert(env != NULL);

    const char* kClassName = "com/android/camera/jni/RkCameraAlgoJNI";
    ret = registerNativeMethods(env, kClassName, gMethods,
        sizeof(gMethods) / sizeof(gMethods[0]));

    if (ret != JNI_TRUE) {
        LOGE("registerNatives failed *");
        return JNI_ERR;
    }

    return JNI_VERSION_1_6;
}

void JNI_OnUnload(JavaVM* vm, void* reserved) {
    LOGW("");
    JNIEnv* env = NULL;
    jint ret = vm->GetEnv((void**) &env, JNI_VERSION_1_6);
    LOGE("ret=%d", ret);
}
