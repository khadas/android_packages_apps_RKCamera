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

package com.android.camera.data;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.ImageFormat;
import android.media.Image;
import android.media.ImageReader;
import android.text.TextUtils;
import java.io.File;
import java.io.FileOutputStream;
import java.io.FileDescriptor;
import java.io.IOException;
import java.nio.ByteBuffer;
import android.util.Log;

public class CameraDataUtil {
    private static final String TAG = "CameraDataUtil";

    public static void saveImageToFile(File file, Image image) {
        int width = image.getWidth();
        int height = image.getHeight();
        Image.Plane[] planes = image.getPlanes();
        int totalBytes = width * height * ImageFormat.getBitsPerPixel(image.getFormat()) / 8;
        byte[] data = new byte[totalBytes];

        int offset = 0;
        for (int i = 0; i < planes.length; i++) {
            ByteBuffer buffer = planes[i].getBuffer();
            int rowStride = planes[i].getRowStride();
            int pixelStride = planes[i].getPixelStride();
            int planeHeight = (i == 0)? height : height / 2;
            int planeWidth = (i == 0)? width : width / 2;

            int rowPadding = rowStride - planeWidth * pixelStride;
            for (int row = 0; row < planeHeight; row++) {
                int currentOffset = row * rowStride;
                for (int col = 0; col < planeWidth; col++) {
                    int pixelIndex = currentOffset + col * pixelStride;
                    data[offset++] = buffer.get(pixelIndex);
                }
                if (rowPadding > 0) {
                    buffer.position(buffer.position() + rowPadding);
                }
            }
        }

        try (FileOutputStream fos = new FileOutputStream(file)) {
            fos.write(data);
        } catch (IOException e) {
            Log.e(TAG, "Error saving YUV data to file", e);
        }
    }

    private static byte[] convertYUV420888ToNV21(byte[] yData, byte[] uData, byte[] vData, int width, int height) {
        int ySize = width * height;
        int uvSize = ySize / 4;

        byte[] nv21Data = new byte[ySize + 2 * uvSize];

        System.arraycopy(yData, 0, nv21Data, 0, ySize);

        int uIndex = 0;
        int vIndex = 0;
        int uvIndex = ySize;

        for (int i = 0; i < uvSize; i += 2) {
            nv21Data[uvIndex++] = vData[vIndex++];
            nv21Data[uvIndex++] = uData[uIndex++];
        }

        return nv21Data;
    }

    public static boolean saveBitmap2File(Bitmap bmp, String path) {
        if (null == bmp || TextUtils.isEmpty(path)) {
            return false;
        }
        FileOutputStream fos = null;
        try {
            fos = new FileOutputStream(path);
            bmp.compress(Bitmap.CompressFormat.JPEG, 100, fos);
            fos.flush();
            return true;
        } catch (Exception e) {
            e.printStackTrace();
        } finally {
            if (null!= fos) {
                try {
                    fos.close();
                } catch (Exception e) {
                    e.printStackTrace();
                }
            }
        }
        return false;
    }

    public static Bitmap nv12ToBitmap(byte[] nv12Data, int width, int height) {
        long time1 = System.currentTimeMillis();

        Bitmap bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);

        int frameSize = width * height;
        byte[] yuv = nv12Data;
        int[] rgb = new int[width * height];

        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                int yIndex = y * width + x;
                int uvIndex = frameSize + ((y >> 1) * (width >> 1) + (x >> 1)) * 2;
                int yValue = (0xff & yuv[yIndex]) - 16;
                int uValue = (0xff & yuv[uvIndex]) - 128;
                int vValue = (0xff & yuv[uvIndex + 1]) - 128;

                int r = (int) (1.164 * yValue + 1.596 * vValue);
                int g = (int) (1.164 * yValue - 0.813 * vValue - 0.391 * uValue);
                int b = (int) (1.164 * yValue + 2.018 * uValue);

                r = Math.min(255, Math.max(0, r));
                g = Math.min(255, Math.max(0, g));
                b = Math.min(255, Math.max(0, b));

                rgb[yIndex] = (0xff << 24) | (r << 16) | (g << 8) | b;
            }
        }

        bitmap.setPixels(rgb, 0, width, 0, 0, width, height);
        long time2 = System.currentTimeMillis();
        Log.d(TAG, "nv12ToBitmap time cost: " + (time2 - time1));
        return bitmap;
    }

}