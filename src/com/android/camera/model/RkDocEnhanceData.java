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

public class RkDocEnhanceData {
    private static final Log.Tag TAG = new Log.Tag("RkDocEnhanceData");
    public static final int RKXCAM_IMG_FMT_NV12 = 2;
    public static final int RKXCAM_IMG_FMT_RGB = 1002;
    public static final int RKXCAM_CLR_SPC_YUV_709_FULL = 3;
    public static final int RKXCAM_CLR_SPC_RGB_FULL = 7;

    private HardwareBuffer inHardwareBuffer;
    public int frameIndex;
    public int width;
    public int height;
    public int format;
    public int color;
    public int rectX[];
    public int rectY[];

    public RkDocEnhanceData(HardwareBuffer inHardwareBuffer,
            int frameIndex, int width, int height, int format, int color) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.frameIndex = frameIndex;
        this.width = width;
        this.height = height;
        this.format = format;
        this.color = color;
    }

    public RkDocEnhanceData(HardwareBuffer inHardwareBuffer,
            int frameIndex, int width, int height, int format, int color,
            int[] rectX, int[] rectY) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.frameIndex = frameIndex;
        this.width = width;
        this.height = height;
        this.format = format;
        this.color = color;
        this.rectX = rectX;
        this.rectY = rectY;
    }

    public HardwareBuffer getInHardwareBuffer() {
        return inHardwareBuffer;
    }

    public void setInHardwareBuffer(HardwareBuffer inHardwareBuffer) {
        this.inHardwareBuffer = inHardwareBuffer;
    }

    public int getFrameIndex() {
        return frameIndex;
    }

    public void setFrameIndex(int frameIndex) {
        this.frameIndex = frameIndex;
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

    public int[] getRectX() {
        return rectX;
    }

    public void setRectx(int[] rectX) {
        this.rectX = rectX;
    }

    public int[] getRectY() {
        return rectY;
    }

    public void setRectY(int[] rectY) {
        this.rectY = rectY;
    }
}