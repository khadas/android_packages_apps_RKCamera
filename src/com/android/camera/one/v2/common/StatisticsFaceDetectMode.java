/*
 * Copyright (C) 2015 The Android Open Source Project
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

import android.hardware.camera2.CameraMetadata;

//import com.android.camera.one.OneCameraCharacteristics.FaceDetectMode;
import com.android.camera.one.OneCamera;
import com.google.common.base.Supplier;
import com.android.camera.debug.Log;

/**
 * Supply the face detection mode based on the OneCamera face detect
 * mode.
 */
public class StatisticsFaceDetectMode implements Supplier<Integer> {
    //private final Supplier<FaceDetectMode> mFaceDetectMode;
    private final Supplier<OneCamera.PhotoCaptureParameters.FaceDetectMode> mFaceDetectMode;

    private static final Log.Tag TAG = new Log.Tag("StatisticsFaceDetectMode");

    public StatisticsFaceDetectMode(Supplier<OneCamera.PhotoCaptureParameters.FaceDetectMode> faceDetectMode) {
        mFaceDetectMode = faceDetectMode;
    }

    @Override
    public Integer get() {
        Log.d(TAG, "mFaceDetectMode.get():" + mFaceDetectMode.get());
        switch (mFaceDetectMode.get()) {
            case FULL:
                return CameraMetadata.STATISTICS_FACE_DETECT_MODE_FULL;
            case SIMPLE:
                return CameraMetadata.STATISTICS_FACE_DETECT_MODE_SIMPLE;
            case NONE:
                return CameraMetadata.STATISTICS_FACE_DETECT_MODE_OFF;
            default:
                return CameraMetadata.STATISTICS_FACE_DETECT_MODE_OFF;
        }
    }

}
