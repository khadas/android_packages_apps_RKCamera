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
    faceAttr.nFaceWhitening = rkBfcData.faceSlim;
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

void RkCameraAlgoManager::exit() {
    LOGD("exit");
    mModelsPath = nullptr;
    LOGD("exit success");
}

