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
#include "android/log.h"
#include "rkxcam_api.h"

#include <assert.h>
#include <dirent.h>
#include <memory.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <termios.h>
#include <unistd.h>
#include <android/hardware_buffer.h>
#include <android/hardware_buffer_jni.h>
#include <private/android/AHardwareBufferHelpers.h>
#include <vndk/hardware_buffer.h>
#include <ui/GraphicBuffer.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <vndk/window.h>
#include <fstream>
#include <iostream>

using namespace std;
using namespace android;

static const char *TAG = "RkCameraAlgo";

#define LOGD(fmt, args...) __android_log_print(ANDROID_LOG_DEBUG, TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
#define LOGI(fmt, args...) __android_log_print(ANDROID_LOG_INFO,  TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
#define LOGW(fmt, args...) __android_log_print(ANDROID_LOG_WARN,  TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
#define LOGE(fmt, args...) __android_log_print(ANDROID_LOG_ERROR, TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)

class RkBfcData {
    public:
        void* bfcInVirtualAddress;
        int bfcInFd;
        void* bfcOutVirtualAddress;
        int bfcOutFd;
        int width;
        int height;
        int deviceOrientation;
        rkxcam_img_fmt format;
        rkxcam_clr_spc color;
        rkxcam_bfc_mode bfcMode;

        // Face parameters
        int smooth;
        int faceWhitening;
        int faceSlim;
        int eyeZoom;
        int lipStick;
        int blusher;

        // Style parameters
        rkxcam_bfc_style styleMode;
        int saturation;
        int contrast;
        int brightness;
        int temperature;

        // Constructor to initialize all members
        RkBfcData(void* bfcInVirtualAddress = nullptr, int bfcInFd = 0,
                void* bfcOutVirtualAddress = nullptr, int bfcOutFd = 0,
                int width = 0, int height = 0, int deviceOrientation = 0, rkxcam_img_fmt format = RKXCAM_IMG_FMT_NV12,
                rkxcam_clr_spc color = RKXCAM_CLR_SPC_YUV_709_FULL, rkxcam_bfc_mode bfcMode = RKXCAM_BFC_MODE_FACE_VIDEO,
                int smooth = 0, int faceWhitening = 0, int faceSlim = 0, int eyeZoom = 0,
                int lipStick = 0, int blusher = 0, rkxcam_bfc_style styleMode = RKXCAM_BFC_STYLE_USERDEFINED, int saturation = 0,
                int contrast = 0, int brightness = 0, int temperature = 0)
            : bfcInVirtualAddress(bfcInVirtualAddress), bfcInFd(bfcInFd),
                    bfcOutVirtualAddress(bfcOutVirtualAddress), bfcOutFd(bfcOutFd),
                    width(width), height(height), deviceOrientation(deviceOrientation), format(format), color(color), bfcMode(bfcMode),
                    smooth(smooth), faceWhitening(faceWhitening), faceSlim(faceSlim), eyeZoom(eyeZoom),
                    lipStick(lipStick), blusher(blusher), styleMode(styleMode), saturation(saturation),
                    contrast(contrast), brightness(brightness), temperature(temperature) {}

        std::string toString() const {
            std::ostringstream oss;
            oss << "RkBfcData {\n"
                << "  bfcInVirtualAddress: " << bfcInVirtualAddress << ",\n"
                << "  bfcInFd: " << bfcInFd << ",\n"
                << "  bfcOutVirtualAddress: " << bfcOutVirtualAddress << ",\n"
                << "  bfcOutFd: " << bfcOutFd << ",\n"
                << "  width: " << width << ",\n"
                << "  height: " << height << ",\n"
                << "  deviceOrientation: " << deviceOrientation << ",\n"
                << "  format: " << format << ",\n"
                << "  color: " << color << ",\n"
                << "  bfcMode: " << bfcMode << ",\n"
                << "  smooth: " << smooth << ",\n"
                << "  faceWhitening: " << faceWhitening << ",\n"
                << "  faceSlim: " << faceSlim << ",\n"
                << "  eyeZoom: " << eyeZoom << ",\n"
                << "  lipStick: " << lipStick << ",\n"
                << "  blusher: " << blusher << ",\n"
                << "  styleMode: " << styleMode << ",\n"
                << "  saturation: " << saturation << ",\n"
                << "  contrast: " << contrast << ",\n"
                << "  brightness: " << brightness << ",\n"
                << "  temperature: " << temperature << "\n"
                << "}";
            return oss.str();
        }
};

class RkDmrData {
    public:
        void* dmrInVirtualAddress;
        int dmrInFd;
        void* dmrOutVirtualAddress;
        int dmrOutFd;
        int width;
        int height;
        rkxcam_img_fmt format;
        rkxcam_clr_spc color;

        // Constructor to initialize all members
        RkDmrData(void* dmrInVirtualAddress = nullptr, int dmrInFd = 0,
                void* dmrOutVirtualAddress = nullptr, int dmrOutFd = 0,
                int width = 0, int height = 0, rkxcam_img_fmt format = RKXCAM_IMG_FMT_NV12,
                rkxcam_clr_spc color = RKXCAM_CLR_SPC_YUV_709_FULL)
            : dmrInVirtualAddress(dmrInVirtualAddress), dmrInFd(dmrInFd),
                    dmrOutVirtualAddress(dmrOutVirtualAddress), dmrOutFd(dmrOutFd),
                    width(width), height(height), format(format), color(color) {}

        std::string toString() const {
            std::ostringstream oss;
            oss << "RkDmrData {\n"
                << "  dmrInVirtualAddress: " << dmrInVirtualAddress << ",\n"
                << "  dmrInFd: " << dmrInFd << ",\n"
                << "  dmrOutVirtualAddress: " << dmrOutVirtualAddress << ",\n"
                << "  dmrOutFd: " << dmrOutFd << ",\n"
                << "  width: " << width << ",\n"
                << "  height: " << height << ",\n"
                << "  format: " << format << ",\n"
                << "  color: " << color << ",\n"
                << "}";
            return oss.str();
        }
};

class RkDocEnhanceData {
    public:
        void* inVirtualAddress;
        int inFd;
        void* outVirtualAddress;
        int outFd;
        int frameIndex;
        int width;
        int height;
        int rectX[4];
        int rectY[4];
        rkxcam_img_fmt format;
        rkxcam_clr_spc color;

        RkDocEnhanceData(void* inVirtualAddress = nullptr, int inFd = 0,
            void* outVirtualAddress = nullptr, int outFd = 0,
            int frameIndex = 0, int width = 0, int height = 0,
            rkxcam_img_fmt format = RKXCAM_IMG_FMT_NV12,
            rkxcam_clr_spc color = RKXCAM_CLR_SPC_YUV_709_FULL)
        : inVirtualAddress(inVirtualAddress), inFd(inFd),
                outVirtualAddress(outVirtualAddress), outFd(outFd),
                frameIndex(frameIndex), width(width), height(height),
                format(format), color(color) {}

        RkDocEnhanceData(void* inVirtualAddress = nullptr, int inFd = 0,
                void* outVirtualAddress = nullptr, int outFd = 0,
                int frameIndex = 0, int width = 0, int height = 0,
                const int* inRectX  = nullptr, const int* inRectY = nullptr,
                rkxcam_img_fmt format = RKXCAM_IMG_FMT_NV12,
                rkxcam_clr_spc color = RKXCAM_CLR_SPC_YUV_709_FULL)
            : inVirtualAddress(inVirtualAddress), inFd(inFd),
                    outVirtualAddress(outVirtualAddress), outFd(outFd),
                    frameIndex(frameIndex), width(width), height(height),
                    format(format), color(color) {
                const int defaultRect[4] = {0, 0, 0, 0};
                const int* srcX = inRectX ? inRectX : defaultRect;
                const int* srcY = inRectY ? inRectY : defaultRect;
                std::copy(srcX, srcX + 4, rectX);
                std::copy(srcY, srcY + 4, rectY);
            }

        std::string toString() const {
            std::ostringstream oss;
            oss << "RkDocEnhanceData {\n"
                << "  inVirtualAddress: " << inVirtualAddress << ",\n"
                << "  inFd: " << inFd << ",\n"
                << "  outVirtualAddress: " << outVirtualAddress << ",\n"
                << "  outFd: " << outFd << ",\n"
                << "  frameIndex: " << frameIndex << ",\n"
                << "  width: " << width << ",\n"
                << "  height: " << height << ",\n"
                << "  rectX: [" << rectX[0] << ", " << rectX[1] << ", " << rectX[2] << ", " << rectX[3] << "],\n"
                << "  rectY: [" << rectY[0] << ", " << rectY[1] << ", " << rectY[2] << ", " << rectY[3] << "],\n"
                << "  format: " << format << ",\n"
                << "  color: " << color << ",\n"
                << "}";
            return oss.str();
        }
};

class RkSmileDetData {
    public:
        void* inVirtualAddress;
        int inFd;
        void* outVirtualAddress;
        int outFd;
        int frameIndex;
        int width;
        int height;
        int rectX[4];
        int rectY[4];
        rkxcam_img_fmt format;
        rkxcam_clr_spc color;
        int devOrientation;

        RkSmileDetData(void* inVirtualAddress = nullptr, int inFd = 0,
            void* outVirtualAddress = nullptr, int outFd = 0,
            int frameIndex = 0, int width = 0, int height = 0,
            rkxcam_img_fmt format = RKXCAM_IMG_FMT_NV12,
            rkxcam_clr_spc color = RKXCAM_CLR_SPC_YUV_709_FULL,
            int devOrientation = 0)
        : inVirtualAddress(inVirtualAddress), inFd(inFd),
                outVirtualAddress(outVirtualAddress), outFd(outFd),
                frameIndex(frameIndex), width(width), height(height),
                format(format), color(color), devOrientation(devOrientation) {}

        RkSmileDetData(void* inVirtualAddress = nullptr, int inFd = 0,
                void* outVirtualAddress = nullptr, int outFd = 0,
                int frameIndex = 0, int width = 0, int height = 0,
                const int* inRectX  = nullptr, const int* inRectY = nullptr,
                rkxcam_img_fmt format = RKXCAM_IMG_FMT_NV12,
                rkxcam_clr_spc color = RKXCAM_CLR_SPC_YUV_709_FULL)
            : inVirtualAddress(inVirtualAddress), inFd(inFd),
                    outVirtualAddress(outVirtualAddress), outFd(outFd),
                    frameIndex(frameIndex), width(width), height(height),
                    format(format), color(color) {
                const int defaultRect[4] = {0, 0, 0, 0};
                const int* srcX = inRectX ? inRectX : defaultRect;
                const int* srcY = inRectY ? inRectY : defaultRect;
                std::copy(srcX, srcX + 4, rectX);
                std::copy(srcY, srcY + 4, rectY);
            }

        std::string toString() const {
            std::ostringstream oss;
            oss << "RkSmileDetData {\n"
                << "  inVirtualAddress: " << inVirtualAddress << ",\n"
                << "  inFd: " << inFd << ",\n"
                << "  outVirtualAddress: " << outVirtualAddress << ",\n"
                << "  outFd: " << outFd << ",\n"
                << "  frameIndex: " << frameIndex << ",\n"
                << "  width: " << width << ",\n"
                << "  height: " << height << ",\n"
                << "  rectX: [" << rectX[0] << ", " << rectX[1] << ", " << rectX[2] << ", " << rectX[3] << "],\n"
                << "  rectY: [" << rectY[0] << ", " << rectY[1] << ", " << rectY[2] << ", " << rectY[3] << "],\n"
                << "  format: " << format << ",\n"
                << "  color: " << color << ",\n"
                << "  devOrientation: " << devOrientation << ",\n"
                << "}";
            return oss.str();
        }
};

typedef struct {
    int frameIndex;
    bool isDetected;
    int width;
    int height;
    int rectX[4];
    int rectY[4];
} RkDdFrameData;

typedef struct {
    int frameIndex;
    int width;
    int height;
    bool isSmile;
} RkSmldFrameData;

class RkCameraAlgoManager {
    public:
        RkCameraAlgoManager(const char* modelsPath);
        ~RkCameraAlgoManager();
        bool initBfc();
        bool procBfc(RkBfcData rkBfcData);
        bool destroyBfc();
        bool initDmr();
        bool procDmr(RkDmrData rkDmrData);
        bool destroyDmr();
        bool initDocEnhance();
        RkDdFrameData procDD(RkDocEnhanceData rkDocEnhanceData);
        bool procDE(RkDocEnhanceData rkDocEnhanceData);
        bool destroyDocEnhance();
        bool initSmileDet();
        RkSmldFrameData procSmileDet(RkSmileDetData rkSmileDetData);
        bool destroySmileDet();
        bool initFaceDet(int width, int height);
        bool destroyFaceDet();
        bool initHandGst(int width, int height);
        bool destroyHandGst();
        bool reInitBuf(int width, int height);
        bool destroyBuf();

        void saveNV12ToFile(void* outAddress, int width, int height, const std::string& filePath);
        void saveRGBToFile(void* outAddress, int width, int height, const std::string& filePath);
        void convertNV12ToNV21(void* outVirtualAddress, int width, int height);
    public:
        /* AI Face Detect variables */
        android::sp<android::GraphicBuffer> mGraphicBuffer;
        AHardwareBuffer* mOutBuffer;
        void* mOutVirtualAddress;
        int mOutFd;
        int nProcIdx = 0;
        rkxcam_context mContextFaceDet = 0;
        rkxcam_fcdet_cfg *mConfigFaceDet = nullptr;

        /* AI Hand Gesture variables */
        android::sp<android::GraphicBuffer> mHandGstGraphicBuffer;
        AHardwareBuffer* mHandGstOutBuffer;
        void* mHandGstOutVirtualAddress;
        int mHandGstOutFd;
        int nHandGstProcIdx = 0;
        rkxcam_context mContextHandGst = 0;
        rkxcam_hdgst_cfg *mConfigHandGst = nullptr;

    private:
        const char* mModelsPath = nullptr;
        rkxcam_context mContextBfcPreview = 0;
        rkxcam_context mContextBfcPicture = 0;
        rkxcam_context mContextDmr = 0;
        rkxcam_context mContextDD = 0;
        rkxcam_context mContextDE = 0;
        rkxcam_context mContextSmld = 0;

        int nBfcPreviewProcIdx = 0;
        int nBfcPictureProcIdx = 0;
        int nDmrProcIdx = 0;
        int nDDProcIdx = 0;
        int nDEProcIdx = 0;
        int nSmldProcIdx = 0;
        int nSmld = 0;
        rkxcam_smld_cfg *mConfigSmld = nullptr;

        void exit();
};
