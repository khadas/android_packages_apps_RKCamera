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

public class RkStyleData {
    HardwareBuffer inHardwareBuffer;
    int width;
    int height;
    int styleMode;
    int saturation;
    int contrast;
    int brightness;
    int temperature;

    public RkStyleData(HardwareBuffer inHardwareBuffer,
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
}
