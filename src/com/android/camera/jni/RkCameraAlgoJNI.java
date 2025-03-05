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

package com.android.camera.jni;

import android.hardware.HardwareBuffer;
import com.android.camera.model.RkFaceData;
import com.android.camera.model.RkHandData;

public class RkCameraAlgoJNI {
    public native boolean native_init_bfc(String rkxcamModelsPath, int width, int height);

    public native HardwareBuffer native_proc_bfc(RkFaceData RkFaceData);

    public native boolean native_destroy_bfc();

    public native HardwareBuffer native_proc_face(RkFaceData RkFaceData);


    public native boolean native_init_faceDetect(String rkxcamModelsPath, int width, int height);

    public native boolean native_destroy_faceDetect();

    public native HardwareBuffer native_proc_faceDetect(RkFaceData RkFaceData);

    public native boolean native_init_handGesture(String rkxcamModelsPath, int width, int height);
    public native HardwareBuffer native_proc_handGesture(RkHandData RkHandData);
    public native boolean native_destroy_handGesture();

    public RkCameraAlgoJNI() {
        getClassLoader();
        System.loadLibrary("rkcamalgo");
    }

    public static ClassLoader getClassLoader() {
        return RkCameraAlgoJNI.class.getClassLoader();
    }
}
