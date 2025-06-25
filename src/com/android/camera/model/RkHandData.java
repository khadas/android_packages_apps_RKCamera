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

public class RkHandData {
    private static final Log.Tag TAG = new Log.Tag("RkHandData");

    HardwareBuffer inHardwareBuffer;
    int width;
    int height;
    int deviceOrientation; // 0, 90, 180, 270
    public int handNum;
    public int handGsture;
    public Rect handRect = null;

    public RkHandData(HardwareBuffer inHardwareBuffer,
            int width, int height, int deviceOrientation) {
        this.inHardwareBuffer = inHardwareBuffer;
        this.width = width;
        this.height = height;
        this.deviceOrientation = deviceOrientation;
    }

    public HardwareBuffer getInHardwareBuffer() {
        return inHardwareBuffer;
    }

    public void setInHardwareBuffer(HardwareBuffer inHardwareBuffer) {
        this.inHardwareBuffer = inHardwareBuffer;
    }

    public int getWidth() {
        //Log.d(TAG, "width: " + width);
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

    public int gethandGesture() {
        return handGsture;
    }

    public void sethandGesture(int handGsture) {
        this.handGsture = handGsture;
    }

    public int getDevRotation() {
        return deviceOrientation;
    }

    public void setDevRotation(int deviceOrientation) {
        this.deviceOrientation = deviceOrientation;
    }

}