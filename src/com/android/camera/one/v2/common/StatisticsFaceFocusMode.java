/*
 * Copyright (c) 2025, Rockchip Electronics Co., Ltd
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

package com.android.camera.one.v2.common;

import android.hardware.camera2.CaptureRequest;

import com.android.camera.one.OneCamera;
import com.google.common.base.Supplier;
import com.android.camera.debug.Log;

/**
 * Supply the face Focus mode based on the button state
 */
public class StatisticsFaceFocusMode implements Supplier<Boolean> {
    private final Supplier<OneCamera.PhotoCaptureParameters.FaceFocusMode> mFaceFocusMode;
    private static final Log.Tag TAG = new Log.Tag("FaceFocusMode");

    private static final boolean FACE_FOCUS_MODE_OFF = false;
    private static final boolean FACE_FOCUS_MODE_ON = true;

    public StatisticsFaceFocusMode(
          Supplier<OneCamera.PhotoCaptureParameters.FaceFocusMode> faceFocusMode) {
        mFaceFocusMode = faceFocusMode;
    }

    @Override
    public Boolean get() {
        Log.d(TAG, "mFaceFocusMode.get():" + mFaceFocusMode.get());
        switch (mFaceFocusMode.get()) {
            case ON:
                return FACE_FOCUS_MODE_ON;
            case OFF:
                return FACE_FOCUS_MODE_OFF;
            default:
                return FACE_FOCUS_MODE_OFF;
        }
    }
}
