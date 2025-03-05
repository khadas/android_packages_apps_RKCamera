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
import android.view.Surface;
import java.io.FileDescriptor;
import com.android.camera.debug.Log;
import android.graphics.Rect;

public class RkFaceData {
    private static final Log.Tag TAG = new Log.Tag("RkFaceData");

    private HardwareBuffer inHardwareBuffer;
    public int width;
    public int height;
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
            int width, int height, int smooth, int faceWhitening,
            int faceSlim, int eyeZoom, int lipStick, int blusher) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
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
            int width, int height, int bfcMode,
            int smooth, int faceWhitening, int faceSlim,
            int eyeZoom, int lipStick, int blusher,
            int styleMode, int saturation, int contrast,
            int brightness, int temperature) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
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
}