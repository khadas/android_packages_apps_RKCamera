/*
 * Copyright (C) 2025 The Android Open Source Project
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

package com.android.camera.one;

import android.hardware.camera2.CaptureRequest;
import android.widget.Switch;
import com.android.camera.debug.Log;

import com.android.camera.async.ForwardingObservable;
import com.android.camera.async.Observable;
import com.android.camera.async.Observables;
import com.google.common.base.Function;
import com.android.camera.debug.Log;
import java.util.Arrays;
import java.util.List;

/**
 * Translates from the ProMode Mode setting (stored as a string) to the
 * appropriate {@link OneCamera.PhotoCaptureParameters.ProMode} value.
 */
public class ProModeSetting extends ForwardingObservable<OneCamera.PhotoCaptureParameters.ProMode> {
    private static final Log.Tag TAG = new Log.Tag("ProModeSetting");

    private final Observable<Boolean> mEnabled;
    private final Observable<Integer> mBrightness;
    private final Observable<Integer> mContrast;
    private final Observable<Integer> mSaturation;

    private static class ProModeParamsCombiner implements 
            Function<List<?>, OneCamera.PhotoCaptureParameters.ProMode> {
        @Override
        public OneCamera.PhotoCaptureParameters.ProMode apply(List<?> inputs) {
            Boolean enabled = (Boolean) ((Observable<?>) inputs.get(0)).get();
            Integer brightness = (Integer) ((Observable<?>) inputs.get(1)).get();
            Integer contrast = (Integer) ((Observable<?>) inputs.get(2)).get();
            Integer saturation = (Integer) ((Observable<?>) inputs.get(3)).get();

            return new OneCamera.PhotoCaptureParameters.ProMode(
                    enabled, brightness, contrast, saturation);
        }
    }

    public ProModeSetting(Observable<Boolean> enabled,
                         Observable<Integer> brightness,
                         Observable<Integer> contrast,
                         Observable<Integer> saturation) {
        super(Observables.transform(Arrays.asList(enabled, brightness, contrast, saturation),
                () -> new OneCamera.PhotoCaptureParameters.ProMode(
                        enabled.get(),
                        brightness.get(),
                        contrast.get(),
                        saturation.get())));

        this.mEnabled = enabled;
        this.mBrightness = brightness;
        this.mContrast = contrast;
        this.mSaturation = saturation;
    }

    public Observable<Boolean> getEnabled() {
        return mEnabled;
    }

    public Observable<Integer> getBrightness() {
        return mBrightness;
    }

    public Observable<Integer> getContrast() {
        return mContrast;
    }

    public Observable<Integer> getSaturation() {
        return mSaturation;
    }
}
