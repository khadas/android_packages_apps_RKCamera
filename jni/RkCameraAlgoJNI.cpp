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
#include <im2d_api/im2d.h>
#include <hardware/hardware_rockchip.h>
#include "RgaCropScale.h"
#define MAX_FACE_COUNT 20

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

const char *mModelsPath = nullptr;
android::sp<android::GraphicBuffer> mBfcGraphicBuffer;
AHardwareBuffer* mBfcOutBuffer;
void* mBfcOutVirtualAddress;
int mBfcOutFd;

struct fields_t {
    jfieldID    inHardwareBuffer;
    jfieldID    width;
    jfieldID    height;
    jfieldID    faceDevOrientation;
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
    jfieldID    deviceOrientation;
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
    if ((width  & 0x1F) != 0) {
        LOGE("width is not 32 aligned");
        return nullptr;
    }
    int height = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "height", "I"));
    int deviceOrientation = env->GetIntField(rkFaceData, env->GetFieldID(clazz, "deviceOrientation", "I"));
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
            width, height, deviceOrientation, format, color, bfcMode,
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

JNIEXPORT jboolean JNICALL native_init_faceDetect(JNIEnv * env, jobject thiz, jlong nativeHandle, jint width, jint height)
{
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);

    LOGD("@%s: nativeHandle:%p", __FUNCTION__, rkCameraAlgoManager);
    if(!rkCameraAlgoManager->initFaceDet(width, height)) {
        LOGE("@%s failed", __FUNCTION__);
        return false;
    }
    LOGD("@%s: success", __FUNCTION__);
    return true;
}

JNIEXPORT jobject JNICALL native_proc_faceDetect(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkFaceData) {
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    int ret = -1;
    int nProcIdx = 0;
    rkxcam_fcdet_cfg *configFaceDet = nullptr;

    bool debug_en = property_get_bool("persist.sys.rkxcamjni.debug", false);
    if (debug_en) {
        LOGD("enter !");
        LOGD("nativeHandle:%p", rkCameraAlgoManager);
    }

    //jclass clazz = env->GetObjectClass(rkFaceData);
    jclass rectClazz = env->FindClass("android/graphics/Rect");
    jclass mRectClass = (jclass) env->NewGlobalRef(rectClazz);

    jobject rect = env->NewObject(mRectClass, fields.rect_constructor);

    int width = env->GetIntField(rkFaceData, fields.width);
    int height = env->GetIntField(rkFaceData, fields.height);
    int deviceOrientation = env->GetIntField(rkFaceData, fields.faceDevOrientation);
    int faceNum = env->GetIntField(rkFaceData, fields.faceNum);
    //LOGD("faceNum: %d", faceNum);
    if (debug_en)
        LOGD("wxh(%dx%d), faceNum: %d, rkCameraAlgoManager->nFaceDetProcIdx(%d)", width, height, faceNum, rkCameraAlgoManager->nProcIdx);

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkFaceData, fields.inHardwareBuffer);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    //get in fd
    int inFd = AHardwareBuffer_getNativeHandle(inBuffer)->data[0];

    //get in address
    void* inVirtualAddress;
    int inResult = AHardwareBuffer_lock(inBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &inVirtualAddress);
    if (inResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return nullptr;
    }
    rkxcam_proc_params procParams;

    rkxcam_imgbuf_info &srcBufInfo = procParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstBufInfo = procParams.stDstImgInfos[0];

    //get out fd
    //get out address
    srcBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    srcBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    srcBufInfo.nPixWid = width;
    srcBufInfo.nPixHgt = height;
    srcBufInfo.nEleDepth = 8;
    srcBufInfo.nAlignment = 1;
    srcBufInfo.nPlaneNum = 2;
    srcBufInfo.aWidStrides[0] = width;
    srcBufInfo.aWidStrides[1] = width / 2;
    srcBufInfo.aHgtStrides[0] = height;
    srcBufInfo.aHgtStrides[1] = height / 2;
    srcBufInfo.nFdValue = inFd;
    srcBufInfo.nFdIndex++;
    srcBufInfo.nBufferSize = width * height * 3 /2;
    srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    srcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) + width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcBufInfo);
    memcpy(&dstBufInfo, &srcBufInfo, sizeof(rkxcam_imgbuf_info));

    dstBufInfo.nFdValue = rkCameraAlgoManager->mOutFd;
    dstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkCameraAlgoManager->mOutVirtualAddress);
    dstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkCameraAlgoManager->mOutVirtualAddress) + width * height;

    procParams.nSrcImgNum = 1;
    procParams.nDstImgNum = 1;
    procParams.nProcIdx = rkCameraAlgoManager->nProcIdx;
    nProcIdx = rkCameraAlgoManager->nProcIdx++;
    procParams.bEnablePropControl = 0;
    procParams.bEnableSliderControl = 0;
    procParams.nRotateAngle = deviceOrientation;

    bool  dump_en = property_get_bool("vendor.rkxcam.dumpenable", false);
    int32_t dump_start = property_get_int32("vendor.rkxcam.dumpstart", 0);

    if (dump_en && (nProcIdx > dump_start) && (nProcIdx < dump_start + 10)) {
        char filename[128];
        filename[0] = 0x00;
        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_faceDet_in_%dx%d_%d_nv12.yuv", width, height, nProcIdx);
        LOGD("inFilePath:%s", filename);
        saveNV12ToFile(inVirtualAddress, width, height, filename);
    }

    //LOGD("rkxcam_proc nProcIdx:%d", nProcIdx);
    ret = rkxcam_proc(rkCameraAlgoManager->mContextFaceDet, &procParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
        return nullptr;
    }

    configFaceDet = rkCameraAlgoManager->mConfigFaceDet;

    if (nProcIdx%0xf == 0) {
        LOGI("Face num: %d\n", configFaceDet->nFaceNum);
        for (uint32_t i = 0; i < configFaceDet->nFaceNum; i++) {
            LOGI("Face %d: [x=%d, y=%d, w=%d, h=%d]\n", i,
                configFaceDet->aFaceRect[i].x, configFaceDet->aFaceRect[i].y,
                configFaceDet->aFaceRect[i].w, configFaceDet->aFaceRect[i].h);
        }
    }
    faceNum = configFaceDet->nFaceNum;
    env->SetIntField(rkFaceData, fields.faceNum, faceNum);
    env->SetIntField(rect, fields.rect_left, configFaceDet->aFaceRect[0].x);
    env->SetIntField(rect, fields.rect_top, configFaceDet->aFaceRect[0].y);
    env->SetIntField(rect, fields.rect_right, (configFaceDet->aFaceRect[0].x+configFaceDet->aFaceRect[0].w));
    env->SetIntField(rect, fields.rect_bottom, (configFaceDet->aFaceRect[0].x+configFaceDet->aFaceRect[0].h));
    env->SetObjectField(rkFaceData, fields.faceRect, rect);
    uint32_t i;
    im_rect FaceRect[MAX_FACE_COUNT] = {};

    if (configFaceDet->nFaceNum > 0) {
        for (i = 0; i < configFaceDet->nFaceNum; i++) {
            FaceRect[i].x = configFaceDet->aFaceRect[i].x & (~0x01);
            FaceRect[i].y = configFaceDet->aFaceRect[i].y & (~0x01);
            FaceRect[i].width = configFaceDet->aFaceRect[i].w & (~0x01);
            FaceRect[i].height = configFaceDet->aFaceRect[i].h & (~0x01);
            LOGD("face[%d][%d %d %d %d]",i,
                  FaceRect[i].x, FaceRect[i].y,
                  FaceRect[i].width, FaceRect[i].height);
        }

        android::rkcamera::RgaCropScale::Params rgaout;
        rgaout.fd = -1;
        rgaout.fmt = HAL_PIXEL_FORMAT_YCrCb_NV12;
        rgaout.vir_addr = (char*)inVirtualAddress;
        rgaout.width = width;
        rgaout.height = height;
        rgaout.offset_x = 0;
        rgaout.offset_y = 0;
        rgaout.width_stride = width;
        rgaout.height_stride = height;
        android::rkcamera::RgaCropScale::ImDrawRectArray(&rgaout, FaceRect, configFaceDet->nFaceNum);
    }
    //convertNV12ToNV21(rkCameraAlgoManager->mOutVirtualAddress, width, height);

    if (dump_en && (nProcIdx > dump_start) && (nProcIdx < dump_start + 10)) {
        char filename[128];
        filename[0] = 0x00;
        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_faceDet_out_%dx%d_%d_nv12.yuv", width, height, nProcIdx);
        LOGD("outFilePath:%s", filename);
        saveNV12ToFile(rkCameraAlgoManager->mOutVirtualAddress, width, height, filename);
    }

    AHardwareBuffer_unlock(inBuffer, nullptr);

    env->DeleteLocalRef(rect);
    if (mRectClass != NULL) {
        env->DeleteGlobalRef(mRectClass);
        mRectClass = NULL;
    }

    return AHardwareBuffer_toHardwareBuffer(env, rkCameraAlgoManager->mOutBuffer);
}

JNIEXPORT jboolean JNICALL native_destroy_faceDetect(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("@%s", __FUNCTION__);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroyFaceDet()) {
        LOGE("destroySmileDet failed");
        return false;
    }

    LOGD("@%s: success", __FUNCTION__);
    return true;
}

JNIEXPORT jboolean JNICALL native_init_handGesture(JNIEnv * env, jobject thiz, jlong nativeHandle, jint width, jint height)
{
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);

    LOGD("@%s: nativeHandle:%p", __FUNCTION__, rkCameraAlgoManager);
    if(!rkCameraAlgoManager->initHandGst(width, height)) {
        LOGE("@%s failed", __FUNCTION__);
        return false;
    }
    LOGD("@%s: success", __FUNCTION__);
    return true;
}

JNIEXPORT jobject JNICALL native_proc_handGesture(JNIEnv * env, jobject thiz, jlong nativeHandle, jobject rkHandData) {
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    int ret = -1;
    int nProcIdx = 0;
    rkxcam_hdgst_cfg *configHandGst = nullptr;

    bool debug_en = property_get_bool("persist.sys.rkxcamjni.debug", false);
    if (debug_en) {
        LOGD("enter !");
        LOGD("nativeHandle:%p", rkCameraAlgoManager);
    }
    //jclass clazz = env->GetObjectClass(rkHandData);
    //jfieldID handRect_field = env->GetFieldID(clazz, "handRect", "Landroid/graphics/Rect;");

    jclass rectClazz = env->FindClass("android/graphics/Rect");
    jclass mRectClass = (jclass) env->NewGlobalRef(rectClazz);

    jobject rect = env->NewObject(mRectClass, fields.rect_constructor);

    int width = env->GetIntField(rkHandData, fields.handwidth);
    int height = env->GetIntField(rkHandData, fields.handheight);
    int deviceOrientation = env->GetIntField(rkHandData, fields.deviceOrientation);
    int handNum = env->GetIntField(rkHandData, fields.handNum);
    int handGsture = env->GetIntField(rkHandData, fields.handGsture);
    LOGD("handNum: %d, handGsture(%d), deviceOrientation(%d)", handNum, handGsture, deviceOrientation);

    //get in AHardwareBuffer
    jobject inHardwareBufferObj = env->GetObjectField(rkHandData, fields.inHandHardwareBuffer);
    AHardwareBuffer* inBuffer = AHardwareBuffer_fromHardwareBuffer(env, inHardwareBufferObj);
    if (inBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return nullptr;
    }
    //get in fd & viraddress
    int inFd = AHardwareBuffer_getNativeHandle(inBuffer)->data[0];
    void* inVirtualAddress;
    int inResult = AHardwareBuffer_lock(inBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &inVirtualAddress);
    if (inResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return nullptr;
    }

    rkxcam_proc_params procParams;
    rkxcam_imgbuf_info &srcBufInfo = procParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstBufInfo = procParams.stDstImgInfos[0];

    //get out fd &out address
    srcBufInfo.nColorSpace = RKXCAM_CLR_SPC_YUV_709_FULL;
    srcBufInfo.nPixFmt = RKXCAM_IMG_FMT_NV12;
    srcBufInfo.nPixWid = width;
    srcBufInfo.nPixHgt = height;
    srcBufInfo.nEleDepth = 8;
    srcBufInfo.nAlignment = 1;
    srcBufInfo.nPlaneNum = 2;
    srcBufInfo.aWidStrides[0] = width;
    srcBufInfo.aWidStrides[1] = width / 2;
    srcBufInfo.aHgtStrides[0] = height;
    srcBufInfo.aHgtStrides[1] = height / 2;
    srcBufInfo.nFdValue = inFd;
    srcBufInfo.nFdIndex++;
    srcBufInfo.nBufferSize = width * height * 3 /2;
    srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(inVirtualAddress);
    srcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(inVirtualAddress) + width * height;
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcBufInfo);
    memcpy(&dstBufInfo, &srcBufInfo, sizeof(rkxcam_imgbuf_info));

    dstBufInfo.nFdValue = rkCameraAlgoManager->mOutFd;
    dstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkCameraAlgoManager->mOutVirtualAddress);
    dstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkCameraAlgoManager->mOutVirtualAddress) + width * height;

    procParams.nSrcImgNum = 1;
    procParams.nDstImgNum = 1;
    procParams.nProcIdx = rkCameraAlgoManager->nProcIdx;
    nProcIdx = rkCameraAlgoManager->nProcIdx++;
    procParams.bEnablePropControl = 0;
    procParams.bEnableSliderControl = 0;
    procParams.nRotateAngle = deviceOrientation;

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

    //if (nProcIdx %3 == 0) {
        ret = rkxcam_proc(rkCameraAlgoManager->mContextHandGst, &procParams);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
            return nullptr;
        }
    //}

    configHandGst = rkCameraAlgoManager->mConfigHandGst;
    if (nProcIdx%0xf == 0) {
        LOGI("Hand num: %d\n", configHandGst->nHandNum);
        for (uint32_t i = 0; i < configHandGst->nHandNum; i++) {
            LOGI("HandRectnum: %d: [x=%d, y=%d, w=%d, h=%d], handGsture(%d).\n", i,
                configHandGst->aHandRect[i].x, configHandGst->aHandRect[i].y,
                configHandGst->aHandRect[i].w, configHandGst->aHandRect[i].h,
                configHandGst->aHandGsture);
        }
    }

    handNum = configHandGst->nHandNum;
    handGsture = configHandGst->aHandGsture[0];
    env->SetIntField(rkHandData, fields.handNum, handNum);
    env->SetIntField(rect, fields.rect_left, configHandGst->aHandRect[0].x);
    env->SetIntField(rect, fields.rect_top, configHandGst->aHandRect[0].y);
    env->SetIntField(rect, fields.rect_right, (configHandGst->aHandRect[0].x+configHandGst->aHandRect[0].w));
    env->SetIntField(rect, fields.rect_bottom, (configHandGst->aHandRect[0].x+configHandGst->aHandRect[0].h));
    //env->SetObjectField(rkHandData, handRect_field, rect);
    env->SetIntField(rkHandData, fields.handGsture, handGsture);

    LOGD("nProcIdx:%d", nProcIdx);
    if (dump_en && nProcIdx < 5) {
        char filename[128];
        filename[0] = 0x00;
        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_handGesture_out_%dx%d_%d_nv12.yuv", width, height, nProcIdx-1);
        LOGD("outFilePath:%s", filename);
        saveNV12ToFile(rkCameraAlgoManager->mOutVirtualAddress, width, height, filename);
    }

    uint32_t i;
    im_rect HandRect[MAX_FACE_COUNT] = {};

    if (configHandGst->nHandNum > 0) {
        for (i = 0; i < configHandGst->nHandNum; i++) {
            HandRect[i].x = configHandGst->aHandRect[i].x & (~0x01);
            HandRect[i].y = configHandGst->aHandRect[i].y & (~0x01);
            HandRect[i].width = configHandGst->aHandRect[i].w & (~0x01);
            HandRect[i].height = configHandGst->aHandRect[i].h & (~0x01);
            LOGD("face[%d][%d %d %d %d]",i,
                  HandRect[i].x, HandRect[i].y,
                  HandRect[i].width, HandRect[i].height);
        }

        android::rkcamera::RgaCropScale::Params rgaout;
        rgaout.fd = -1;
        rgaout.fmt = HAL_PIXEL_FORMAT_YCrCb_NV12;
        rgaout.vir_addr = (char*)inVirtualAddress;
        rgaout.width = width;
        rgaout.height = height;
        rgaout.offset_x = 0;
        rgaout.offset_y = 0;
        rgaout.width_stride = width;
        rgaout.height_stride = height;
        handNum = 1;
        android::rkcamera::RgaCropScale::ImDrawRectArray(&rgaout, HandRect, handNum);
    }

    //convertNV12ToNV21(rkCameraAlgoManager->mOutVirtualAddress, width, height);
    AHardwareBuffer_unlock(inBuffer, nullptr);

    env->DeleteLocalRef(rect);
    if (mRectClass != NULL) {
        env->DeleteGlobalRef(mRectClass);
        mRectClass = NULL;
    }

    return AHardwareBuffer_toHardwareBuffer(env, rkCameraAlgoManager->mOutBuffer);
}

JNIEXPORT jboolean JNICALL native_destroy_handGesture(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("@%s", __FUNCTION__);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroyHandGst()) {
        LOGE("destroySmileDet failed");
        return false;
    }

    LOGD("@%s: success", __FUNCTION__);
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
    int devOrientation = env->GetIntField(rkSmileDetData, env->GetFieldID(clazz, "deviceOrientation", "I"));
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
            frameIndex, width, height, format, color, devOrientation);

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

JNIEXPORT jboolean JNICALL native_reinit_buf(JNIEnv * env, jobject thiz, jlong nativeHandle, jint width, jint height)
{
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);

    LOGD("@%s: nativeHandle:%p", __FUNCTION__, rkCameraAlgoManager);
    if(!rkCameraAlgoManager->reInitBuf(width, height)) {
        LOGE("@%s failed", __FUNCTION__);
        return false;
    }
    LOGD("@%s: success", __FUNCTION__);
    return true;
}

JNIEXPORT jboolean JNICALL native_destroy_buf(JNIEnv * env, jobject thiz, long nativeHandle) {
    LOGD("@%s", __FUNCTION__);
    RkCameraAlgoManager* rkCameraAlgoManager = reinterpret_cast<RkCameraAlgoManager*>(nativeHandle);
    if(!rkCameraAlgoManager->destroyBuf()) {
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
    { "native_init_faceDetect", "(JII)Z", (void*) native_init_faceDetect },
    { "native_proc_faceDetect", "(JLcom/android/camera/model/RkFaceData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_faceDetect },
    { "native_destroy_faceDetect", "(J)Z", (void*) native_destroy_faceDetect },
    { "native_init_handGesture", "(JII)Z", (void*) native_init_handGesture },
    { "native_proc_handGesture", "(JLcom/android/camera/model/RkHandData;)Landroid/hardware/HardwareBuffer;", (void*) native_proc_handGesture },
    { "native_destroy_handGesture", "(J)Z", (void*) native_destroy_handGesture },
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
    { "native_reinit_buf", "(JII)Z", (void*) native_reinit_buf },
    { "native_destroy_buf", "(J)Z", (void*) native_destroy_buf },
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
        { "com/android/camera/model/RkFaceData", "deviceOrientation", "I", &fields.faceDevOrientation },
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
        { "com/android/camera/model/RkHandData", "deviceOrientation", "I", &fields.deviceOrientation },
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
