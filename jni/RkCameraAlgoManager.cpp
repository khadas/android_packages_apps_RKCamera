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

#include "RkCameraAlgoManager.h"
#include <cutils/properties.h>
#include <im2d_api/im2d.h>
#include <hardware/hardware_rockchip.h>
#include "RgaCropScale.h"

using namespace android;

RkCameraAlgoManager::RkCameraAlgoManager(const char* modelsPath) {
    mModelsPath = modelsPath;
}

RkCameraAlgoManager::~RkCameraAlgoManager() {
    ALOGD("%s", __FUNCTION__);
    exit();
}

void RkCameraAlgoManager::saveNV12ToFile(void* outAddress, int width, int height, const std::string& filePath) {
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

void RkCameraAlgoManager::saveRGBToFile(void* outAddress, int width, int height, const std::string& filePath) {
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

void RkCameraAlgoManager::convertNV12ToNV21(void* outVirtualAddress, int width, int height) {
    int y_size = width * height;
    int uv_size = (width / 2) * (height / 2) * 2;

    uint8_t* data = static_cast<uint8_t*>(outVirtualAddress);

    for (int i = 0; i < uv_size; i += 2) {
        std::swap(data[y_size + i], data[y_size + i + 1]);
    }
}

bool RkCameraAlgoManager::initBfc() {
    LOGD("initBfc");
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextBfcPreview, mModelsPath, 2);
    ret = rkxcam_set_cache_path(mContextBfcPicture, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    rkxcam_init_params initBfcParams;
    initBfcParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initBfcParams.nExtenFlag = 0;
    int order = 0;
    initBfcParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_BFC;
    initBfcParams.nModNumInPipe = 1;
    LOGD("rkxcam_init bfc");
    ret = rkxcam_init(&mContextBfcPreview, &initBfcParams);
    ret = rkxcam_init(&mContextBfcPicture, &initBfcParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() bfc %d, Please check the API parameters!\n", ret);
        return false;
    }
    LOGD("rkxcam_init bfc success");
    return true;
}

bool RkCameraAlgoManager::procBfc(RkBfcData rkBfcData) {
    LOGD("native_proc_face rkBfcData:%s", rkBfcData.toString().c_str());
    int ret = -1;
    rkxcam_proc_params procBfcParams;
    rkxcam_imgbuf_info &srcBfcBufInfo = procBfcParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstBfcBufInfo = procBfcParams.stDstImgInfos[0];
    rkxcam_bfc_cfg *configBfc = nullptr;
    rkxcam_bfc_face_att faceAttr;
    rkxcam_bfc_style_attr styleAttr;

    configBfc = (rkxcam_bfc_cfg *)rkxcam_get_default_cfg(mContextBfcPreview, 0, RKXCAM_MODULE_AI_BFC);
    if (rkBfcData.format == RKXCAM_IMG_FMT_RGB) {
        configBfc = (rkxcam_bfc_cfg *)rkxcam_get_default_cfg(mContextBfcPicture, 0, RKXCAM_MODULE_AI_BFC);
    }
    configBfc->bEnableBFC = 1;
    configBfc->eMode = rkBfcData.bfcMode;

    faceAttr.nBlusher = rkBfcData.blusher;
    faceAttr.nEyeZoom = rkBfcData.eyeZoom;
    faceAttr.nFaceSlim = rkBfcData.faceSlim;
    faceAttr.nFaceWhitening = rkBfcData.faceWhitening;
    faceAttr.nLipstick = rkBfcData.lipStick;
    faceAttr.nSmooth = rkBfcData.smooth;
    configBfc->sFaceAttr = faceAttr;

    styleAttr.eStyle = rkBfcData.styleMode;
    styleAttr.nSaturation = rkBfcData.saturation;
    styleAttr.nContrast = rkBfcData.contrast;
    styleAttr.nBrightness = rkBfcData.brightness;
    styleAttr.nTemperature = rkBfcData.temperature;
    configBfc->sStyleAttr = styleAttr;

    srcBfcBufInfo.nColorSpace = rkBfcData.color;
    srcBfcBufInfo.nPixFmt = rkBfcData.format;
    srcBfcBufInfo.nPixWid = rkBfcData.width;
    srcBfcBufInfo.nPixHgt = rkBfcData.height;
    srcBfcBufInfo.nEleDepth = 8;
    srcBfcBufInfo.nAlignment = 1;
    srcBfcBufInfo.nPlaneNum = 2;
    srcBfcBufInfo.aWidStrides[0] = rkBfcData.width;
    srcBfcBufInfo.aWidStrides[1] = rkBfcData.width / 2;
    srcBfcBufInfo.aHgtStrides[0] = rkBfcData.height;
    srcBfcBufInfo.aHgtStrides[1] = rkBfcData.height / 2;
    srcBfcBufInfo.nFdValue = rkBfcData.bfcInFd;
    srcBfcBufInfo.nFdIndex++;
    srcBfcBufInfo.nBufferSize = rkBfcData.width * rkBfcData.height * 3 / 2;
    srcBfcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkBfcData.bfcInVirtualAddress);
    srcBfcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkBfcData.bfcInVirtualAddress) +
            rkBfcData.width * rkBfcData.height;
    if (rkBfcData.format == RKXCAM_IMG_FMT_RGB) {
        srcBfcBufInfo.nPlaneNum = 1;
        srcBfcBufInfo.aPlaneElems[0] = 3;
        srcBfcBufInfo.aWidStrides[0] = rkBfcData.width * 3;
        srcBfcBufInfo.aHgtStrides[0] = rkBfcData.height;
        srcBfcBufInfo.nBufferSize = rkBfcData.width * rkBfcData.height * 3;
        srcBfcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkBfcData.bfcInVirtualAddress);
        srcBfcBufInfo.aPlaneAddrs[1] = 0x0;
    }
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcBfcBufInfo);
    memcpy(&dstBfcBufInfo, &srcBfcBufInfo, sizeof(rkxcam_imgbuf_info));

    dstBfcBufInfo.nFdValue = rkBfcData.bfcOutFd;
    dstBfcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkBfcData.bfcOutVirtualAddress);
    dstBfcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkBfcData.bfcOutVirtualAddress) +
            rkBfcData.width * rkBfcData.height;

    procBfcParams.nSrcImgNum = 1;
    procBfcParams.nDstImgNum = 1;
    procBfcParams.nRotateAngle = rkBfcData.deviceOrientation;
    if (rkBfcData.format == RKXCAM_IMG_FMT_NV12) {
        procBfcParams.nProcIdx = nBfcPreviewProcIdx;
        nBfcPreviewProcIdx++;
    } else if (rkBfcData.format == RKXCAM_IMG_FMT_RGB) {
        srcBfcBufInfo.aPlaneAddrs[1] = 0x0;
        dstBfcBufInfo.aPlaneAddrs[1] = 0x0;
        procBfcParams.nProcIdx = nBfcPictureProcIdx;
        nBfcPictureProcIdx++;
    }

    procBfcParams.bEnablePropControl = 0;
    procBfcParams.bEnableSliderControl = 0;

    if (rkBfcData.format == RKXCAM_IMG_FMT_NV12) {
        /*std::string inFilePath = mModelsPath + std::to_string(nBfcPreviewProcIdx - 1) + "_in_bfc_nv12.yuv";
        saveNV12ToFile(rkBfcData.bfcInVirtualAddress, rkBfcData.width, rkBfcData.height, inFilePath);*/
        ret = rkxcam_proc(mContextBfcPreview, &procBfcParams);
        LOGD("rkxcam_proc mContextBfcPreview ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
            return false;
        }
        /*std::string faceFilePath = mModelsPath + std::to_string(nBfcPreviewProcIdx - 1) + "_out_bfc_nv12.yuv";
        saveNV12ToFile(rkBfcData.bfcOutVirtualAddress, rkBfcData.width, rkBfcData.height, faceFilePath);*/
        convertNV12ToNV21(rkBfcData.bfcOutVirtualAddress, rkBfcData.width, rkBfcData.height);
    } else if (rkBfcData.format == RKXCAM_IMG_FMT_RGB) {
        /*std::string inFilePath = mModelsPath + std::to_string(nBfcPictureProcIdx - 1) + "_in_bfc.rgb";
        saveRGBToFile(rkBfcData.bfcInVirtualAddress, rkBfcData.width, rkBfcData.height, inFilePath);*/
        ret = rkxcam_proc(mContextBfcPicture, &procBfcParams);
        LOGD("rkxcam_proc mContextBfcPicture ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() face %d, Please check the API parameters!\n", ret);
            return false;
        }
        /*std::string outFilePath = mModelsPath + std::to_string(nBfcPictureProcIdx - 1) + "_out_bfc.rgb";
        saveRGBToFile(rkBfcData.bfcOutVirtualAddress, rkBfcData.width, rkBfcData.height, outFilePath);*/
    }
    return true;
}


bool RkCameraAlgoManager::destroyBfc() {
    LOGD("destroyBfc");
    int ret = -1;
    ret = rkxcam_deinit(mContextBfcPreview);
    ret = rkxcam_deinit(mContextBfcPicture);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() face %d\n", ret);
        return false;
    }
    LOGD("destroyBfc success");
    return true;
}

bool RkCameraAlgoManager::initDmr() {
    LOGD("initDmr");
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextDmr, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    rkxcam_init_params initDmrParams;
    initDmrParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initDmrParams.nExtenFlag = 0;
    int order = 0;
    initDmrParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_DMR;
    initDmrParams.nModNumInPipe = 1;
    LOGD("rkxcam_init dmr");
    ret = rkxcam_init(&mContextDmr, &initDmrParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() dmr %d, Please check the API parameters!\n", ret);
        return false;
    }
    LOGD("rkxcam_init dmr success");
    return true;
}

bool RkCameraAlgoManager::procDmr(RkDmrData rkDmrData) {
    LOGD("procDmr RkDmrData:%s", rkDmrData.toString().c_str());
    int ret = -1;
    rkxcam_proc_params procDmrParams;
    rkxcam_imgbuf_info &srcDmrBufInfo = procDmrParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstDmrBufInfo = procDmrParams.stDstImgInfos[0];
    rkxcam_dmr_cfg  *configDmr = nullptr;

    configDmr = (rkxcam_dmr_cfg *)rkxcam_get_default_cfg(mContextDmr, 0, RKXCAM_MODULE_AI_DMR);
    configDmr->bEnableDMR  = 1;

    srcDmrBufInfo.nColorSpace = rkDmrData.color;
    srcDmrBufInfo.nPixFmt = rkDmrData.format;
    srcDmrBufInfo.nPixWid = rkDmrData.width;
    srcDmrBufInfo.nPixHgt = rkDmrData.height;
    srcDmrBufInfo.nEleDepth = 8;
    srcDmrBufInfo.nAlignment = 1;
    srcDmrBufInfo.nPlaneNum = 2;
    srcDmrBufInfo.aWidStrides[0] = rkDmrData.width;
    srcDmrBufInfo.aWidStrides[1] = rkDmrData.width / 2;
    srcDmrBufInfo.aHgtStrides[0] = rkDmrData.height;
    srcDmrBufInfo.aHgtStrides[1] = rkDmrData.height / 2;
    srcDmrBufInfo.nFdValue = rkDmrData.dmrInFd;
    srcDmrBufInfo.nFdIndex++;
    srcDmrBufInfo.nBufferSize = rkDmrData.width * rkDmrData.height * 3 / 2;
    srcDmrBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDmrData.dmrInVirtualAddress);
    srcDmrBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkDmrData.dmrInVirtualAddress) +
            rkDmrData.width * rkDmrData.height;
    if (rkDmrData.format == RKXCAM_IMG_FMT_RGB) {
        srcDmrBufInfo.nPlaneNum = 1;
        srcDmrBufInfo.aPlaneElems[0] = 3;
        srcDmrBufInfo.aWidStrides[0] = rkDmrData.width * 3;
        srcDmrBufInfo.aHgtStrides[0] = rkDmrData.height;
        srcDmrBufInfo.nBufferSize = rkDmrData.width * rkDmrData.height * 3;
        srcDmrBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDmrData.dmrInVirtualAddress);
        srcDmrBufInfo.aPlaneAddrs[1] = 0x0;
    }
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcDmrBufInfo);
    memcpy(&dstDmrBufInfo, &srcDmrBufInfo, sizeof(rkxcam_imgbuf_info));

    dstDmrBufInfo.nFdValue = rkDmrData.dmrOutFd;
    dstDmrBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDmrData.dmrOutVirtualAddress);
    dstDmrBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkDmrData.dmrOutVirtualAddress) +
            rkDmrData.width * rkDmrData.height;

    procDmrParams.nSrcImgNum = 1;
    procDmrParams.nDstImgNum = 1;
    procDmrParams.nProcIdx = nDmrProcIdx;
    nDmrProcIdx++;

    procDmrParams.bEnablePropControl = 0;
    procDmrParams.bEnableSliderControl = 0;

    if (rkDmrData.format == RKXCAM_IMG_FMT_NV12) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDmrProcIdx - 1) + "_in_dmr_nv12.yuv";
        saveNV12ToFile(rkDmrData.dmrInVirtualAddress, rkDmrData.width, rkDmrData.height, inFilePath);*/
        ret = rkxcam_proc(mContextDmr, &procDmrParams);
        LOGD("rkxcam_proc mContextDmr ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() dmr %d, Please check the API parameters!\n", ret);
            return false;
        }
        /*std::string faceFilePath = mModelsPath + std::to_string(nDmrProcIdx - 1) + "_out_dmr_nv12.yuv";
        LOGD("faceFilePath:%s", faceFilePath.c_str());
        saveNV12ToFile(rkDmrData.dmrOutVirtualAddress, rkDmrData.width, rkDmrData.height, faceFilePath);*/
        convertNV12ToNV21(rkDmrData.dmrOutVirtualAddress, rkDmrData.width, rkDmrData.height);
    } else if (rkDmrData.format == RKXCAM_IMG_FMT_RGB) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDmrProcIdx - 1) + "_in_dmr.rgb";
        saveRGBToFile(rkDmrData.dmrInVirtualAddress, rkDmrData.width, rkDmrData.height, inFilePath);*/
        ret = rkxcam_proc(mContextDmr, &procDmrParams);
        LOGD("rkxcam_proc mContextDmr ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() dmr %d, Please check the API parameters!\n", ret);
            return false;
        }
        /*std::string outFilePath = mModelsPath + std::to_string(nDmrProcIdx - 1) + "_out_dmr.rgb";
        saveRGBToFile(rkDmrData.dmrOutVirtualAddress, rkDmrData.width, rkDmrData.height, outFilePath);*/
    }
    return true;
}

bool RkCameraAlgoManager::destroyDmr() {
    LOGD("destroyDmr");
    int ret = -1;
    ret = rkxcam_deinit(mContextDmr);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() dmr %d\n", ret);
        return false;
    }
    LOGD("destroyDmr success");
    return true;
}

bool RkCameraAlgoManager::initDocEnhance() {
    LOGD("initDocEnhance");
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextDD, mModelsPath, 2);
    ret = rkxcam_set_cache_path(mContextDE, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    int order = 0;
    rkxcam_init_params initDDParams;
    initDDParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initDDParams.nExtenFlag = 0;
    initDDParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_DD;
    initDDParams.nModNumInPipe = 1;
    rkxcam_init_params initDEParams;
    initDEParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initDEParams.nExtenFlag = 0;
    initDEParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_DE;
    initDEParams.nModNumInPipe = 1;
    LOGD("rkxcam_init docEnhance");
    ret = rkxcam_init(&mContextDD, &initDDParams);
    ret = rkxcam_init(&mContextDE, &initDEParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() docEnhance %d, Please check the API parameters!\n", ret);
        return false;
    }
    LOGD("rkxcam_init docEnhance success");
    return true;
}

RkDdFrameData RkCameraAlgoManager::procDD(RkDocEnhanceData rkDocEnhanceData) {
    LOGD("procDD rkDocEnhanceData:%s", rkDocEnhanceData.toString().c_str());
    int ret = -1;
    rkxcam_proc_params procParams;
    rkxcam_imgbuf_info &srcBufInfo = procParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstBufInfo = procParams.stDstImgInfos[0];
    rkxcam_dd_cfg  *config = nullptr;

    config = (rkxcam_dd_cfg *)rkxcam_get_default_cfg(mContextDD, 0, RKXCAM_MODULE_AI_DD);
    config->bEnableDD  = 1;
    config->bDrawLines = 0;

    srcBufInfo.nColorSpace = rkDocEnhanceData.color;
    srcBufInfo.nPixFmt = rkDocEnhanceData.format;
    srcBufInfo.nPixWid = rkDocEnhanceData.width;
    srcBufInfo.nPixHgt = rkDocEnhanceData.height;
    srcBufInfo.nEleDepth = 8;
    srcBufInfo.nAlignment = 1;
    srcBufInfo.nPlaneNum = 2;
    srcBufInfo.aWidStrides[0] = rkDocEnhanceData.width;
    srcBufInfo.aWidStrides[1] = rkDocEnhanceData.width / 2;
    srcBufInfo.aHgtStrides[0] = rkDocEnhanceData.height;
    srcBufInfo.aHgtStrides[1] = rkDocEnhanceData.height / 2;
    srcBufInfo.nFdValue = rkDocEnhanceData.inFd;
    srcBufInfo.nFdIndex++;
    srcBufInfo.nBufferSize = rkDocEnhanceData.width * rkDocEnhanceData.height * 3 / 2;
    srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDocEnhanceData.inVirtualAddress);
    srcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkDocEnhanceData.inVirtualAddress) +
        rkDocEnhanceData.width * rkDocEnhanceData.height;
    if (rkDocEnhanceData.format == RKXCAM_IMG_FMT_RGB) {
        srcBufInfo.nPlaneNum = 1;
        srcBufInfo.aPlaneElems[0] = 3;
        srcBufInfo.aWidStrides[0] = rkDocEnhanceData.width * 3;
        srcBufInfo.aHgtStrides[0] = rkDocEnhanceData.height;
        srcBufInfo.nBufferSize = rkDocEnhanceData.width * rkDocEnhanceData.height * 3;
        srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDocEnhanceData.inVirtualAddress);
        srcBufInfo.aPlaneAddrs[1] = 0x0;
    }
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcBufInfo);
    memcpy(&dstBufInfo, &srcBufInfo, sizeof(rkxcam_imgbuf_info));

    dstBufInfo.nFdValue = rkDocEnhanceData.outFd;
    dstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDocEnhanceData.outVirtualAddress);
    dstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkDocEnhanceData.outVirtualAddress) +
            rkDocEnhanceData.width * rkDocEnhanceData.height;

    procParams.nSrcImgNum = 1;
    procParams.nDstImgNum = 1;
    procParams.nProcIdx = nDDProcIdx;
    nDDProcIdx++;

    procParams.bEnablePropControl = 0;
    procParams.bEnableSliderControl = 0;

    RkDdFrameData ddFrameData;
    ddFrameData.frameIndex = rkDocEnhanceData.frameIndex;
    ddFrameData.width = rkDocEnhanceData.width;
    ddFrameData.height = rkDocEnhanceData.height;
    if (rkDocEnhanceData.format == RKXCAM_IMG_FMT_NV12) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDDProcIdx - 1) + "_in_dd_nv12.yuv";
        saveNV12ToFile(rkDocEnhanceData.inVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, inFilePath);*/
        ret = rkxcam_proc(mContextDD, &procParams);
        LOGD("rkxcam_proc mContextDD ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() dd %d, Please check the API parameters!\n", ret);
            return RkDdFrameData{};
        }
        /*std::string faceFilePath = mModelsPath + std::to_string(nDDProcIdx - 1) + "_out_dd_nv12.yuv";
        saveNV12ToFile(rkDocEnhanceData.outVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, faceFilePath);*/
        convertNV12ToNV21(rkDocEnhanceData.outVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height);
    } else if (rkDocEnhanceData.format == RKXCAM_IMG_FMT_RGB) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDDProcIdx - 1) + "_in_dd.rgb";
        saveRGBToFile(rkDocEnhanceData.inVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, inFilePath);*/
        ret = rkxcam_proc(mContextDD, &procParams);
        LOGD("rkxcam_proc mContextDD ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() dd %d, Please check the API parameters!\n", ret);
            return RkDdFrameData{};
        }
        /*std::string outFilePath = mModelsPath + std::to_string(nDDProcIdx - 1) + "_out_dd.rgb";
        saveRGBToFile(rkDocEnhanceData.outVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, outFilePath);*/
    }
    ddFrameData.isDetected = config->bResultOK == 1 ? true : false;
    for (int i = 0; i < 4; i++) {
        ddFrameData.rectX[i] = config->aRectPointsX[i];
        ddFrameData.rectY[i] = config->aRectPointsY[i];
    }
    return ddFrameData;
}

bool RkCameraAlgoManager::procDE(RkDocEnhanceData rkDocEnhanceData) {
    LOGD("procDE rkDocEnhanceData:%s", rkDocEnhanceData.toString().c_str());
    int ret = -1;
    rkxcam_proc_params procParams;
    rkxcam_imgbuf_info &srcBufInfo = procParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstBufInfo = procParams.stDstImgInfos[0];
    rkxcam_de_cfg  *config = nullptr;

    config = (rkxcam_de_cfg *)rkxcam_get_default_cfg(mContextDE, 0, RKXCAM_MODULE_AI_DE);
    config->bEnableDE  = 1;
    for (int i = 0; i < 4; i++) {
        config->aRectPointsX[i] = rkDocEnhanceData.rectX[i];
        config->aRectPointsY[i] = rkDocEnhanceData.rectY[i];
        LOGE("[DE] get result points[%d]: (%d, %d)...\n", i,
                config->aRectPointsX[i], config->aRectPointsY[i]);
    }

    srcBufInfo.nColorSpace = rkDocEnhanceData.color;
    srcBufInfo.nPixFmt = rkDocEnhanceData.format;
    srcBufInfo.nPixWid = rkDocEnhanceData.width;
    srcBufInfo.nPixHgt = rkDocEnhanceData.height;
    srcBufInfo.nEleDepth = 8;
    srcBufInfo.nAlignment = 1;
    srcBufInfo.nPlaneNum = 2;
    srcBufInfo.aWidStrides[0] = rkDocEnhanceData.width;
    srcBufInfo.aWidStrides[1] = rkDocEnhanceData.width / 2;
    srcBufInfo.aHgtStrides[0] = rkDocEnhanceData.height;
    srcBufInfo.aHgtStrides[1] = rkDocEnhanceData.height / 2;
    srcBufInfo.nFdValue = rkDocEnhanceData.inFd;
    srcBufInfo.nFdIndex++;
    srcBufInfo.nBufferSize = rkDocEnhanceData.width * rkDocEnhanceData.height * 3 / 2;
    srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDocEnhanceData.inVirtualAddress);
    srcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkDocEnhanceData.inVirtualAddress) +
        rkDocEnhanceData.width * rkDocEnhanceData.height;
    if (rkDocEnhanceData.format == RKXCAM_IMG_FMT_RGB) {
        srcBufInfo.nPlaneNum = 1;
        srcBufInfo.aPlaneElems[0] = 3;
        srcBufInfo.aWidStrides[0] = rkDocEnhanceData.width * 3;
        srcBufInfo.aHgtStrides[0] = rkDocEnhanceData.height;
        srcBufInfo.nBufferSize = rkDocEnhanceData.width * rkDocEnhanceData.height * 3;
        srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDocEnhanceData.inVirtualAddress);
        srcBufInfo.aPlaneAddrs[1] = 0x0;
    }
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcBufInfo);
    memcpy(&dstBufInfo, &srcBufInfo, sizeof(rkxcam_imgbuf_info));

    dstBufInfo.nFdValue = rkDocEnhanceData.outFd;
    dstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkDocEnhanceData.outVirtualAddress);
    dstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkDocEnhanceData.outVirtualAddress) +
            rkDocEnhanceData.width * rkDocEnhanceData.height;

    procParams.nSrcImgNum = 1;
    procParams.nDstImgNum = 1;
    procParams.nProcIdx = nDDProcIdx;
    nDDProcIdx++;

    procParams.bEnablePropControl = 0;
    procParams.bEnableSliderControl = 0;

    if (rkDocEnhanceData.format == RKXCAM_IMG_FMT_NV12) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDEProcIdx - 1) + "_in_de_nv12.yuv";
        saveNV12ToFile(rkDocEnhanceData.inVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, inFilePath);*/
        ret = rkxcam_proc(mContextDE, &procParams);
        LOGD("rkxcam_proc mContextDE ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() de %d, Please check the API parameters!\n", ret);
            return false;
        }
        /*std::string faceFilePath = mModelsPath + std::to_string(nDEProcIdx - 1) + "_out_de_nv12.yuv";
        saveNV12ToFile(rkDocEnhanceData.outVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, faceFilePath);*/
        convertNV12ToNV21(rkDocEnhanceData.outVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height);
    } else if (rkDocEnhanceData.format == RKXCAM_IMG_FMT_RGB) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDEProcIdx - 1) + "_in_de.rgb";
        saveRGBToFile(rkDocEnhanceData.inVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, inFilePath);*/
        ret = rkxcam_proc(mContextDE, &procParams);
        LOGD("rkxcam_proc mContextDE ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() de %d, Please check the API parameters!\n", ret);
            return false;
        }
        /*std::string outFilePath = mModelsPath + std::to_string(nDEProcIdx - 1) + "_out_de.rgb";
        saveRGBToFile(rkDocEnhanceData.outVirtualAddress, rkDocEnhanceData.width, rkDocEnhanceData.height, outFilePath);*/
    }
    return true;
}

bool RkCameraAlgoManager::destroyDocEnhance() {
    LOGD("destroyDocEnhance");
    int ret = -1;
    ret = rkxcam_deinit(mContextDD);
    ret = rkxcam_deinit(mContextDE);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() docEnhance %d\n", ret);
        return false;
    }
    LOGD("destroyDocEnhance success");
    return true;
}

bool RkCameraAlgoManager::initSmileDet() {
    LOGD("@%s", __FUNCTION__);
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextSmld, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }

    int order = 0;
    rkxcam_init_params initSmldParams;
    initSmldParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initSmldParams.nExtenFlag = 0;
    initSmldParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_SMLD;
    initSmldParams.nModNumInPipe = 1;
    LOGD("rkxcam_init SmileDet");
    ret = rkxcam_init(&mContextSmld, &initSmldParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() SmileDet %d, Please check the API parameters!\n", ret);
        return false;
    }

    mConfigSmld = (rkxcam_smld_cfg *)rkxcam_get_default_cfg(mContextSmld, 0, RKXCAM_MODULE_AI_SMLD);
    mConfigSmld->bEnableSMLD = 1;
    rkxcam_set_default_cfg(mConfigSmld, RKXCAM_MODULE_AI_SMLD);
    mConfigSmld->bDrawLines     = 1;
    mConfigSmld->nLineThickness = 4;
    mConfigSmld->nLineColor     = 0x0000FF;

    LOGD("rkxcam_init SmileDet success");
    return true;
}

RkSmldFrameData RkCameraAlgoManager::procSmileDet(RkSmileDetData rkSmileDetData) {

    bool  debug_en = property_get_bool("persist.sys.rkxcamjni.debug", false);
    if (debug_en) {
        LOGD("%s", rkSmileDetData.toString().c_str());
    }
    int ret = -1;
    rkxcam_proc_params procSmldParams;

    rkxcam_imgbuf_info &srcBufInfo = procSmldParams.stSrcImgInfos[0];
    rkxcam_imgbuf_info &dstBufInfo = procSmldParams.stDstImgInfos[0];

    //do rotation
    android::rkcamera::RgaCropScale::Params rgain, rgaout;

    rgain.fd = rkSmileDetData.inFd;
    rgain.fmt = HAL_PIXEL_FORMAT_YCrCb_NV12;
    rgain.rotation = (360 - rkSmileDetData.devOrientation)%360;
    rgain.vir_addr = (char*)(rkSmileDetData.inVirtualAddress);
    rgain.mirror = false;
    rgain.flip = false;
    rgain.width = rkSmileDetData.width;
    rgain.height = rkSmileDetData.height;
    rgain.offset_x = 0;
    rgain.offset_y = 0;
    rgain.width_stride = rkSmileDetData.width;
    rgain.height_stride = rkSmileDetData.height;

    rgaout.fd = rkSmileDetData.outFd;
    rgaout.fmt = HAL_PIXEL_FORMAT_YCrCb_NV12;
    rgaout.vir_addr = (char*)(rkSmileDetData.outVirtualAddress);
    rgaout.mirror = false;
    if (rkSmileDetData.devOrientation == 90 || rkSmileDetData.devOrientation == 270) {
        rgaout.width = rkSmileDetData.height;
        rgaout.height = rkSmileDetData.width;
        rgaout.width_stride = rkSmileDetData.height;
        rgaout.height_stride = rkSmileDetData.width;
    } else {
        rgaout.width = rkSmileDetData.width;
        rgaout.height = rkSmileDetData.height;
        rgaout.width_stride = rkSmileDetData.width;
        rgaout.height_stride = rkSmileDetData.height;
    }
    rgaout.offset_x = 0;
    rgaout.offset_y = 0;
    if (android::rkcamera::RgaCropScale::CropScaleNV12Or21(&rgain, &rgaout)) {
        LOGW("%s: crop&scale by RGA failed...!", __FUNCTION__);
    }

    bool  dump_en = property_get_bool("persist.sys.rkxcam.dumpenable", false);
    int32_t dump_start = property_get_int32("persist.sys.rkxcam.dumpstart", 5);

    if (dump_en && (nSmldProcIdx > dump_start) && (nSmldProcIdx < dump_start + 6)) {
        char filename[128] = {};
        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_%dx%d_%d_rotate_%d_rgain_smileDet_nv12.yuv", rgain.width, rgain.height, nSmldProcIdx, rgain.rotation);
        std::string inFilePath = filename;
        LOGD("inFilePath: %s", inFilePath.c_str());
        saveNV12ToFile(rkSmileDetData.inVirtualAddress, rgain.width, rgain.height, inFilePath);

        sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_%dx%d_%d_rotate_%d_rgaout_smileDet_nv12.yuv", rgaout.width, rgaout.height, nSmldProcIdx, rgain.rotation);
        inFilePath = filename;
        LOGD("inFilePath: %s", inFilePath.c_str());
        saveNV12ToFile(rkSmileDetData.outVirtualAddress, rkSmileDetData.width, rkSmileDetData.height, inFilePath);
    }

    RkSmldFrameData smldFrameData;
    smldFrameData.frameIndex = rkSmileDetData.frameIndex;
    smldFrameData.width = rgaout.width;
    smldFrameData.height = rkSmileDetData.height;

    srcBufInfo.nColorSpace = rkSmileDetData.color;
    srcBufInfo.nPixFmt = rkSmileDetData.format;
    srcBufInfo.nPixWid = rgaout.width;
    srcBufInfo.nPixHgt = rgaout.height;
    srcBufInfo.nEleDepth = 8;
    srcBufInfo.nAlignment = 1;
    srcBufInfo.nPlaneNum = 2;
    srcBufInfo.aWidStrides[0] = rgaout.width;
    srcBufInfo.aWidStrides[1] = rgaout.width / 2;
    srcBufInfo.aHgtStrides[0] = rgaout.height;
    srcBufInfo.aHgtStrides[1] = rgaout.height / 2;
    srcBufInfo.nFdValue = rgaout.fd;
    srcBufInfo.nFdIndex++;
    srcBufInfo.nBufferSize = rgaout.width * rgaout.height * 3 / 2;
    srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkSmileDetData.outVirtualAddress);
    srcBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkSmileDetData.outVirtualAddress) +
        rgaout.width * rgaout.height;
    if (rkSmileDetData.format == RKXCAM_IMG_FMT_RGB) {
        srcBufInfo.nPlaneNum = 1;
        srcBufInfo.aPlaneElems[0] = 3;
        srcBufInfo.aWidStrides[0] = rgaout.width * 3;
        srcBufInfo.aHgtStrides[0] = rgaout.height;
        srcBufInfo.nBufferSize = rgaout.width * rgaout.height * 3;
        srcBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkSmileDetData.inVirtualAddress);
        srcBufInfo.aPlaneAddrs[1] = 0x0;
    }
    rkxcam_query(NULL, RKXCAM_QUERY_IMG_BUF_INFO, sizeof(rkxcam_imgbuf_info), &srcBufInfo);
    memcpy(&dstBufInfo, &srcBufInfo, sizeof(rkxcam_imgbuf_info));

    dstBufInfo.nFdValue = rgaout.fd;
    dstBufInfo.aPlaneAddrs[0] = static_cast<uint8_t *>(rkSmileDetData.outVirtualAddress);
    dstBufInfo.aPlaneAddrs[1] = static_cast<uint8_t *>(rkSmileDetData.outVirtualAddress) +
            rgaout.width * rgaout.height;

    procSmldParams.nSrcImgNum = 1;
    procSmldParams.nDstImgNum = 1;
    procSmldParams.nProcIdx = nSmldProcIdx;
    nSmldProcIdx++;
    procSmldParams.nRotateAngle = rkSmileDetData.devOrientation;

    procSmldParams.bEnablePropControl = 0;
    procSmldParams.bEnableSliderControl = 0;

    if (rkSmileDetData.format == RKXCAM_IMG_FMT_NV12) {
        ret = rkxcam_proc(mContextSmld, &procSmldParams);
        if (debug_en)
            LOGD("rkxcam_proc FMT_NV12 mContextSmld ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() smld %d, Please check the API parameters!\n", ret);
            return RkSmldFrameData{};
        }
        if (dump_en && (nSmldProcIdx > dump_start) && (nSmldProcIdx < dump_start + 6)) {
            char filename[128] = {};
            sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_%dx%d_%d_in_smileDet_nv12.yuv", rkSmileDetData.width, rkSmileDetData.height, nSmldProcIdx);
            std::string inFilePath = filename;
            LOGD("inFilePath: %s", inFilePath.c_str());
            saveNV12ToFile(rkSmileDetData.outVirtualAddress, rkSmileDetData.width, rkSmileDetData.height, inFilePath);

            /* sprintf(filename, "/sdcard/RKCamera/pictures/rkxcam_%dx%d_%d_out_smileDet_nv12.yuv", rkSmileDetData.width, rkSmileDetData.height, nSmldProcIdx);
            inFilePath = filename;
            LOGD("inFilePath: %s", inFilePath.c_str());
            saveNV12ToFile(rkSmileDetData.outVirtualAddress, rkSmileDetData.width, rkSmileDetData.height, inFilePath);
            */
        }
        //convertNV12ToNV21(rkSmileDetData.outVirtualAddress, rkSmileDetData.width, rkSmileDetData.height);
    } else if (rkSmileDetData.format == RKXCAM_IMG_FMT_RGB) {
        /*std::string inFilePath = mModelsPath + std::to_string(nDDProcIdx - 1) + "_in_dd.rgb";
        saveRGBToFile(rkSmileDetData.inVirtualAddress, rkSmileDetData.width, rkSmileDetData.height, inFilePath);*/
        ret = rkxcam_proc(mContextSmld, &procSmldParams);
        LOGD("rkxcam_proc FMT_RGB mContextSmld ret:%d", ret);
        if (ret != 0) {
            LOGE("Failed to call rkxcam_proc() smld %d, Please check the API parameters!\n", ret);
            return RkSmldFrameData{};
        }
        /*std::string outFilePath = mModelsPath + std::to_string(nDDProcIdx - 1) + "_out_dd.rgb";
        saveRGBToFile(rkSmileDetData.outVirtualAddress, rkSmileDetData.width, rkSmileDetData.height, outFilePath);*/
    }
    smldFrameData.isSmile = mConfigSmld->nIsSmile;

    return smldFrameData;

}

bool RkCameraAlgoManager::destroySmileDet() {
    LOGD("@%s", __FUNCTION__);
    int ret = -1;
    ret = rkxcam_deinit(mContextSmld);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() SmileDet %d\n", ret);
        return false;
    }
    mConfigSmld = nullptr;
    LOGD("@%s success", __FUNCTION__);
    return true;
}

bool RkCameraAlgoManager::initFaceDet(int width, int height) {
    LOGD("@%s", __FUNCTION__);
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextFaceDet, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() Face %d, Please check the API parameters!\n", ret);
        return false;
    }
    LOGD(" buffer widthxheight is : %dx%d", width, height);

    int order = 0;
    rkxcam_init_params initParams;
    initParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initParams.nExtenFlag = 0;
    initParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_FCDET;
    initParams.nModNumInPipe = 1;
    LOGD("rkxcam_init FaceDet");
    ret = rkxcam_init(&mContextFaceDet, &initParams);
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

    mGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mOutBuffer = AHardwareBuffer_from_GraphicBuffer(mGraphicBuffer.get());
    if (mOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mOutFd = AHardwareBuffer_getNativeHandle(mOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mOutBuffer, &outDesc);
    LOGD("native_init_face out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    LOGD("rkxcam_init FaceDet success");
    return true;
}

bool RkCameraAlgoManager::destroyFaceDet() {
    LOGD("@%s", __FUNCTION__);
    int ret = -1;
    ret = rkxcam_deinit(mContextFaceDet);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() SmileDet %d\n", ret);
        return false;
    }
    mConfigFaceDet = nullptr;
    //AHardwareBuffer_release(mFaceDetOutBuffer);
    mGraphicBuffer = nullptr;
    LOGD("@%s success", __FUNCTION__);
    return true;
}

bool RkCameraAlgoManager::initHandGst(int width, int height) {
    LOGD("@%s", __FUNCTION__);
    int ret = -1;
    ret = rkxcam_set_cache_path(mContextFaceDet, mModelsPath, 2);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_set_cache_path() HandGst %d, Please check the API parameters!\n", ret);
        return false;
    }

    int order = 0;
    rkxcam_init_params initParams;
    initParams.nInitFlag = RKXCAM_FLAG_DEFAULT;
    initParams.nExtenFlag = 0;
    initParams.aModPipeOrder[order] = RKXCAM_MODULE_AI_HDGST;
    initParams.nModNumInPipe = 1;
    LOGD("rkxcam_init HandGst");
    ret = rkxcam_init(&mContextHandGst, &initParams);
    if (ret != 0) {
        LOGE("Failed to call rkxcam_init() HandGst %d, Please check the API parameters!\n", ret);
        return false;
    }

    mConfigHandGst = (rkxcam_hdgst_cfg *)rkxcam_get_default_cfg(mContextHandGst, 0, RKXCAM_MODULE_AI_HDGST);
    mConfigHandGst->bEnableHDGST = 1;
    rkxcam_set_default_cfg(mConfigHandGst, RKXCAM_MODULE_AI_HDGST);
    mConfigHandGst->bDrawLines     = 1;
    mConfigHandGst->nLineThickness = 4;
    mConfigHandGst->nLineColor     = 0x0000FF;

    mGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mOutBuffer = AHardwareBuffer_from_GraphicBuffer(mGraphicBuffer.get());
    if (mOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mOutFd = AHardwareBuffer_getNativeHandle(mOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mOutBuffer, &outDesc);
    LOGD("native_init_HandGst out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    LOGD("rkxcam_init HandGst success");
    return true;
}

bool RkCameraAlgoManager::destroyHandGst() {
    LOGD("@%s", __FUNCTION__);
    int ret = -1;
    ret = rkxcam_deinit(mContextHandGst);
    if (ret) {
        LOGE("Failed to call rkxcam_deinit() HandGst %d\n", ret);
        return false;
    }
    mConfigHandGst = nullptr;
    mGraphicBuffer = nullptr;
    //AHardwareBuffer_release(mHandGstOutBuffer);

    LOGD("@%s success", __FUNCTION__);
    return true;
}

bool RkCameraAlgoManager::reInitBuf(int width, int height) {
    LOGD("@%s", __FUNCTION__);

    mGraphicBuffer = new android::GraphicBuffer(width, height, HAL_PIXEL_FORMAT_YCrCb_420_SP,
            GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE);
    if (mGraphicBuffer->initCheck() != android::NO_ERROR) {
        LOGE("Failed to create GraphicBuffer");
        return false;
    }
    mOutBuffer = AHardwareBuffer_from_GraphicBuffer(mGraphicBuffer.get());
    if (mOutBuffer == nullptr) {
        LOGE("Failed to convert AHardwareBuffer to Java HardwareBuffer");
        return false;
    }
    mOutFd = AHardwareBuffer_getNativeHandle(mOutBuffer)->data[0];
    AHardwareBuffer_Desc outDesc;
    AHardwareBuffer_describe(mOutBuffer, &outDesc);
    LOGD("native_init_face out buffer width is : %d, buffer height is : %d", outDesc.width, outDesc.height);
    int outResult = AHardwareBuffer_lock(mOutBuffer, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, nullptr, &mOutVirtualAddress);
    if (outResult != 0) {
        LOGE("Failed to lock hardware buffer");
        return false;
    }

    LOGD("rkxcam_init Buf success");
    return true;
}

bool RkCameraAlgoManager::destroyBuf() {
    LOGD("@%s", __FUNCTION__);
    mGraphicBuffer = nullptr;
    LOGD("@%s success", __FUNCTION__);
    return true;
}

void RkCameraAlgoManager::exit() {
    LOGD("exit");
    mModelsPath = nullptr;
    LOGD("exit success");
}

