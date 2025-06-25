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

package com.android.camera.model;

import android.hardware.HardwareBuffer;
import com.android.camera.debug.Log;
import android.graphics.Rect;

public class RkFaceData {
    private static final Log.Tag TAG = new Log.Tag("RkFaceData");
    public static final int RKXCAM_BFC_MODE_NULL = -1;
    public static final int RKXCAM_BFC_MODE_FACE_VIDEO = 0;
    public static final int RKXCAM_BFC_MODE_FACE_PICTURE = 1;
    public static final int RKXCAM_BFC_MODE_STYLE_FILTER = 2;
    public static final int RKXCAM_BFC_MODE_FACE_VIDEO_STYLE_FILTER = 3;
    public static final int RKXCAM_BFC_MODE_FACE_PICTURE_STYLE_FILTER = 4;
    public static final int RKXCAM_IMG_FMT_NV12 = 2;
    public static final int RKXCAM_IMG_FMT_RGB = 1002;
    public static final int RKXCAM_CLR_SPC_YUV_709_FULL = 3;
    public static final int RKXCAM_CLR_SPC_RGB_FULL = 7;

    private HardwareBuffer inHardwareBuffer;
    public int width;
    public int height;
    public int deviceOrientation; // 0, 90, 180, 270
    public int format;
    public int color;
    public int bfcMode;
    //face
    public int smooth;
    public int faceWhitening;
    public int faceSlim;
    public int eyeZoom;
    public int lipStick;
    public int blusher;
    //style
    public int styleMode;
    public int saturation;
    public int contrast;
    public int brightness;
    public int temperature;
    //face det
    public int faceNum;
    public Rect faceRect;

    public RkFaceData(HardwareBuffer inHardwareBuffer, int width, int height) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
    }

    public RkFaceData(HardwareBuffer inHardwareBuffer,
            int width, int height, int deviceOrientation, int smooth, int faceWhitening,
            int faceSlim, int eyeZoom, int lipStick, int blusher) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
        this.deviceOrientation = deviceOrientation;
        this.smooth = smooth;
        this.faceWhitening = faceWhitening;
        this.faceSlim = faceSlim;
        this.eyeZoom = eyeZoom;
        this.lipStick = lipStick;
        this.blusher = blusher;
    }

    public RkFaceData(HardwareBuffer inHardwareBuffer,
            int width, int height, int styleMode, int saturation,
            int contrast, int brightness, int temperature) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
        this.styleMode = styleMode;
        this.saturation = saturation;
        this.contrast = contrast;
        this.brightness = brightness;
        this.temperature = temperature;
    }

    public RkFaceData(HardwareBuffer inHardwareBuffer,
            int width, int height, int deviceOrientation, int format, int color,
            int bfcMode, int smooth, int faceWhitening, int faceSlim,
            int eyeZoom, int lipStick, int blusher, int styleMode,
            int saturation, int contrast, int brightness, int temperature) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
        this.deviceOrientation = deviceOrientation;
        this.format = format;
        this.color = color;
        this.bfcMode = bfcMode;
        this.smooth = smooth;
        this.faceWhitening = faceWhitening;
        this.faceSlim = faceSlim;
        this.eyeZoom = eyeZoom;
        this.lipStick = lipStick;
        this.blusher = blusher;
        this.styleMode = styleMode;
        this.saturation = saturation;
        this.contrast = contrast;
        this.brightness = brightness;
        this.temperature = temperature;
        calculateBfcMode();
    }

    public HardwareBuffer getInHardwareBuffer() {
        return inHardwareBuffer;
    }

    public void setInHardwareBuffer(HardwareBuffer inHardwareBuffer) {
        this.inHardwareBuffer = inHardwareBuffer;
    }

    public int getWidth() {
        return width;
    }

    public void setWidth(int width) {
        this.width = width;
    }

    public int getHeight() {
        return height;
    }

    public void setHeight(int height) {
        this.height = height;
    }

    public int getDevRotation() {
        return deviceOrientation;
    }

    public void setDevRotation(int deviceOrientation) {
        this.deviceOrientation = deviceOrientation;
    }

    public int getFormat() {
        return format;
    }

    public void setFormat(int format) {
        this.format = format;
    }

    public int getColor() {
        return color;
    }

    public void setColor(int color) {
        this.color = color;
    }

    public int getBfcMode() {
        return bfcMode;
    }

    public void setBfcMode(int bfcMode) {
        this.bfcMode = bfcMode;
    }

    public int getSmooth() {
        return smooth;
    }

    public void setSmooth(int smooth) {
        this.smooth = smooth;
    }

    public int getFaceWhitening() {
        return faceWhitening;
    }

    public void setFaceWhitening(int faceWhitening) {
        this.faceWhitening = faceWhitening;
    }

    public int getFaceSlim() {
        return faceSlim;
    }

    public void setFaceSlim(int faceSlim) {
        this.faceSlim = faceSlim;
    }

    public int getEyeZoom() {
        return eyeZoom;
    }

    public void setEyeZoom(int eyeZoom) {
        this.eyeZoom = eyeZoom;
    }

    public int getLipStick() {
        return lipStick;
    }

    public void setLipStick(int lipStick) {
        this.lipStick = lipStick;
    }

    public int getBlusher() {
        return blusher;
    }

    public void setBlusher(int blusher) {
        this.blusher = blusher;
    }

    public int getStyleMode() {
        return styleMode;
    }

    public void setStyleMode(int styleMode) {
        this.styleMode = styleMode;
    }

    public int getSaturation() {
        return saturation;
    }

    public void setSaturation(int saturation) {
        this.saturation = saturation;
    }

    public int getContrast() {
        return contrast;
    }

    public void setContrast(int contrast) {
        this.contrast = contrast;
    }

    public int getBrightness() {
        return brightness;
    }

    public void setBrightness(int brightness) {
        this.brightness = brightness;
    }

    public int getTemperature() {
        return temperature;
    }

    public void setTemperature(int temperature) {
        this.temperature = temperature;
    }

    public int getFaceNum() {
        return faceNum;
    }

    public void setFaceNum(int faceNum) {
        this.faceNum = faceNum;
    }

    public Rect getFaceRect() {
        return faceRect;
    }

    public void setFaceRect(Rect faceRect) {
        this.faceRect = faceRect;
    }

    private void calculateBfcMode()  {
        boolean beautyFaceEnabled = smooth > 0 || faceWhitening > 0 || faceSlim > 0 ||
                eyeZoom > 0 || lipStick > 0 || blusher > 0;
        boolean styleEnabled = styleMode > 0;
        if (beautyFaceEnabled && !styleEnabled) {
            bfcMode = format == RKXCAM_IMG_FMT_RGB ? RKXCAM_BFC_MODE_FACE_PICTURE : RKXCAM_BFC_MODE_FACE_VIDEO;
        } else if (!beautyFaceEnabled && styleEnabled) {
            bfcMode = RKXCAM_BFC_MODE_STYLE_FILTER;
        } else if (beautyFaceEnabled && styleEnabled) {
            bfcMode = format == RKXCAM_IMG_FMT_RGB ? RKXCAM_BFC_MODE_FACE_PICTURE_STYLE_FILTER : RKXCAM_BFC_MODE_FACE_VIDEO_STYLE_FILTER;
        } else {
            bfcMode = RKXCAM_BFC_MODE_NULL;
        }
    }
}