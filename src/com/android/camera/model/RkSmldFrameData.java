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

public class RkSmldFrameData {
    int frameIndex;
    int width;
    int height;
    boolean isSmile;

    public RkSmldFrameData(int frameIndex, int width, int height, boolean isSmile) {
        this.frameIndex = frameIndex;
        this.width = width;
        this.height = height;
        this.isSmile = isSmile;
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

    public boolean isSmile() {
        return isSmile;
    }

    @Override
    public String toString() {
        return "RkSmldFrameData{" +
                "frameIndex=" + frameIndex +
                ", width=" + width +
                ", height=" + height +
                ", isSmile=" + isSmile +
                '}';
    }
}
