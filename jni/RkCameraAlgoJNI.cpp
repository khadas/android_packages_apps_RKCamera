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
#include <cutils/properties.h>

using namespace std;

/* AI_BFC */
rkxcam_context mContextBfc = 0;
rkxcam_init_params mInitBfcParams;
rkxcam_proc_params mProcBfcParams;
rkxcam_imgbuf_info &mSrcBfcBufInfo = mProcBfcParams.stSrcImgInfos[0];
rkxcam_imgbuf_info &mDstBfcBufInfo = mProcBfcParams.stDstImgInfos[0];
rkxcam_bfc_cfg *mConfigBfc = nullptr;
rkxcam_bfc_face_att mFaceAttr;
rkxcam_bfc_style_attr mStyleAttr;

/* AI_FCDET */
rkxcam_context mContextFaceDet = 0;
rkxcam_init_params mInitFaceDetParams;
rkxcam_proc_params mProcFaceDetParams;
rkxcam_imgbuf_info &mSrcFaceDetBufInfo = mProcFaceDetParams.stSrcImgInfos[0];
rkxcam_imgbuf_info &mDstFaceDetBufInfo = mProcFaceDetParams.stDstImgInfos[0];
rkxcam_fcdet_cfg *mConfigFaceDet = nullptr;

/* AI_HDGST */
rkxcam_context mContextHandGst = 0;
rkxcam_init_params mInitHandGstParams;
rkxcam_proc_params mProcHandGstParams;
rkxcam_imgbuf_info &mSrcHandGstBufInfo = mProcHandGstParams.stSrcImgInfos[0];
rkxcam_imgbuf_info &mDstHandGstBufInfo = mProcHandGstParams.stDstImgInfos[0];
rkxcam_hdgst_cfg *mConfigHandGst = nullptr;

const char *mModelsPath = nullptr;
android::sp<android::GraphicBuffer> mBfcGraphicBuffer;
AHardwareBuffer* mBfcOutBuffer;
void* mBfcOutVirtualAddress;
int mBfcOutFd;

android::sp<android::GraphicBuffer> mFaceDetGraphicBuffer;
AHardwareBuffer* mFaceDetOutBuffer;
void* mFaceDetOutVirtualAddress;
int mFaceDetOutFd;

android::sp<android::GraphicBuffer> mHandGstGraphicBuffer;
AHardwareBuffer* mHandGstOutBuffer;
void* mHandGstOutVirtualAddress;
int mHandGstOutFd;

int nProcIdx = 0;

struct fields_t {
    jfieldID    inHardwareBuffer;
    jfieldID    width;
    jfieldID    height;
    jfieldID    smooth;
    jfieldID    faceWhitening;
    jfieldID    faceSlim;
    jfieldID    eyeZoom;
    jfieldID    lipStick;
    jfieldID    faceNum;
    jfieldID    faceRect;
    jfieldID    rect_left;
    jfieldID    rect_top;
    jfieldID    rect_right;
    jfieldID    rect_bottom;
    jfieldID    inHandHardwareBuffer;
    jfieldID    handwidth;
    jfieldID    handheight;
    jfieldID    handNum;
    jfieldID    handGsture;
    jmethodID   rect_constructor;
};

static fields_t fields;

void saveNV12ToFile(void* outAddress, int width, int height, const char *filename) {
    FILE* fp =NULL;

    fp = fopen(filename, "wb+");
    if (fp != NULL) {
        fwrite((char*)outAddress,1,width*height*1.5,fp);
        fclose(fp);
        ALOGI("Write success YUV data to %s",filename);
    } else {
        ALOGE("Create %s failed(%d, %s)",filename,fp, strerror(errno));
    }
    LOGD("File saved successfully:%s", filename);
}

void convertNV12ToNV21(void* outVirtualAddress, int width, int height) {
    int y_size = width * height;
    int uv_size = (width / 2) * (height / 2) * 2;

    uint8_t* data = static_cast<uint8_t*>(outVirtualAddress);

    for (int i = 0; i < uv_size; i += 2) {
        std::swap(data[y_size + i], data[y_size + i + 1]);
    }
}

JNIEXPORT jboolean JNICALL native_init_bfc(JNIEnv * env, jobject thiz, jstring modelsPath, jint width, jint height)
{
    LOGD("native_init_bfc");
    mModelsPath = env->GetStringUTFChars(modelsPath, 0);
    int ret = -1;
    //ret = rkxcam_set_cache_path(mContextBfc, mModelsPath, 1);
    ret = rkxcam_set_cache_path(mContextBfc, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    mBfcGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mBfcGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mBfcOutBuffer = AHardwareBuffer_from_GraphicBuffer(mBfcGraphicBuffer.get());
    if (mBfcOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mBfcOutFd = AHardwareBuffer_getNativeHandle(mBfcOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mBfcOutBuffer, &outDesc);
    LOGD("native_init_bfc out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mBfcOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mBfcOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    mInitBfcParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    mInitBfcParams.nExtenFlag = 0;
    int order = 0;
    mInitBfcParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_BFC;
    mInitBfcParams.nModNumInPipe = 1;
    LOGD("native_init_bfc");
    ret = rkxcam_init(&mContextBfc, &mInitBfcParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() bfc %d, Please check the API parameters!\n", ret);
        return false;
    }
    LOGD("native_init_bfc success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_bfc(JNIEnv * env, jobject thiz, jobject rkFaceData) {
    LOGD("native_proc_face");
    int ret = -1;
    jclass clazz = env->GetObjectClass(rkFaceData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    jfieldID widthField = env->GetFieldID(clazz, "width", "I");
    jfieldID heightField = env->GetFieldID(clazz, "height", "I");
    jfieldID bfcModeField = env->GetFieldID(clazz, "bfcMode", "I");
    //face
    jfieldID smoothField = env->GetFieldID(clazz, "smooth", "I");
    jfieldID faceWhiteningField = env->GetFieldID(clazz, "faceWhitening", "I");
    jfieldID faceSlimField = env->GetFieldID(clazz, "faceSlim", "I");
    jfieldID eyeZoomField = env->GetFieldID(clazz, "eyeZoom", "I");
    jfieldID lipStickField = env->GetFieldID(clazz, "lipStick", "I");
    jfieldID blusherField = env->GetFieldID(clazz, "blusher", "I");
    //style
    jfieldID styleModeField = env->GetFieldID(clazz, "styleMode", "I");
    jfieldID saturationField = env->GetFieldID(clazz, "saturation", "I");
    jfieldID contrastField = env->GetFieldID(clazz, "contrast", "I");
    jfieldID brightnessField = env->GetFieldID(clazz, "brightness", "I");
    jfieldID temperatureField = env->GetFieldID(clazz, "temperature", "I");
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

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inFd, mBfcOutFd, inVirtualAddress, mBfcOutVirtualAddress);

    mConfigBfc = (rkxcam_bfc_cfg *)rkxcam_get_default_cfg(mContextBfc, 0, RKXCAM_MODULE_AI_BFC);
    mConfigBfc->bEnableBFC = 1;
    rkxcam_bfc_mode bfcMode = static_cast<rkxcam_bfc_mode>(env->GetIntField(rkFaceData, bfcModeField));
    mConfigBfc->eMode = bfcMode;

    mFaceAttr.nBlusher = env->GetIntField(rkFaceData, blusherField);
    mFaceAttr.nEyeZoom = env->GetIntField(rkFaceData, eyeZoomField);
    mFaceAttr.nFaceSlim = env->GetIntField(rkFaceData, faceSlimField);
    mFaceAttr.nFaceWhitening = env->GetIntField(rkFaceData, faceWhiteningField);
    mFaceAttr.nLipstick = env->GetIntField(rkFaceData, lipStickField);
    mFaceAttr.nSmooth = env->GetIntField(rkFaceData, smoothField);
    mConfigBfc->sFaceAttr = mFaceAttr;

    rkxcam_bfc_style styleMode = static_cast<rkxcam_bfc_style>(env->GetIntField(rkFaceData, styleModeField));
    mStyleAttr.eStyle = styleMode;
    mStyleAttr.nSaturation = env->GetIntField(rkFaceData, saturationField);
    mStyleAttr.nContrast = env->GetIntField(rkFaceData, contrastField);
    mStyleAttr.nBrightness = env->GetIntField(rkFaceData, brightnessField);
    mStyleAttr.nTemperature = env->GetIntField(rkFaceData, temperatureField);
    mConfigBfc->sStyleAttr = mStyleAttr;

    mSrcBfcBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    mSrcBfcBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    mSrcBfcBufInfo.nPixWid = width;
    mSrcBfcBufInfo.nPixHgt = height;
    mSrcBfcBufInfo.nEleDepth = 8;
    mSrcBfcBufInfo.nAlignment = 1;
    mSrcBfcBufInfo.nPlaneNum = 2;
    mSrcBfcBufInfo.aWidStrides[0] = width;
    mSrcBfcBufInfo.aWidStrides[1] = width / 2;
    mSrcBfcBufInfo.aHgtStrides[0] = height;
    mSrcBfcBufInfo.aHgtStrides[1] = height / 2;
    mSrcBfcBufInfo.nFdValue = inFd;
    mSrcBfcBufInfo.nFdIndex++;
    mSrcBfcBufInfo.nBufferSize = width * height * 3 /2;
    mSrcBfcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    mSrcBfcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) +
            width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &mSrcBfcBufInfo);
    memcpy(&mDstBfcBufInfo, &mSrcBfcBufInfo, sizeof(rkxcam_imgbuf_info));

    mDstBfcBufInfo.nFdValue = mBfcOutFd;
    mDstBfcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(mBfcOutVirtualAddress);
    mDstBfcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(mBfcOutVirtualAddress) +
        width * height;

    mProcBfcParams.nSrcImgNum = 1;
    mProcBfcParams.nDstImgNum = 1;
    mProcBfcParams.nProcIdx = nProcIdx;
    nProcIdx++;
    mProcBfcParams.bEnablePropControl = 0;
    mProcBfcParams.bEnableSliderControl = 0;

    /*std::string inFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_in_bfc_nv12.yuv";
    LOGD("inFilePath:%s", inFilePath.c_str());
    saveNV12ToFile(inVirtualAddress, width, height, inFilePath);*/

    ret = rkxcam_proc(mContextBfc, &mProcBfcParams);
    LOGD("rkxcam_proc mContextBfc ret:%d", ret);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
        return nullptr;
    }

    /*std::string faceFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_out_bfc_nv12.yuv";
    LOGD("faceFilePath:%s", faceFilePath.c_str());
    saveNV12ToFile(mBfcOutVirtualAddress, width, height, faceFilePath);*/
    convertNV12ToNV21(mBfcOutVirtualAddress, width, height);
    AHardwareBuffer_unlock(inBuffer, nullptr);
    //AHardwareBuffer_release(inBuffer);
    return AHardwareBuffer_toHardwareBuffer(env, mBfcOutBuffer);
}


JNIEXPORT jboolean JNICALL native_destroy_bfc(JNIEnv * env, jobject thiz) {
    LOGD("native_destroy_bfc");
    int ret = rkxcam_deinit(mContextBfc);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() face %d\n", ret);
        return 0;
    }
    mContextBfc = NULL;
    if (mSrcBfcBufInfo.aPlaneAddrs[0] != NULL) {
        free(mSrcBfcBufInfo.aPlaneAddrs[0]);
        mSrcBfcBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mSrcBfcBufInfo.aPlaneAddrs[1] != NULL) {
        free(mSrcBfcBufInfo.aPlaneAddrs[1]);
        mSrcBfcBufInfo.aPlaneAddrs[1] = NULL;
    }
    if (mDstBfcBufInfo.aPlaneAddrs[0] != NULL) {
        free(mDstBfcBufInfo.aPlaneAddrs[0]);
        mDstBfcBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mDstBfcBufInfo.aPlaneAddrs[1] != NULL) {
        free(mDstBfcBufInfo.aPlaneAddrs[1]);
        mDstBfcBufInfo.aPlaneAddrs[1] = NULL;
    }
    mConfigBfc = nullptr;
    LOGD("native_destroy_bfc success");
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

JNIEXPORT jboolean JNICALL native_init_faceDetect(JNIEnv * env, jobject thiz, jstring modelsPath, jint width, jint height)
{
    LOGD("native_init_faceDetect");
    const char *models_Path = nullptr;
    models_Path = env->GetStringUTFChars(modelsPath, 0);
    int ret = -1;
    //ret = rkxcam_set_cache_path(mContextFaceDet, mModelsPath, 1);
    ret = rkxcam_set_cache_path(mContextFaceDet, models_Path, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    mFaceDetGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mFaceDetGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mFaceDetOutBuffer = AHardwareBuffer_from_GraphicBuffer(mFaceDetGraphicBuffer.get());
    if (mFaceDetOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mFaceDetOutFd = AHardwareBuffer_getNativeHandle(mFaceDetOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mFaceDetOutBuffer, &outDesc);
    LOGD("native_init_face out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mFaceDetOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mFaceDetOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    mInitFaceDetParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    mInitFaceDetParams.nExtenFlag = 0;
    int order = 0;
    mInitFaceDetParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_FCDET;
    mInitFaceDetParams.nModNumInPipe = 1;
    LOGD("rkxcam_init faceDet");
    ret = rkxcam_init(&mContextFaceDet, &mInitFaceDetParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() face %d, Please check the API parameters!\n", ret);
        return false;
    }

    mConfigFaceDet = (rkxcam_fcdet_cfg *)rkxcam_get_default_cfg(mContextFaceDet, 0, RKXCAM_MODULE_AI_FCDET);
    mConfigFaceDet->bEnableFCDET = 1;
    rkxcam_set_default_cfg(mConfigFaceDet, RKXCAM_MODULE_AI_FCDET);
    mConfigFaceDet->bDrawLines     = 1;
    mConfigFaceDet->nLineThickness = 4;
    mConfigFaceDet->nLineColor     = 0x0000FF;

    LOGD("native_init_faceDetect success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_faceDetect(JNIEnv * env, jobject thiz, jobject rkFaceData) {
    //LOGD("native_proc_faceDetect");
    int ret = -1;

    jclass clazz = env->GetObjectClass(rkFaceData);
    jclass rectClazz = env->FindClass("android/graphics/Rect");
    jclass mRectClass = (jclass) env->NewGlobalRef(rectClazz);

    jobject rect = env->NewObject(mRectClass, fields.rect_constructor);

    int width = env->GetIntField(rkFaceData, fields.width);
    int height = env->GetIntField(rkFaceData, fields.height);
    int faceNum = env->GetIntField(rkFaceData, fields.faceNum);
    //LOGD("faceNum: %d", faceNum);

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkFaceData, fields.inHardwareBuffer);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    //get in fd
    //LOGE("in AHardwareBuffer_getNativeHandle start");
    int inFd = AHardwareBuffer_getNativeHandle(inBuffer)->data[0];
    //LOGE("in AHardwareBuffer_getNativeHandle done");
    //get in address
    void* inVirtualAddress;
    //LOGE("in AHardwareBuffer_lock start");
    int inResult = AHardwareBuffer_lock(inBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &inVirtualAddress);
    //LOGE("in AHardwareBuffer_lock done");
    if (inResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return nullptr;
    }

    //get out fd
    //get out address
    //LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inFd, mFaceDetOutFd, inVirtualAddress, mFaceDetOutVirtualAddress);

    mSrcFaceDetBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    mSrcFaceDetBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    mSrcFaceDetBufInfo.nPixWid = width;
    mSrcFaceDetBufInfo.nPixHgt = height;
    mSrcFaceDetBufInfo.nEleDepth = 8;
    mSrcFaceDetBufInfo.nAlignment = 1;
    mSrcFaceDetBufInfo.nPlaneNum = 2;
    mSrcFaceDetBufInfo.aWidStrides[0] = width;
    mSrcFaceDetBufInfo.aWidStrides[1] = width / 2;
    mSrcFaceDetBufInfo.aHgtStrides[0] = height;
    mSrcFaceDetBufInfo.aHgtStrides[1] = height / 2;
    mSrcFaceDetBufInfo.nFdValue = inFd;
    mSrcFaceDetBufInfo.nFdIndex++;
    mSrcFaceDetBufInfo.nBufferSize = width * height * 3 /2;
    mSrcFaceDetBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    mSrcFaceDetBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) +
            width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &mSrcFaceDetBufInfo);
    memcpy(&mDstFaceDetBufInfo, &mSrcFaceDetBufInfo, sizeof(rkxcam_imgbuf_info));

    mDstFaceDetBufInfo.nFdValue = mFaceDetOutFd;
    mDstFaceDetBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(mFaceDetOutVirtualAddress);
    mDstFaceDetBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(mFaceDetOutVirtualAddress) +
        width * height;

    mProcFaceDetParams.nSrcImgNum = 1;
    mProcFaceDetParams.nDstImgNum = 1;
    mProcFaceDetParams.nProcIdx = nProcIdx;
    nProcIdx++;
    mProcFaceDetParams.bEnablePropControl = 0;
    mProcFaceDetParams.bEnableSliderControl = 0;

    /*std::string inFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_in_nv12.yuv";
    LOGD("inFilePath:%s", inFilePath.c_str());
    saveNV12ToFile(inVirtualAddress, width, height, inFilePath);*/
    //LOGD("rkxcam_proc nProcIdx:%d", nProcIdx);

    //if (nProcIdx%3 == 0) {
        ret = rkxcam_proc(mContextFaceDet, &mProcFaceDetParams);
        //LOGD("rkxcam_proc mContextFace ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
            return nullptr;
        }

        if (nProcIdx%0xf == 0) {
            LOGI("Face num: %d\n", mConfigFaceDet->nFaceNum);
            for (uint32_t i = 0; i < mConfigFaceDet->nFaceNum; i++) {
                LOGI("[sim]: Face %d: [x=%d, y=%d, w=%d, h=%d]\n", i, mConfigFaceDet->aFaceRect[i].x, mConfigFaceDet->aFaceRect[i].y, mConfigFaceDet->aFaceRect[i].w, mConfigFaceDet->aFaceRect[i].h);
            }
        }
        faceNum = mConfigFaceDet->nFaceNum;
        env->SetIntField(rkFaceData, fields.faceNum, faceNum);
        env->SetIntField(rect, fields.rect_left, mConfigFaceDet->aFaceRect[0].x);
        env->SetIntField(rect, fields.rect_top, mConfigFaceDet->aFaceRect[0].y);
        env->SetIntField(rect, fields.rect_right, (mConfigFaceDet->aFaceRect[0].x+mConfigFaceDet->aFaceRect[0].w));
        env->SetIntField(rect, fields.rect_bottom, (mConfigFaceDet->aFaceRect[0].x+mConfigFaceDet->aFaceRect[0].h));
        env->SetObjectField(rkFaceData, fields.faceRect, rect);

    //}
    /*std::string faceFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_face_nv12.yuv";
    LOGD("faceFilePath:%s", faceFilePath.c_str());
    saveNV12ToFile(outVirtualAddress, width, height, faceFilePath);*/
    convertNV12ToNV21(mFaceDetOutVirtualAddress, width, height);
    AHardwareBuffer_unlock(inBuffer, nullptr);
    //AHardwareBuffer_release(inBuffer);

    env->DeleteLocalRef(rect);
    if (mRectClass != NULL) {
        env->DeleteGlobalRef(mRectClass);
        mRectClass = NULL;
    }

    return AHardwareBuffer_toHardwareBuffer(env, mFaceDetOutBuffer);
}

JNIEXPORT jboolean JNICALL native_destroy_faceDetect(JNIEnv * env, jobject thiz) {
    LOGD("native_destroy_faceDetect");
    int ret = rkxcam_deinit(mContextFaceDet);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() face %d\n", ret);
        return 0;
    }
    mContextFaceDet = NULL;
    if (mSrcFaceDetBufInfo.aPlaneAddrs[0] != NULL) {
        free(mSrcFaceDetBufInfo.aPlaneAddrs[0]);
        mSrcFaceDetBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mSrcFaceDetBufInfo.aPlaneAddrs[1] != NULL) {
        free(mSrcFaceDetBufInfo.aPlaneAddrs[1]);
        mSrcFaceDetBufInfo.aPlaneAddrs[1] = NULL;
    }
    if (mDstFaceDetBufInfo.aPlaneAddrs[0] != NULL) {
        free(mDstFaceDetBufInfo.aPlaneAddrs[0]);
        mDstFaceDetBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mDstFaceDetBufInfo.aPlaneAddrs[1] != NULL) {
        free(mDstFaceDetBufInfo.aPlaneAddrs[1]);
        mDstFaceDetBufInfo.aPlaneAddrs[1] = NULL;
    }
    mConfigFaceDet = nullptr;
    LOGD("native_destroy_faceDetect success");
    return true;
}

JNIEXPORT jboolean JNICALL native_init_handGesture(JNIEnv * env, jobject thiz, jstring modelsPath, jint width, jint height)
{
    LOGD("native_init_handGesture");
    const char *models_Path = nullptr;
    models_Path = env->GetStringUTFChars(modelsPath, 0);
    int ret = -1;
    //ret = rkxcam_set_cache_path(mContextHandGst, mModelsPath, 1);
    ret = rkxcam_set_cache_path(mContextHandGst, models_Path, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    mHandGstGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mHandGstGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mHandGstOutBuffer = AHardwareBuffer_from_GraphicBuffer(mHandGstGraphicBuffer.get());
    if (mHandGstOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mHandGstOutFd = AHardwareBuffer_getNativeHandle(mHandGstOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mHandGstOutBuffer, &outDesc);
    LOGD("native_init_face out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mHandGstOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mHandGstOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    mInitHandGstParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    mInitHandGstParams.nExtenFlag = 0;
    int order = 0;
    mInitHandGstParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_HDGST;
    mInitHandGstParams.nModNumInPipe = 1;
    LOGD("rkxcam_init faceDet");
    ret = rkxcam_init(&mContextHandGst, &mInitHandGstParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() face %d, Please check the API parameters!\n", ret);
        return false;
    }

    mConfigHandGst = (rkxcam_hdgst_cfg *)rkxcam_get_default_cfg(mContextHandGst, 0, RKXCAM_MODULE_AI_HDGST);
    mConfigHandGst->bEnableHDGST = 1;
    rkxcam_set_default_cfg(mConfigHandGst, RKXCAM_MODULE_AI_HDGST);
    mConfigHandGst->bDrawLines     = 1;
    mConfigHandGst->nLineThickness = 4;
    mConfigHandGst->nLineColor     = 0x0000FF;

    LOGD("native_init_handGesture success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_handGesture(JNIEnv * env, jobject thiz, jobject rkHandData) {
    LOGD("native_proc_handGesture");
    int ret = -1;

    jclass clazz = env->GetObjectClass(rkHandData);
    //jfieldID handRect_field = env->GetFieldID(clazz, "handRect", "Landroid/graphics/Rect;");

    jclass rectClazz = env->FindClass("android/graphics/Rect");
    jclass mRectClass = (jclass) env->NewGlobalRef(rectClazz);

    jobject rect = env->NewObject(mRectClass, fields.rect_constructor);

    int width = env->GetIntField(rkHandData, fields.handwidth);
    int height = env->GetIntField(rkHandData, fields.handheight);
    int handNum = env->GetIntField(rkHandData, fields.handNum);
    int handGsture = env->GetIntField(rkHandData, fields.handGsture);
    LOGD("handNum: %d, handGsture(%d)", handNum, handGsture);

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkHandData, fields.inHandHardwareBuffer);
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
    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inFd, mHandGstOutFd, inVirtualAddress, mHandGstOutVirtualAddress);

    mSrcHandGstBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    mSrcHandGstBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    mSrcHandGstBufInfo.nPixWid = width;
    mSrcHandGstBufInfo.nPixHgt = height;
    mSrcHandGstBufInfo.nEleDepth = 8;
    mSrcHandGstBufInfo.nAlignment = 1;
    mSrcHandGstBufInfo.nPlaneNum = 2;
    mSrcHandGstBufInfo.aWidStrides[0] = width;
    mSrcHandGstBufInfo.aWidStrides[1] = width / 2;
    mSrcHandGstBufInfo.aHgtStrides[0] = height;
    mSrcHandGstBufInfo.aHgtStrides[1] = height / 2;
    mSrcHandGstBufInfo.nFdValue = inFd;
    mSrcHandGstBufInfo.nFdIndex++;
    mSrcHandGstBufInfo.nBufferSize = width * height * 3 /2;
    mSrcHandGstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    mSrcHandGstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) +
            width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &mSrcHandGstBufInfo);
    memcpy(&mDstHandGstBufInfo, &mSrcHandGstBufInfo, sizeof(rkxcam_imgbuf_info));

    mDstHandGstBufInfo.nFdValue = mHandGstOutFd;
    mDstHandGstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(mHandGstOutVirtualAddress);
    mDstHandGstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(mHandGstOutVirtualAddress) +
        width * height;

    mProcHandGstParams.nSrcImgNum = 1;
    mProcHandGstParams.nDstImgNum = 1;
    mProcHandGstParams.nProcIdx = nProcIdx;
    nProcIdx++;
    mProcHandGstParams.bEnablePropControl = 0;
    mProcHandGstParams.bEnableSliderControl = 0;

    //std::string inFilePath = "/sdcard/RKCamera/pictures/" + std::to_string(nProcIdx - 1) + "_in_nv12.yuv";
    bool  dump_en = property_get_bool("vendor.rkxcam.dumpenable", false);
    LOGD(" dump_en:%d", dump_en);
    if (dump_en && nProcIdx < 5) {
        char filename[128];
        filename[0] = 0x00;
        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_handGesture_in_%dx%d_%d_nv12.yuv", width, height, nProcIdx-1);
        LOGD("inFilePath:%s", filename);
        saveNV12ToFile(inVirtualAddress, width, height, filename);
    }

    LOGD("rkxcam_proc nProcIdx:%d", nProcIdx);

    ret = rkxcam_proc(mContextHandGst, &mProcHandGstParams);
    LOGD("rkxcam_proc mContextHandGst ret:%d", ret);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
        return nullptr;
    }
    LOGI("Hand num: %d\n", mConfigHandGst->nHandNum);
    for (uint32_t i = 0; i < mConfigHandGst->nHandNum; i++) {
        LOGI("HandRectnum: %d: [x=%d, y=%d, w=%d, h=%d], handGsture(%d).\n", i,
            mConfigHandGst->aHandRect[i].x, mConfigHandGst->aHandRect[i].y,
            mConfigHandGst->aHandRect[i].w, mConfigHandGst->aHandRect[i].h,
            mConfigHandGst->aHandGsture);
    }

    handNum = mConfigHandGst->nHandNum;
    handGsture = mConfigHandGst->aHandGsture[0];
    env->SetIntField(rkHandData, fields.handNum, handNum);
    env->SetIntField(rect, fields.rect_left, mConfigHandGst->aHandRect[0].x);
    env->SetIntField(rect, fields.rect_top, mConfigHandGst->aHandRect[0].y);
    env->SetIntField(rect, fields.rect_right, (mConfigHandGst->aHandRect[0].x+mConfigHandGst->aHandRect[0].w));
    env->SetIntField(rect, fields.rect_bottom, (mConfigHandGst->aHandRect[0].x+mConfigHandGst->aHandRect[0].h));
    //env->SetObjectField(rkHandData, handRect_field, rect);
    env->SetIntField(rkHandData, fields.handGsture, handGsture);

    LOGD("wpzz ======== nProcIdx:%d", nProcIdx);
    if (dump_en && nProcIdx < 5) {
        char filename[128];
        filename[0] = 0x00;
        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_handGesture_out_%dx%d_%d_nv12.yuv", width, height, nProcIdx-1);
        LOGD("outFilePath:%s", filename);
        saveNV12ToFile(mHandGstOutVirtualAddress, width, height, filename);
    }

    convertNV12ToNV21(mHandGstOutVirtualAddress, width, height);
    AHardwareBuffer_unlock(inBuffer, nullptr);
    //AHardwareBuffer_release(inBuffer);

    env->DeleteLocalRef(rect);
    if (mRectClass != NULL) {
        env->DeleteGlobalRef(mRectClass);
        mRectClass = NULL;
    }

    return AHardwareBuffer_toHardwareBuffer(env, mHandGstOutBuffer);
}

JNIEXPORT jboolean JNICALL native_destroy_handGesture(JNIEnv * env, jobject thiz) {
    LOGD("native_destroy_handGesture");
    int ret = rkxcam_deinit(mContextHandGst);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() face %d\n", ret);
        return 0;
    }
    mContextHandGst = NULL;
    if (mSrcHandGstBufInfo.aPlaneAddrs[0] != NULL) {
        free(mSrcHandGstBufInfo.aPlaneAddrs[0]);
        mSrcHandGstBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mSrcHandGstBufInfo.aPlaneAddrs[1] != NULL) {
        free(mSrcHandGstBufInfo.aPlaneAddrs[1]);
        mSrcHandGstBufInfo.aPlaneAddrs[1] = NULL;
    }
    if (mDstHandGstBufInfo.aPlaneAddrs[0] != NULL) {
        free(mDstHandGstBufInfo.aPlaneAddrs[0]);
        mDstHandGstBufInfo.aPlaneAddrs[0] = NULL;
    }
    if (mDstHandGstBufInfo.aPlaneAddrs[1] != NULL) {
        free(mDstHandGstBufInfo.aPlaneAddrs[1]);
        mDstHandGstBufInfo.aPlaneAddrs[1] = NULL;
    }
    mConfigHandGst = nullptr;
    LOGD("native_destroy_handGesture success");
    return true;
}

//======================================================================================

static JNINativeMethod gMethods[] = {
    { "native_init_bfc", "(Ljava/lang/String;II)Z", (void*) native_init_bfc },
    { "native_proc_bfc", "(Lcom/android/camera/model/RkFaceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_bfc },
    { "native_destroy_bfc", "()Z", (void*) native_destroy_bfc },
    { "native_init_faceDetect", "(Ljava/lang/String;II)Z", (void*) native_init_faceDetect },
    { "native_proc_faceDetect", "(Lcom/android/camera/model/RkFaceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_faceDetect },
    { "native_destroy_faceDetect", "()Z", (void*) native_destroy_faceDetect },
    { "native_init_handGesture", "(Ljava/lang/String;II)Z", (void*) native_init_handGesture },
    { "native_proc_handGesture", "(Lcom/android/camera/model/RkHandData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_handGesture },
    { "native_destroy_handGesture", "()Z", (void*) native_destroy_handGesture },
};

struct field {
    const char *class_name;
    const char *field_name;
    const char *field_type;
    jfieldID   *jfield;
};

static inline jclass FindClassOrDie(JNIEnv* env, const char* class_name) {
    jclass clazz = env->FindClass(class_name);
    LOG_ALWAYS_FATAL_IF(clazz == NULL, "Unable to find class %s", class_name);
    return clazz;
}

static inline jfieldID GetFieldIDOrDie(JNIEnv* env, jclass clazz, const char* field_name,
                                       const char* field_signature) {
    jfieldID res = env->GetFieldID(clazz, field_name, field_signature);
    ALOGD("find field %s with signature %s", field_name, field_signature);
    LOG_ALWAYS_FATAL_IF(res == NULL, "Unable to find field %s with signature %s", field_name,
                        field_signature);
    return res;
}

static void find_fields(JNIEnv *env, field *fields, int count)
{
    for (int i = 0; i < count; i++) {
        field *f = &fields[i];
        ALOGD("i(%d) count:%d, f->class_name(%s)", i, count, f->class_name);
        jclass clazz = FindClassOrDie(env, f->class_name);
        jfieldID field = GetFieldIDOrDie(env, clazz, f->field_name, f->field_type);
        *(f->jfield) = field;
    }
}

static int registerFields(JNIEnv *env)
{
    field fields_to_find[] = {
        { "com/android/camera/model/RkFaceData", "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;", &fields.inHardwareBuffer },
        { "com/android/camera/model/RkFaceData", "width", "I", &fields.width },
        { "com/android/camera/model/RkFaceData", "height", "I", &fields.height },
        { "com/android/camera/model/RkFaceData", "smooth", "I", &fields.smooth },
        { "com/android/camera/model/RkFaceData", "faceWhitening", "I", &fields.faceWhitening },
        { "com/android/camera/model/RkFaceData", "faceSlim", "I", &fields.faceSlim},
        { "com/android/camera/model/RkFaceData", "eyeZoom", "I", &fields.eyeZoom},
        { "com/android/camera/model/RkFaceData", "lipStick", "I", &fields.lipStick},
        { "com/android/camera/model/RkFaceData", "faceNum", "I", &fields.faceNum },
        { "com/android/camera/model/RkFaceData", "faceRect", "Landroid/graphics/Rect;", &fields.faceRect},
        { "android/graphics/Rect", "left", "I", &fields.rect_left },
        { "android/graphics/Rect", "top", "I", &fields.rect_top },
        { "android/graphics/Rect", "right", "I", &fields.rect_right },
        { "android/graphics/Rect", "bottom", "I", &fields.rect_bottom },
        { "com/android/camera/model/RkHandData", "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;", &fields.inHandHardwareBuffer },
        { "com/android/camera/model/RkHandData", "width", "I", &fields.handwidth },
        { "com/android/camera/model/RkHandData", "height", "I", &fields.handheight },
        { "com/android/camera/model/RkHandData", "handNum", "I", &fields.handNum },
        { "com/android/camera/model/RkHandData", "handGsture", "I", &fields.handGsture },
        //{ "com/android/camera/model/RkHandData", "handRect", "Landroid/graphics/Rect;", &fields.handRect },

    };

    find_fields(env, fields_to_find, NELEM(fields_to_find));

    jclass clazz = env->FindClass("android/graphics/Rect");
    fields.rect_constructor = env->GetMethodID(clazz, "<init>", "()V");
    if (fields.rect_constructor == NULL) {
        ALOGE("Can't find android/graphics/Rect");
        return -1;
    }
    return 0;
}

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
    registerFields(env);

    return JNI_VERSION_1_6;
}

void JNI_OnUnload(JavaVM* vm, void* reserved) {
    LOGW("");
    JNIEnv* env = NULL;
    jint ret = vm->GetEnv((void**) &env, JNI_VERSION_1_6);
    LOGE("ret=%d", ret);
}
