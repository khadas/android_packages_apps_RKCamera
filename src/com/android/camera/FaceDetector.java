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
import android.util.Log;
import android.hardware.HardwareBuffer;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import android.os.SystemProperties;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.FileInputStream;
import android.content.res.AssetManager;

public class FaceDetector {

    static {
        System.loadLibrary("facedetector_jni");
    }
    private static final String TAG = "FaceDetector";
    private Context mContext;
    private ExecutorService executorService;
    private int frameCount = 0;
    private AssetManager mAssertManager;
    private String modelFilePath;

    public FaceDetector(Context context) {
        this.mContext = context;
        this.executorService = Executors.newSingleThreadExecutor();
        this.mAssertManager = context.getAssets();
        this.modelFilePath = getModelFilePath();
        Log.d("FaceDetector", "modelFilePath: " + modelFilePath);
    }
    private String getModelFilePath() {
        String boardPlatform = SystemProperties.get("ro.board.platform", "");
        if ("rk3576".equals(boardPlatform)) {
            String modelFileName = "face_detection_v2_horizontal.data";
            File outputDir = new File(mContext.getFilesDir(), "models");
            if (!outputDir.exists()) {
                outputDir.mkdirs();
            }
            File modelFile = new File(outputDir, modelFileName);
            // 如果文件不存在，从assets复制到内部存储
            if (!modelFile.exists()) {
                try {
                    InputStream is = mContext.getAssets().open("models/face_detection_v2_horizontal_rk3576.data");
                    FileOutputStream fos = new FileOutputStream(modelFile);
                    byte[] buffer = new byte[8192];
                    int read;
                    while ((read = is.read(buffer)) != -1) {
                        fos.write(buffer, 0, read);
                    }
                    is.close();
                    fos.flush();
                    fos.close();
                } catch (IOException e) {
                    Log.e(TAG, "Failed to copy model file: " + e.getMessage());
                    return "";
                }
            }
            return outputDir.getAbsolutePath();
        }else if("rk3588".equals(boardPlatform)){
            String modelFileName = "face_detection_v2_horizontal.data";
            File outputDir = new File(mContext.getFilesDir(), "models");
            if (!outputDir.exists()) {
                outputDir.mkdirs();
            }
            File modelFile = new File(outputDir, modelFileName);
            // 如果文件不存在，从assets复制到内部存储
            if (!modelFile.exists()) {
                try {
                    InputStream is = mContext.getAssets().open("models/face_detection_v2_horizontal_rk3588.data");
                    FileOutputStream fos = new FileOutputStream(modelFile);
                    byte[] buffer = new byte[8192];
                    int read;
                    while ((read = is.read(buffer)) != -1) {
                        fos.write(buffer, 0, read);
                    }
                    is.close();
                    fos.flush();
                    fos.close();
                } catch (IOException e) {
                    Log.e(TAG, "Failed to copy model file: " + e.getMessage());
                    return "";
                }
            }
            return outputDir.getAbsolutePath();
        }
        return "";
    }
    public void init() {
        Log.d("FaceDetector", "Initializing face detector " + modelFilePath);
        if (executorService.isShutdown() || executorService.isTerminated()) {
            executorService = Executors.newSingleThreadExecutor();
        }
        nativeInit(modelFilePath);
    }

    public void deinit() {
        Log.d("FaceDetector", "Deinitializing face detector");
        nativeDeInit();
        executorService.shutdown();
        frameCount = 0;
    }

    public void detectFaces(HardwareBuffer inHardwareBuffer) {
        //Log.d("FaceDetector", "Detecting faces asynchronously " + frameCount);
        if (executorService.isShutdown() || executorService.isTerminated()) {
            executorService = Executors.newSingleThreadExecutor();
        }
        if(frameCount % 6 == 0 || frameCount == 0){
            //Log.d("FaceDetector", "Detecting faces frame " + frameCount);
            executorService.submit(() -> {
                int faceCount = nativeDetectFaces(inHardwareBuffer);
                //Log.d("FaceDetector", "faceCount: " + faceCount);
                if(faceCount >= 0){
                    SystemProperties.set("persist.sys.camera.humanblur.facenum", String.valueOf(faceCount));
                }
            });
        }
        frameCount++;
    }

    private native void nativeInit(String modelFilePath);
    private native void nativeDeInit();
    private native int nativeDetectFaces(HardwareBuffer inHardwareBuffer);
}
