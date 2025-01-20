package com.android.camera;

import android.content.Context;
import android.content.res.AssetManager;
import android.hardware.HardwareBuffer;
import android.os.SystemProperties;
import java.io.InputStream;
import android.util.Log;

public class HumanBlur {

    static {
        System.loadLibrary("humanblur_jni");
    }

    AssetManager mAssertManager;
    public HumanBlur(Context context){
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
        Log.d("HumanBlur", "modelFile: " + modelFile);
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

    void process(HardwareBuffer hardwareBuffer,byte[] data){
        nativeProcess(hardwareBuffer,data);
    }
    native void nativeInit(byte[] model);
    native void nativeDeInit();
    native void nativeProcess(HardwareBuffer hardwareBuffer,byte[] data);

}

