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
import com.android.camera.model.RkDdFrameData;
import com.android.camera.model.RkDmrData;
import com.android.camera.model.RkDocEnhanceData;
import com.android.camera.model.RkFaceData;
import com.android.camera.model.RkHandData;
import com.android.camera.model.RkSmileDetData;
import com.android.camera.model.RkSmldFrameData;
import java.util.concurrent.CompletableFuture;

public class RkCameraAlgoManager {
    private static final Log.Tag TAG = new Log.Tag("RkCameraAlgoManager");
    private HandlerThread mHandlerThread;
    private Handler mHandler;
    private long mNativeHandle;
    private boolean mIsBfcInitDone = false;
    private boolean mIsDmrInitDone = false;
    private boolean mIsDocEnhanceInitDone = false;
    private boolean mIsSmileDetInitDone = false;
    private boolean mIsFaceDetInitDone = false;
    private boolean mHandGstInitDone = false;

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

    public void initDocEnhance(OnInitDocEnhanceListener listener) {
        if (mIsDocEnhanceInitDone) {
            return;
        }
        mHandler.post(() -> {
            while(!mIsDocEnhanceInitDone) {
                boolean result = native_init_doc_enhance(mNativeHandle);
                if (result) {
                    mIsDocEnhanceInitDone = true;
                    if (listener != null) {
                        listener.onInitDocEnhanceComplete(result);
                    }
                    break;
                }
            }
        });
    }

    public CompletableFuture<RkDdFrameData> procDD(RkDocEnhanceData rkDocEnhanceData) {
        CompletableFuture<RkDdFrameData> future = new CompletableFuture<>();
        mHandler.post(() -> {
            try {
                RkDdFrameData rkDdFrameData = native_proc_dd(mNativeHandle, rkDocEnhanceData);
                future.complete(rkDdFrameData);
            } catch (Exception e) {
                future.completeExceptionally(e);
            }
        });
        return future;
    }

    public CompletableFuture<HardwareBuffer> procDE(RkDocEnhanceData rkDocEnhanceData) {
        CompletableFuture<HardwareBuffer> future = new CompletableFuture<>();
        mHandler.post(() -> {
            try {
                HardwareBuffer buffer = native_proc_de(mNativeHandle, rkDocEnhanceData);
                future.complete(buffer);
            } catch (Exception e) {
                future.completeExceptionally(e);
            }
        });
        return future;
    }

    public void destroyDocEnhance(OnDestroyDocEnhanceListener listener) {
        mHandler.post(() -> {
            boolean result = native_destroy_doc_enhance(mNativeHandle);
            if (listener != null) {
                listener.onDestroyDocEnhanceComplete(result);
            }
        });
    }

    public void initSmileDet(OnInitSmileDetListener listener) {
        if (mIsSmileDetInitDone) {
            return;
        }
        mHandler.post(() -> {
            while(!mIsSmileDetInitDone) {
                boolean result = native_init_smile_detect(mNativeHandle);
                if (result) {
                    mIsSmileDetInitDone = true;
                    if (listener != null) {
                        listener.onInitSmileDetComplete(result);
                    }
                    break;
                }
            }
        });
    }

    public CompletableFuture<RkSmldFrameData> procSmileDet(RkSmileDetData rkSmileDetData) {
        CompletableFuture<RkSmldFrameData> future = new CompletableFuture<>();
        mHandler.post(() -> {
            try {
                RkSmldFrameData rkSmldFrameData = native_proc_smile_detect(mNativeHandle, rkSmileDetData);
                future.complete(rkSmldFrameData);
            } catch (Exception e) {
                future.completeExceptionally(e);
            }
        });
        return future;
    }

    public void destroySmileDet(OnDestroySmileDetListener listener) {
        mHandler.post(() -> {
            boolean result = native_destroy_smile_detect(mNativeHandle);
            if (listener != null) {
                listener.onDestroySmileDetComplete(result);
            }
        });
    }

    public void initFaceDet(int width, int height, OnInitFaceDetListener listener) {
        if (mIsFaceDetInitDone) {
            return;
        }
        mHandler.post(() -> {
            while(!mIsFaceDetInitDone) {
                boolean result = native_init_faceDetect(mNativeHandle, width, height);
                if (result) {
                    mIsFaceDetInitDone = true;
                    if (listener != null) {
                        listener.onInitFaceDetComplete(result);
                    }
                    break;
                }
            }
        });
    }

    public HardwareBuffer procFaceDet(RkFaceData rkFaceData) {
        return native_proc_faceDetect(mNativeHandle, rkFaceData);
    }

    public void destroyFaceDet(OnDestroyFaceDetListener listener) {
        mHandler.post(() -> {
            boolean result = native_destroy_faceDetect(mNativeHandle);
            if (listener != null) {
                listener.onDestroyFaceDetComplete(result);
            }
        });
    }

    public void initHandGst(int width, int height, OnInitHandGstListener listener) {
        if (mHandGstInitDone) {
            return;
        }
        mHandler.post(() -> {
            while(!mHandGstInitDone) {
                boolean result = native_init_handGesture(mNativeHandle, width, height);
                if (result) {
                    mHandGstInitDone = true;
                    if (listener != null) {
                        listener.onInitHandGstComplete(result);
                    }
                    break;
                }
            }
        });
    }

    public HardwareBuffer procHandGst(RkHandData rkHandData) {
        return native_proc_handGesture(mNativeHandle, rkHandData);
    }

    public void destroyHandGst(OnDestroyHandGstListener listener) {
        mHandler.post(() -> {
            boolean result = native_destroy_handGesture(mNativeHandle);
            if (listener != null) {
                listener.onDestroyHandGstComplete(result);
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

    public interface OnInitDocEnhanceListener {
        void onInitDocEnhanceComplete(boolean result);
    }

    public interface OnDestroyDocEnhanceListener {
        void onDestroyDocEnhanceComplete(boolean result);
    }

    public interface OnInitSmileDetListener {
        void onInitSmileDetComplete(boolean result);
    }

    public interface OnDestroySmileDetListener {
        void onDestroySmileDetComplete(boolean result);
    }

    public interface OnInitFaceDetListener {
        void onInitFaceDetComplete(boolean result);
    }

    public interface OnDestroyFaceDetListener {
        void onDestroyFaceDetComplete(boolean result);
    }

    public interface OnInitHandGstListener {
        void onInitHandGstComplete(boolean result);
    }

    public interface OnDestroyHandGstListener {
        void onDestroyHandGstComplete(boolean result);
    }

    public interface OnExitListener {
        void onExitComplete(boolean result);
    }

    public native long native_init(String rkxcamModelsPath);

    public native boolean native_init_bfc(long nativeHandle);

    public native HardwareBuffer native_proc_bfc(long nativeHandle, RkFaceData RkFaceData);

    public native boolean native_destroy_bfc(long nativeHandle);

    public native boolean native_init_faceDetect(long nativeHandle, int width, int height);

    public native HardwareBuffer native_proc_faceDetect(long nativeHandle, RkFaceData RkFaceData);

    public native boolean native_destroy_faceDetect(long nativeHandle);

    public native boolean native_init_handGesture(long nativeHandle, int width, int height);

    public native HardwareBuffer native_proc_handGesture(long nativeHandle, RkHandData RkHandData);

    public native boolean native_destroy_handGesture(long nativeHandle);

    public native boolean native_init_dmr(long nativeHandle);

    public native HardwareBuffer native_proc_dmr(long nativeHandle, RkDmrData rkDmrData);

    public native boolean native_destroy_dmr(long nativeHandle);

    public native boolean native_init_doc_enhance(long nativeHandle);

    public native RkDdFrameData native_proc_dd(long nativeHandle, RkDocEnhanceData rkDocEnhanceData);

    public native HardwareBuffer native_proc_de(long nativeHandle, RkDocEnhanceData rkDocEnhanceData);

    public native boolean native_destroy_doc_enhance(long nativeHandle);

    public native boolean native_init_smile_detect(long nativeHandle);

    public native RkSmldFrameData native_proc_smile_detect(long nativeHandle, RkSmileDetData rkSmileDetData);

    public native boolean native_destroy_smile_detect(long nativeHandle);

    public native boolean native_exit(long nativeHandle);
}
