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

package com.android.camera.util;

import android.content.Context;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

public class AssetUtil {
    private static boolean needCopy(File destDir) {
        if (!destDir.exists()) {
            return true;
        }
        File[] files = destDir.listFiles();
        return files == null || files.length == 0;
    }

    public static boolean copyAssetFolder(Context context, String assetPath, File destDir) {
        try {
            if (!needCopy(destDir)) {
                return false;
            }
            String[] files = context.getAssets().list(assetPath);
            if (files == null || files.length == 0) {
                return false;
            }
            if (!destDir.exists()) {
                destDir.mkdirs();
            }
            for (String file : files) {
                String currentAssetPath = assetPath.isEmpty()? file : assetPath + "/" + file;
                String[] subFiles = context.getAssets().list(currentAssetPath);
                if (subFiles == null || subFiles.length == 0) {
                    copyAssetFile(context, currentAssetPath, destDir, file);
                } else {
                    copyAssetFolder(context, currentAssetPath, new File(destDir, file));
                }
            }
            return true;
        } catch (Exception e) {
            e.printStackTrace();
            return false;
        }
    }

    private static boolean copyAssetFile(Context context, String assetName, File destDir, String destName) {
        InputStream inputStream = null;
        OutputStream outputStream = null;
        try {
            inputStream = context.getAssets().open(assetName);
            File destFile = new File(destDir, destName);
            outputStream = new FileOutputStream(destFile);
            byte[] buffer = new byte[1024];
            int length;
            while ((length = inputStream.read(buffer)) > 0) {
                outputStream.write(buffer, 0, length);
            }
            return true;
        } catch (Exception e) {
            e.printStackTrace();
            return false;
        } finally {
            try {
                if (inputStream!= null) inputStream.close();
                if (outputStream!= null) outputStream.close();
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
    }
}