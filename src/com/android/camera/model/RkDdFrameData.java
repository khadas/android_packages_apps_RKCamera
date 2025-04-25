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

import java.util.Arrays;

public class RkDdFrameData {
    int frameIndex;
    int width;
    int height;
    boolean isDetected;
    int rectX[];
    int rectY[];

    public RkDdFrameData(int frameIndex, int width, int height, boolean isDetected, int[] rectX, int[] rectY) {
        this.frameIndex = frameIndex;
        this.width = width;
        this.height = height;
        this.isDetected = isDetected;
        this.rectX = rectX;
        this.rectY = rectY;
    }

    public int getFrameIndex() {
        return frameIndex;
    }

    public int getWidth() {
        return width;
    }

    public int getHeight() {
        return height;
    }

    public boolean isDetected() {
        return isDetected;
    }

    public int[] getRectX() {
        return rectX;
    }

    public int[] getRectY() {
        return rectY;
    }

    @Override
    public String toString() {
        return "RkDdFrameData{" +
                "frameIndex=" + frameIndex +
                ", width=" + width +
                ", height=" + height +
                ", isDetected=" + isDetected +
                ", rectX=" + Arrays.toString(rectX) +
                ", rectY=" + Arrays.toString(rectY) +
                '}';
    }
}
