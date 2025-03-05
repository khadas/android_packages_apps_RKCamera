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

    HardwareBuffer inHardwareBuffer;
    int width;
    int height;
    int smooth;
    int faceWhitening;
    int faceSlim;
    int eyeZoom;
    int lipStick;
    int blusher;
    public int faceNum;
    public Rect faceRect;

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

    public HardwareBuffer getInHardwareBuffer() {
        return inHardwareBuffer;
    }

    public void setInHardwareBuffer(HardwareBuffer inHardwareBuffer) {
        this.inHardwareBuffer = inHardwareBuffer;
    }

    public int getWidth() {
        Log.d(TAG, "width: " + width);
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

}