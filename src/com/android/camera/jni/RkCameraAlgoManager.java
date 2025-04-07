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
import android.os.Handler;
import android.os.HandlerThread;
import com.android.camera.debug.Log;
import com.android.camera.model.RkDmrData;
import com.android.camera.model.RkFaceData;
import com.android.camera.model.RkHandData;
import java.util.concurrent.CompletableFuture;

public class RkCameraAlgoManager {
    private static final Log.Tag TAG = new Log.Tag("RkCameraAlgoManager");
    private HandlerThread mHandlerThread;
    private Handler mHandler;
    private long mNativeHandle;
    private boolean mIsBfcInitDone = false;
    private boolean mIsDmrInitDone = false;

    public RkCameraAlgoManager() {
        getClassLoader();
        System.loadLibrary("rkcamalgo");
        mHandlerThread = new HandlerThread("RkCameraAlgoThread");
        mHandlerThread.start();
        mHandler = new Handler(mHandlerThread.getLooper());
    }

    public static ClassLoader getClassLoader() {
        return RkCameraAlgoManager.class.getClassLoader();
    }

    public void init(String rkxcamModelsPath, OnInitListener listener) {
        mHandler.post(() -> {
            mNativeHandle = native_init(rkxcamModelsPath);
            if (listener != null) {
                listener.onInitComplete(mNativeHandle);
            }
        });
    }

    public void initBfc(OnInitBfcListener listener) {
        if (mIsBfcInitDone) {
            return;
        }
        mHandler.post(() -> {
            while(!mIsBfcInitDone) {
                boolean result = native_init_bfc(mNativeHandle);
                if (result) {
                    mIsBfcInitDone = true;
                    if (listener != null) {
                        listener.onInitBfcComplete(result);
                    }
                    break;
                }
            }
        });
    }

    public CompletableFuture<HardwareBuffer> procBfc(RkFaceData rkFaceData) {
        CompletableFuture<HardwareBuffer> future = new CompletableFuture<>();
        mHandler.post(() -> {
            try {
                HardwareBuffer buffer = native_proc_bfc(mNativeHandle, rkFaceData);
                future.complete(buffer);
            } catch (Exception e) {
                future.completeExceptionally(e);
            }
        });
        return future;
    }

    public void destroyBfc(OnDestroyBfcListener listener) {
        mHandler.post(() -> {
            boolean result = native_destroy_bfc(mNativeHandle);
            if (listener != null) {
                listener.onDestroyBfcComplete(result);
            }
        });
    }

    public void initDmr(OnInitDmrListener listener) {
        if (mIsDmrInitDone) {
            return;
        }
        mHandler.post(() -> {
            while(!mIsDmrInitDone) {
                boolean result = native_init_dmr(mNativeHandle);
                if (result) {
                    mIsDmrInitDone = true;
                    if (listener != null) {
                        listener.onInitDmrComplete(result);
                    }
                    break;
                }
            }
        });
    }

    public CompletableFuture<HardwareBuffer> procDmr(RkDmrData rkDmrData) {
        CompletableFuture<HardwareBuffer> future = new CompletableFuture<>();
        mHandler.post(() -> {
            try {
                HardwareBuffer buffer = native_proc_dmr(mNativeHandle, rkDmrData);
                future.complete(buffer);
            } catch (Exception e) {
                future.completeExceptionally(e);
            }
        });
        return future;
    }

    public void destroyDmr(OnDestroyDmrListener listener) {
        mHandler.post(() -> {
            boolean result = native_destroy_dmr(mNativeHandle);
            if (listener != null) {
                listener.onDestroyDmrComplete(result);
            }
        });
    }

    public void exit(OnExitListener listener) {
        mHandler.post(() -> {
            boolean result = native_exit(mNativeHandle);
            if (listener != null) {
                listener.onExitComplete(result);
            }
            mHandlerThread.quitSafely();
        });
    }

    public interface OnInitListener {
        void onInitComplete(long nativeHandle);
    }

    public interface OnInitBfcListener {
        void onInitBfcComplete(boolean result);
    }

    public interface OnProcBfcListener {
        void onProcBfcComplete(HardwareBuffer buffer);
    }

    public interface OnDestroyBfcListener {
        void onDestroyBfcComplete(boolean result);
    }

    public interface OnInitDmrListener {
        void onInitDmrComplete(boolean result);
    }

    public interface OnProcDmrListener {
        void onProcDmrComplete(HardwareBuffer buffer);
    }

    public interface OnDestroyDmrListener {
        void onDestroyDmrComplete(boolean result);
    }

    public interface OnExitListener {
        void onExitComplete(boolean result);
    }

    public native long native_init(String rkxcamModelsPath);

    public native boolean native_init_bfc(long nativeHandle);

    public native HardwareBuffer native_proc_bfc(long nativeHandle, RkFaceData RkFaceData);

    public native boolean native_destroy_bfc(long nativeHandle);

    public native boolean native_init_faceDetect(String rkxcamModelsPath, int width, int height);

    public native HardwareBuffer native_proc_faceDetect(RkFaceData RkFaceData);

    public native boolean native_destroy_faceDetect();

    public native boolean native_init_handGesture(String rkxcamModelsPath, int width, int height);

    public native HardwareBuffer native_proc_handGesture(RkHandData RkHandData);

    public native boolean native_destroy_handGesture();

    public native boolean native_init_dmr(long nativeHandle);

    public native HardwareBuffer native_proc_dmr(long nativeHandle, RkDmrData rkDmrData);

    public native boolean native_destroy_dmr(long nativeHandle);

    public native boolean native_exit(long nativeHandle);
}
