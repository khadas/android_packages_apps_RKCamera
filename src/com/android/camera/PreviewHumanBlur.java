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

package com.android.camera;

import android.content.Context;
import android.content.res.AssetManager;
import android.hardware.HardwareBuffer;
import android.os.SystemProperties;
import java.io.InputStream;
import android.util.Log;

public class PreviewHumanBlur {

    static {
        System.loadLibrary("humanblur_jni");
    }

    AssetManager mAssertManager;
    public PreviewHumanBlur(Context context){
        mAssertManager = context.getAssets();
    }
    void init(){
        // Get the system property for the SOC model
        String socModel = SystemProperties.get("ro.board.platform");

        // Determine the model file based on the SOC model
        String modelFile;
        if ("rk3576".equals(socModel)) {
            modelFile = "MattingV2-rk3576-320x256.rknn";
        } else if ("rk3588".equals(socModel)) {
            modelFile = "MattingV2-rk3588_320x256.rknn";
        } else {
            // Default or error handling if the model is not recognized
            modelFile = "default_model.rknn"; // Replace with an appropriate default or error handling
        }
        Log.d("PreviewHumanBlur", "modelFile: " + modelFile);
        try {
            InputStream open = mAssertManager.open(modelFile);
            byte[] bytes = open.readAllBytes();
            nativeInit(bytes);

        }catch (Exception e){
            e.printStackTrace();
        }
    }
    void deinit(){
        nativeDeInit();
    }

    HardwareBuffer processPreview(HardwareBuffer hardwareBuffer) {
        return nativeProcessPreview(hardwareBuffer);
    }
    native void nativeInit(byte[] model);
    native void nativeDeInit();
    native HardwareBuffer nativeProcessPreview(HardwareBuffer hardwareBuffer);

}

