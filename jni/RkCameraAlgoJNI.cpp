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

struct HardwareBufferInfo {
    void* virtualAddress;
    int fd;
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

void saveRGBToFile(void* outAddress, int width, int height, const std::string& filePath) {
    size_t rgbSize = width * height * 3;
    std::ofstream outFile(filePath, std::ios::out | std::ios::binary);
    if (!outFile) {
        LOGE("Failed to open file: %s", filePath.c_str());
        return;
    }
    outFile.write(reinterpret_cast<char*>(outAddress), rgbSize);
    outFile.close();
    LOGD("File saved successfully: %s", filePath.c_str());
}

void saveRGBAToFile(void* outAddress, int width, int height, const std::string& filePath) {
    size_t rgbaSize = width * height * 4;
    std::ofstream outFile(filePath, std::ios::out | std::ios::binary);
    if (!outFile) {
        LOGE("Failed to open file: %s", filePath.c_str());
        return;
    }
    outFile.write(reinterpret_cast<char*>(outAddress), rgbaSize);
    outFile.close();
    LOGD("File saved successfully: %s", filePath.c_str());
}

void convertNV12ToNV21(void* outVirtualAddress, int width, int height) {
    int y_size = width * height;
    int uv_size = (width / 2) * (height / 2) * 2;

    uint8_t* data = static_cast<uint8_t*>(outVirtualAddress);

    for (int i = 0; i < uv_size; i += 2) {
        std::swap(data[y_size + i], data[y_size + i + 1]);
    }
}

void convertRGBA8888ToRGB888(AHardwareBuffer* srcBuffer, AHardwareBuffer* dstBuffer) {
    AHardwareBuffer_Desc srcDesc;
    AHardwareBuffer_describe(srcBuffer, &srcDesc);
    void* srcData;
    AHardwareBuffer_lock(srcBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &srcData);

    AHardwareBuffer_Desc dstDesc;
    AHardwareBuffer_describe(dstBuffer, &dstDesc);
    void* dstData;
    AHardwareBuffer_lock(dstBuffer, AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN, -1, nullptr, &dstData);

    uint32_t width = srcDesc.width;
    uint32_t height = srcDesc.height;

    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            uint8_t* srcPixel = static_cast<uint8_t*>(srcData) + (y * width + x) * 4;
            uint8_t* dstPixel = static_cast<uint8_t*>(dstData) + (y * width + x) * 3;

            dstPixel[0] = srcPixel[0]; // R
            dstPixel[1] = srcPixel[1]; // G
            dstPixel[2] = srcPixel[2]; // B
        }
    }

    AHardwareBuffer_unlock(srcBuffer, nullptr);
    AHardwareBuffer_unlock(dstBuffer, nullptr);
}

void convertRGB888ToRGBA8888(AHardwareBuffer* srcBuffer, AHardwareBuffer* dstBuffer) {
    AHardwareBuffer_Desc srcDesc;
    AHardwareBuffer_describe(srcBuffer, &srcDesc);
    void* srcData;
    AHardwareBuffer_lock(srcBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &srcData);

    AHardwareBuffer_Desc dstDesc;
    AHardwareBuffer_describe(dstBuffer, &dstDesc);
    void* dstData;
    AHardwareBuffer_lock(dstBuffer, AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN, -1, nullptr, &dstData);

    uint32_t width = srcDesc.width;
    uint32_t height = srcDesc.height;

    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            uint8_t* srcPixel = static_cast<uint8_t*>(srcData) + (y * width + x) * 3;
            uint8_t* dstPixel = static_cast<uint8_t*>(dstData) + (y * width + x) * 4;

            dstPixel[0] = srcPixel[0]; // R
            dstPixel[1] = srcPixel[1]; // G
            dstPixel[2] = srcPixel[2]; // B
            dstPixel[3] = 0xFF;        // A (不透明)
        }
    }

    AHardwareBuffer_unlock(srcBuffer, nullptr);
    AHardwareBuffer_unlock(dstBuffer, nullptr);
}

HardwareBufferInfo getHardwareBufferInfo(AHardwareBuffer* buffer) {
    HardwareBufferInfo info = {nullptr, -1};

    LOGE("in AHardwareBuffer_getNativeHandle start");
    const native_handle_t* handle = AHardwareBuffer_getNativeHandle(buffer);
    if (handle) {
        info.fd = handle->data[0];
        LOGE("in AHardwareBuffer_getNativeHandle done");
    } else {
        LOGE("Failed to get native handle from hardware buffer");
        return info;
    }

    AHardwareBuffer_Desc desc;
    AHardwareBuffer_describe(buffer, &desc);
    LOGE("in format:%d", desc.format);

    LOGE("in AHardwareBuffer_lock start");
    int result = AHardwareBuffer_lock(buffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &info.virtualAddress);
    LOGE("in AHardwareBuffer_lock done");

    if (result != 0) {
        LOGE("Failed to lock hardware buffer");
        info.virtualAddress = nullptr;
        info.fd = -1;
    }

    return info;
}

JNIEXPORT jlong JNICALL native_init(JNIEnv * env, jobject thiz, jstring modelsPath)
{
    LOGD("native_init");
    RkCameraAlgoManager* rkCameraAlgoManager = new RkCameraAlgoManager(env->GetStringUTFChars(modelsPath, 0));
    //LOGD("rkCameraAlgoManager(%p), rkCameraAlgoManager(%lld)", rkCameraAlgoManager, reinterpret_cast<jlong>(rkCameraAlgoManager));
    return reinterpret_cast<jlong>(rkCameraAlgoManager);
}

JNIEXPORT jboolean JNICALL native_init_bfc(JNIEnv * env, jobject thiz, jlong nativeHandle)
{
    LOGD("native_init_bfc nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->initBfc()) {
        LOGE("native_init_bfc failed");
        return false;
    }
    LOGD("native_init_bfc success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_bfc(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkFaceData) {
    LOGD("native_proc_face nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    //int ret = -1;
    jclass clazz = env->GetObjectClass(rkFaceData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    int width = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "width", "I"));
    int height = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "height", "I"));
    rkxcam_img_fmt format = static_cast<rkxcam_img_fmt>(env->GetIntField(rkFaceData, env->GetFieldID(clazz, "format", "I")));
    rkxcam_clr_spc color = static_cast<rkxcam_clr_spc>(env->GetIntField(rkFaceData, env->GetFieldID(clazz, "color", "I")));
    rkxcam_bfc_mode bfcMode = static_cast<rkxcam_bfc_mode>(env->GetIntField(rkFaceData, env->GetFieldID(clazz, "bfcMode", "I")));
    //face
    int smooth = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "smooth", "I"));
    int faceWhitening = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "faceWhitening", "I"));
    int faceSlim = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "faceSlim", "I"));
    int eyeZoom = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "eyeZoom", "I"));
    int lipStick = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "lipStick", "I"));
    int blusher = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "blusher", "I"));
    //style
    rkxcam_bfc_style styleMode = static_cast<rkxcam_bfc_style>(env->GetIntField(rkFaceData, env->GetFieldID(clazz, "styleMode", "I")));
    int saturation = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "saturation", "I"));
    int contrast = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "contrast", "I"));
    int brightness = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "brightness", "I"));
    int temperature = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "temperature", "I"));

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkFaceData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo inInfo = getHardwareBufferInfo(inBuffer);
    AHardwareBuffer* inRgbBuffer = nullptr;
    android::sp<android::GraphicBuffer> inRgbGraphicBuffer = nullptr;

    if (format == RKXCAM_IMG_FMT_RGB) {
        inRgbGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGB_888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (inRgbGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        inRgbBuffer = AHardwareBuffer_from_GraphicBuffer(inRgbGraphicBuffer.get());
        if (inRgbBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGBA8888ToRGB888(inBuffer, inRgbBuffer);
        inInfo = getHardwareBufferInfo(inRgbBuffer);
    }

    //get out AHardwareBuffer
    android::sp<android::GraphicBuffer> outGraphicBuffer = new android::GraphicBuffer(width, height,
        format == RKXCAM_IMG_FMT_RGB ? HAL_PIXEL_FORMAT_RGB_888 : HAL_PIXEL_FORMAT_YCrCb_420_SP,
        GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (outGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return nullptr;
    }
    AHardwareBuffer* outBuffer = AHardwareBuffer_from_GraphicBuffer(outGraphicBuffer.get());
    if (outBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo outInfo = getHardwareBufferInfo(outBuffer);

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inInfo.fd, outInfo.fd, inInfo.virtualAddress, outInfo.virtualAddress);
    RkBfcData rkBfcData(inInfo.virtualAddress, inInfo.fd, outInfo.virtualAddress, outInfo.fd,
            width, height, format, color, bfcMode,
            smooth, faceWhitening, faceSlim, eyeZoom, lipStick, blusher,
            styleMode, saturation, contrast, brightness, temperature);
    if(!rkCameraAlgoManager->procBfc(rkBfcData)) {
        LOGE("native_proc_bfc failed");
        return nullptr;
    }

    if (format == RKXCAM_IMG_FMT_RGB) {
        android::sp<android::GraphicBuffer> outRgbaGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGBA_8888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (outRgbaGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        AHardwareBuffer* outRgbaBuffer = AHardwareBuffer_from_GraphicBuffer(outRgbaGraphicBuffer.get());
        if (outRgbaBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGB888ToRGBA8888(outBuffer, outRgbaBuffer);
        return AHardwareBuffer_toHardwareBuffer(env, outRgbaBuffer);
    }

    return AHardwareBuffer_toHardwareBuffer(env, outBuffer);
}


JNIEXPORT jboolean JNICALL native_destroy_bfc(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("native_destroy_bfc");
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroyBfc()) {
        LOGE("native_destroy_bfc failed");
        return false;
    }
    LOGD("native_destroy_bfc success");
    return true;
}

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

    //jclass clazz = env->GetObjectClass(rkFaceData);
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

    //jclass clazz = env->GetObjectClass(rkHandData);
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

JNIEXPORT jboolean JNICALL native_init_dmr(JNIEnv * env, jobject thiz, jlong nativeHandle)
{
    LOGD("native_init_dmr nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->initDmr()) {
        LOGE("native_init_dmr failed");
        return false;
    }
    LOGD("native_init_dmr success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_dmr(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkDmrData) {
    LOGD("native_proc_dmr nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    //int ret = -1;
    jclass clazz = env->GetObjectClass(rkDmrData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    int width = env->GetIntField(rkDmrData, env->GetFieldID(clazz, "width", "I"));
    int height = env->GetIntField(rkDmrData, env->GetFieldID(clazz, "height", "I"));
    rkxcam_img_fmt format = static_cast<rkxcam_img_fmt>(env->GetIntField(rkDmrData, env->GetFieldID(clazz, "format", "I")));
    rkxcam_clr_spc color = static_cast<rkxcam_clr_spc>(env->GetIntField(rkDmrData, env->GetFieldID(clazz, "color", "I")));

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkDmrData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo inInfo = getHardwareBufferInfo(inBuffer);
    AHardwareBuffer* inRgbBuffer = nullptr;
    android::sp<android::GraphicBuffer> inRgbGraphicBuffer = nullptr;

    if (format == RKXCAM_IMG_FMT_RGB) {
        inRgbGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGB_888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (inRgbGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        inRgbBuffer = AHardwareBuffer_from_GraphicBuffer(inRgbGraphicBuffer.get());
        if (inRgbBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGBA8888ToRGB888(inBuffer, inRgbBuffer);
        inInfo = getHardwareBufferInfo(inRgbBuffer);
    }

    //get out AHardwareBuffer
    android::sp<android::GraphicBuffer> outGraphicBuffer = new android::GraphicBuffer(width, height,
        format == RKXCAM_IMG_FMT_RGB ? HAL_PIXEL_FORMAT_RGB_888 : HAL_PIXEL_FORMAT_YCrCb_420_SP,
        GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (outGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return nullptr;
    }
    AHardwareBuffer* outBuffer = AHardwareBuffer_from_GraphicBuffer(outGraphicBuffer.get());
    if (outBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo outInfo = getHardwareBufferInfo(outBuffer);

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inInfo.fd, outInfo.fd, inInfo.virtualAddress, outInfo.virtualAddress);
    RkDmrData dmrData(inInfo.virtualAddress, inInfo.fd, outInfo.virtualAddress, outInfo.fd,
            width, height, format, color);
    if(!rkCameraAlgoManager->procDmr(dmrData)) {
        LOGE("procDmr failed");
        return nullptr;
    }

    if (format == RKXCAM_IMG_FMT_RGB) {
        android::sp<android::GraphicBuffer> outRgbaGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGBA_8888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (outRgbaGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        AHardwareBuffer* outRgbaBuffer = AHardwareBuffer_from_GraphicBuffer(outRgbaGraphicBuffer.get());
        if (outRgbaBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGB888ToRGBA8888(outBuffer, outRgbaBuffer);
        return AHardwareBuffer_toHardwareBuffer(env, outRgbaBuffer);
    }

    return AHardwareBuffer_toHardwareBuffer(env, outBuffer);
}


JNIEXPORT jboolean JNICALL native_destroy_dmr(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("native_destroy_dmr");
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroyDmr()) {
        LOGE("native_destroy_dmr failed");
        return false;
    }
    LOGD("native_destroy_dmr success");
    return true;
}

JNIEXPORT jboolean JNICALL native_init_doc_enhance(JNIEnv * env, jobject thiz, jlong nativeHandle)
{
    LOGD("native_init_doc_enhance nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->initDocEnhance()) {
        LOGE("native_init_doc_enhance failed");
        return false;
    }
    LOGD("native_init_doc_enhance success");
    return true;
}

JNIEXPORT jobject JNICALL native_proc_dd(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkDocEnhanceData) {
    LOGD("native_proc_dd nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    jclass clazz = env->GetObjectClass(rkDocEnhanceData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    int frameIndex = env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "frameIndex", "I"));
    int width = env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "width", "I"));
    int height = env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "height", "I"));
    rkxcam_img_fmt format = static_cast<rkxcam_img_fmt>(env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "format", "I")));
    rkxcam_clr_spc color = static_cast<rkxcam_clr_spc>(env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "color", "I")));

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkDocEnhanceData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo inInfo = getHardwareBufferInfo(inBuffer);
    AHardwareBuffer* inRgbBuffer = nullptr;
    android::sp<android::GraphicBuffer> inRgbGraphicBuffer = nullptr;

    if (format == RKXCAM_IMG_FMT_RGB) {
        inRgbGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGB_888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (inRgbGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        inRgbBuffer = AHardwareBuffer_from_GraphicBuffer(inRgbGraphicBuffer.get());
        if (inRgbBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGBA8888ToRGB888(inBuffer, inRgbBuffer);
        inInfo = getHardwareBufferInfo(inRgbBuffer);
    }

    //get out AHardwareBuffer
    android::sp<android::GraphicBuffer> outGraphicBuffer = new android::GraphicBuffer(width, height,
        format == RKXCAM_IMG_FMT_RGB ? HAL_PIXEL_FORMAT_RGB_888 : HAL_PIXEL_FORMAT_YCrCb_420_SP,
        GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (outGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return nullptr;
    }
    AHardwareBuffer* outBuffer = AHardwareBuffer_from_GraphicBuffer(outGraphicBuffer.get());
    if (outBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo outInfo = getHardwareBufferInfo(outBuffer);

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inInfo.fd, outInfo.fd, inInfo.virtualAddress, outInfo.virtualAddress);
    RkDocEnhanceData docEnhanceData(inInfo.virtualAddress, inInfo.fd, outInfo.virtualAddress, outInfo.fd,
            frameIndex, width, height, format, color);
    RkDdFrameData ddFrameData = rkCameraAlgoManager->procDD(docEnhanceData);
    LOGD("ddFrameData:%d, %d, %d, %d, %d, %d",
            ddFrameData.frameIndex, ddFrameData.width, ddFrameData.height, ddFrameData.isDetected,
            ddFrameData.rectX[0], ddFrameData.rectY[0]);

    if (format == RKXCAM_IMG_FMT_RGB) {
        android::sp<android::GraphicBuffer> outRgbaGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGBA_8888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (outRgbaGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        AHardwareBuffer* outRgbaBuffer = AHardwareBuffer_from_GraphicBuffer(outRgbaGraphicBuffer.get());
        if (outRgbaBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGB888ToRGBA8888(outBuffer, outRgbaBuffer);
    }

    jclass ddFrameDataClass = env->FindClass("com/android/camera/model/RkDdFrameData");
    jmethodID constructor = env->GetMethodID(ddFrameDataClass, "<init>", "(IIIZ[I[I)V");

    jintArray ddRectPointsXArray = env->NewIntArray(4);
    jintArray ddRectPointsYArray = env->NewIntArray(4);
    if (ddRectPointsXArray == nullptr || ddRectPointsYArray == nullptr) {
        LOGE("ddRectPointsXArray == nullptr || ddRectPointsYArray == nullptr");
        if (ddRectPointsXArray) env->DeleteLocalRef(ddRectPointsXArray);
        if (ddRectPointsYArray) env->DeleteLocalRef(ddRectPointsYArray);
    }

    env->SetIntArrayRegion(ddRectPointsXArray, 0, 4, ddFrameData.rectX);
    env->SetIntArrayRegion(ddRectPointsYArray, 0, 4, ddFrameData.rectY);

    jobject ddFrameDataObject = env->NewObject(ddFrameDataClass, constructor,
            ddFrameData.frameIndex, ddFrameData.width, ddFrameData.height,
            ddFrameData.isDetected, ddRectPointsXArray, ddRectPointsYArray);

    env->DeleteLocalRef(ddRectPointsXArray);
    env->DeleteLocalRef(ddRectPointsYArray);

    return ddFrameDataObject;
}

JNIEXPORT jobject JNICALL native_proc_de(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkDocEnhanceData) {
    LOGD("native_proc_de nativeHandle:%lld", nativeHandle);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    jclass clazz = env->GetObjectClass(rkDocEnhanceData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    int frameIndex = env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "frameIndex", "I"));
    int width = env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "width", "I"));
    int height = env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "height", "I"));
    jintArray rectXArray = static_cast<jintArray>(env->GetObjectField(rkDocEnhanceData, env->GetFieldID(clazz, "rectX", "[I")));
    jintArray rectYArray = static_cast<jintArray>(env->GetObjectField(rkDocEnhanceData, env->GetFieldID(clazz, "rectY", "[I")));
    jint* rectXElements = env->GetIntArrayElements(rectXArray, NULL);
    jint* rectYElements = env->GetIntArrayElements(rectYArray, NULL);
    int rectX[4];
    int rectY[4];
    std::copy(rectXElements, rectXElements + 4, rectX);
    std::copy(rectYElements, rectYElements + 4, rectY);
    env->ReleaseIntArrayElements(rectXArray, rectXElements, JNI_ABORT);
    env->ReleaseIntArrayElements(rectYArray, rectYElements, JNI_ABORT);
    rkxcam_img_fmt format = static_cast<rkxcam_img_fmt>(env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "format", "I")));
    rkxcam_clr_spc color = static_cast<rkxcam_clr_spc>(env->GetIntField(rkDocEnhanceData, env->GetFieldID(clazz, "color", "I")));

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkDocEnhanceData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo inInfo = getHardwareBufferInfo(inBuffer);
    AHardwareBuffer* inRgbBuffer = nullptr;
    android::sp<android::GraphicBuffer> inRgbGraphicBuffer = nullptr;

    if (format == RKXCAM_IMG_FMT_RGB) {
        inRgbGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGB_888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (inRgbGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        inRgbBuffer = AHardwareBuffer_from_GraphicBuffer(inRgbGraphicBuffer.get());
        if (inRgbBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGBA8888ToRGB888(inBuffer, inRgbBuffer);
        inInfo = getHardwareBufferInfo(inRgbBuffer);
    }

    //get out AHardwareBuffer
    android::sp<android::GraphicBuffer> outGraphicBuffer = new android::GraphicBuffer(width, height,
        format == RKXCAM_IMG_FMT_RGB ? HAL_PIXEL_FORMAT_RGB_888 : HAL_PIXEL_FORMAT_YCrCb_420_SP,
        GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (outGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return nullptr;
    }
    AHardwareBuffer* outBuffer = AHardwareBuffer_from_GraphicBuffer(outGraphicBuffer.get());
    if (outBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo outInfo = getHardwareBufferInfo(outBuffer);

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inInfo.fd, outInfo.fd, inInfo.virtualAddress, outInfo.virtualAddress);
    RkDocEnhanceData docEnhanceData(inInfo.virtualAddress, inInfo.fd, outInfo.virtualAddress, outInfo.fd,
            frameIndex, width, height, rectX, rectY, format, color);
    if(!rkCameraAlgoManager->procDE(docEnhanceData)) {
        LOGE("procDE failed");
        return nullptr;
    }

    if (format == RKXCAM_IMG_FMT_RGB) {
        android::sp<android::GraphicBuffer> outRgbaGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGBA_8888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (outRgbaGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        AHardwareBuffer* outRgbaBuffer = AHardwareBuffer_from_GraphicBuffer(outRgbaGraphicBuffer.get());
        if (outRgbaBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGB888ToRGBA8888(outBuffer, outRgbaBuffer);
        return AHardwareBuffer_toHardwareBuffer(env, outRgbaBuffer);
    }

    return AHardwareBuffer_toHardwareBuffer(env, outBuffer);
}


JNIEXPORT jboolean JNICALL native_destroy_doc_enhance(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("destroyDocEnhance");
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroyDocEnhance()) {
        LOGE("destroyDocEnhance failed");
        return false;
    }
    LOGD("destroyDocEnhance success");
    return true;
}

JNIEXPORT jboolean JNICALL native_init_smile_detect(JNIEnv * env, jobject thiz, jlong nativeHandle)
{
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);

    LOGD("@%s: nativeHandle:%p", __FUNCTION__, rkCameraAlgoManager);
    if(!rkCameraAlgoManager->initSmileDet()) {
        LOGE("@%s failed", __FUNCTION__);
        return false;
    }
    LOGD("@%s: success", __FUNCTION__);
    return true;
}

JNIEXPORT jobject JNICALL native_proc_smile_detect(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkSmileDetData) {
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    bool debug_en = property_get_bool("persist.sys.rkxcamjni.debug", false);
    if (debug_en)
        LOGD("nativeHandle:%p", rkCameraAlgoManager);

    jclass clazz = env->GetObjectClass(rkSmileDetData);
    jfieldID inHardwareBufferField = env->GetFieldID(clazz, "inHardwareBuffer", "Landroid/hardware/HardwareBuffer;");
    int frameIndex = env->GetIntField(rkSmileDetData, env->GetFieldID(clazz, "frameIndex", "I"));
    int width = env->GetIntField(rkSmileDetData, env->GetFieldID(clazz, "width", "I"));
    int height = env->GetIntField(rkSmileDetData, env->GetFieldID(clazz, "height", "I"));
    rkxcam_img_fmt format = static_cast<rkxcam_img_fmt>(env->GetIntField(rkSmileDetData, env->GetFieldID(clazz, "format", "I")));
    rkxcam_clr_spc color = static_cast<rkxcam_clr_spc>(env->GetIntField(rkSmileDetData, env->GetFieldID(clazz, "color", "I")));

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkSmileDetData, inHardwareBufferField);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo inInfo = getHardwareBufferInfo(inBuffer);
    AHardwareBuffer* inRgbBuffer = nullptr;
    android::sp<android::GraphicBuffer> inRgbGraphicBuffer = nullptr;

    if (format == RKXCAM_IMG_FMT_RGB) {
        inRgbGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGB_888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (inRgbGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        inRgbBuffer = AHardwareBuffer_from_GraphicBuffer(inRgbGraphicBuffer.get());
        if (inRgbBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGBA8888ToRGB888(inBuffer, inRgbBuffer);
        inInfo = getHardwareBufferInfo(inRgbBuffer);
    }

    //get out AHardwareBuffer
    android::sp<android::GraphicBuffer> outGraphicBuffer = new android::GraphicBuffer(width, height,
        format == RKXCAM_IMG_FMT_RGB ? HAL_PIXEL_FORMAT_RGB_888 : HAL_PIXEL_FORMAT_YCrCb_420_SP,
        GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (outGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return nullptr;
    }
    AHardwareBuffer* outBuffer = AHardwareBuffer_from_GraphicBuffer(outGraphicBuffer.get());
    if (outBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    HardwareBufferInfo outInfo = getHardwareBufferInfo(outBuffer);

    LOGD("inFd:%d, ouFd:%d,inVirtualAddress: %p, outVirtualAddress:%p", inInfo.fd, outInfo.fd, inInfo.virtualAddress, outInfo.virtualAddress);
    RkSmileDetData smileDetData(inInfo.virtualAddress, inInfo.fd, outInfo.virtualAddress, outInfo.fd,
            frameIndex, width, height, format, color);

    RkSmldFrameData smldFrameData = rkCameraAlgoManager->procSmileDet(smileDetData);
    LOGD("smldFrameData frameIndex:%d, wxh(%dx%d), isSmile:%d",
            smldFrameData.frameIndex, smldFrameData.width, smldFrameData.height, smldFrameData.isSmile);

    if (format == RKXCAM_IMG_FMT_RGB) {
        android::sp<android::GraphicBuffer> outRgbaGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_RGBA_8888,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
        if (outRgbaGraphicBuffer->initCheck() != android::NO_ERROR) {
            LOGE("Failed to create GraphicBuffer");
            return nullptr;
        }
        AHardwareBuffer* outRgbaBuffer = AHardwareBuffer_from_GraphicBuffer(outRgbaGraphicBuffer.get());
        if (outRgbaBuffer == nullptr) {
            LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
            return nullptr;
        }
        convertRGB888ToRGBA8888(outBuffer, outRgbaBuffer);
    }

    jclass smldFrameDataClass = env->FindClass("com/android/camera/model/RkSmldFrameData");
    jmethodID constructor = env->GetMethodID(smldFrameDataClass, "<init>", "(IIIZ)V");

    jobject smldFrameDataObject = env->NewObject(smldFrameDataClass, constructor,
            smldFrameData.frameIndex, smldFrameData.width, smldFrameData.height,
            smldFrameData.isSmile);

    return smldFrameDataObject;
}

JNIEXPORT jboolean JNICALL native_destroy_smile_detect(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("@%s", __FUNCTION__);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroySmileDet()) {
        LOGE("destroySmileDet failed");
        return false;
    }

    LOGD("@%s: success", __FUNCTION__);
    return true;
}

JNIEXPORT jboolean JNICALL native_exit(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("native_exit");
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    delete rkCameraAlgoManager;
    LOGD("native_exit success");
    return true;
}

//======================================================================================

static JNINativeMethod gMethods[] = {
    { "native_init", "(Ljava/lang/String;)J", (void*) native_init },
    { "native_init_bfc", "(J)Z", (void*) native_init_bfc },
    { "native_proc_bfc", "(JLcom/android/camera/model/RkFaceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_bfc },
    { "native_destroy_bfc", "(J)Z", (void*) native_destroy_bfc },
    { "native_init_faceDetect", "(Ljava/lang/String;II)Z", (void*) native_init_faceDetect },
    { "native_proc_faceDetect", "(Lcom/android/camera/model/RkFaceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_faceDetect },
    { "native_destroy_faceDetect", "()Z", (void*) native_destroy_faceDetect },
    { "native_init_handGesture", "(Ljava/lang/String;II)Z", (void*) native_init_handGesture },
    { "native_proc_handGesture", "(Lcom/android/camera/model/RkHandData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_handGesture },
    { "native_destroy_handGesture", "()Z", (void*) native_destroy_handGesture },
    { "native_init_dmr", "(J)Z", (void*) native_init_dmr },
    { "native_proc_dmr", "(JLcom/android/camera/model/RkDmrData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_dmr },
    { "native_destroy_dmr", "(J)Z", (void*) native_destroy_dmr },
    { "native_init_doc_enhance", "(J)Z", (void*) native_init_doc_enhance },
    { "native_proc_dd", "(JLcom/android/camera/model/RkDocEnhanceData;)Lcom/android/camera/model/RkDdFrameData;", (void*) native_proc_dd },
    { "native_proc_de", "(JLcom/android/camera/model/RkDocEnhanceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_de },
    { "native_destroy_doc_enhance", "(J)Z", (void*) native_destroy_doc_enhance },
    { "native_init_smile_detect", "(J)Z", (void*) native_init_smile_detect },
    { "native_proc_smile_detect", "(JLcom/android/camera/model/RkSmileDetData;)Lcom/android/camera/model/RkSmldFrameData;", (void*) native_proc_smile_detect },
    { "native_destroy_smile_detect", "(J)Z", (void*) native_destroy_smile_detect },
    { "native_exit", "(J)Z", (void*) native_exit }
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

    const char* kClassName = "com/android/camera/jni/RkCameraAlgoManager";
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
