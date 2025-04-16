/*
* Copyright (C) 2025, Rockchip Electronics Co., Ltd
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


package com.android.camera.one.v2.rkpromode;

import android.annotation.TargetApi;
import android.hardware.camera2.CaptureRequest;
import android.hardware.camera2.CaptureRequest.Key;

public final class RkProModeMetaData {

    /**
     * Vendor defined key for rkpromode control
     */
    public static final Key<Integer> CONTROL_APP_MODE =
            new Key<Integer>("com.rockchip.appmodeid", int.class);

    public static final Key<Integer> CONTROL_BRIGHTNESS_MODE =
            new Key<Integer>("com.rockchip.brightness", int.class);

    public static final Key<Integer> CONTROL_CONTRAST_MODE =
            new Key<Integer>("com.rockchip.contrast", int.class);

    public static final Key<Integer> CONTROL_SATURATION_MODE =
            new Key<Integer>("com.rockchip.saturation", int.class);
}