/*
 * Copyright (C) 2014 The Android Open Source Project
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

package com.android.camera.one.v2.photo;

import com.google.common.base.Supplier;

import android.annotation.TargetApi;
import android.os.Build;

import com.android.camera.debug.Log;
import com.android.camera.one.OneCamera;
import com.android.camera.one.OneCameraCharacteristics;
import com.android.camera.util.CameraUtil;
import com.android.camera.settings.Keys;
import com.android.camera.settings.SettingsManager;

/**
 * Default implementation of ImageRotationCalculator which takes the camera's
 * sensor rotation and front/back-facing property to calculate image rotations.
 */
@TargetApi(Build.VERSION_CODES.LOLLIPOP)
public class ImageQuality {

    private Log.Tag TAG = new Log.Tag("ImageQuality");
    private SettingsManager mSettingsManager;

    /**
     * Create a calculator with the given hardware properties of the camera.
     *
     * @param sensorOrientationDegrees the orientation of the sensor, in
     *            degrees.
     * @param frontFacing whether the camera is front-facing.
     */
    public ImageQuality(SettingsManager settingsManager) {
        mSettingsManager = settingsManager;
    }

    /**
     * Create a calculator based on Camera characteristics.
     */
    public Byte getQuality() {
        String quality =
                mSettingsManager.getString(SettingsManager.SCOPE_GLOBAL,
                        Keys.KEY_CAPTURE_QUALITY);
        Log.d(TAG, "capture quality:" + quality);
        byte defaultQuality = 85;
        switch (quality) {
            case "large":
                defaultQuality = 100;
                break;
            case "medium":
                defaultQuality = 90;
                break;
            case "small":
                defaultQuality = 30;
                break;
        }
        return defaultQuality;
    }

    public Supplier<Byte> getSupplier() {
        return new Supplier<Byte>() {
            @Override
            public Byte get() {
                return getQuality();
            }
        };
    }
}
