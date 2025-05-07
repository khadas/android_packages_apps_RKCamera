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
import android.util.Log;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Arrays;

public class AssetUtil {
    private static final String TAG = "AssetUtil";

    public static boolean copyAssetFolder(Context context, String assetPath, File destDir) {
        try {
            // If the destination directory does not exist, copy the entire folder
            if (!destDir.exists()) {
                Log.d(TAG, "Destination directory does not exist, copying entire folder...");
                return copyEntireAssetFolder(context, assetPath, destDir);
            }

            String[] assetFiles = context.getAssets().list(assetPath);
            if (assetFiles == null || assetFiles.length == 0) {
                Log.d(TAG, "No files found in assets path: " + assetPath);
                return false;
            }

            boolean needCopy = false;

            for (String file : assetFiles) {
                String currentAssetPath = assetPath.isEmpty() ? file : assetPath + "/" + file;
                String[] subFiles = context.getAssets().list(currentAssetPath);

                if (subFiles == null || subFiles.length == 0) {
                    // If it's a file, check if it needs to be copied
                    File destFile = new File(destDir, file);
                    if (needCopyFile(context, currentAssetPath, destFile)) {
                        Log.d(TAG, "File needs to be copied: " + file);
                        copyAssetFile(context, currentAssetPath, destDir, file);
                        needCopy = true;
                    }
                } else {
                    // If it's a directory, recursively process the subdirectory
                    File subDestDir = new File(destDir, file);
                    if (copyAssetFolder(context, currentAssetPath, subDestDir)) {
                        needCopy = true;
                    }
                }
            }

            if (needCopy) {
                Log.d(TAG, "Copy assets folder success: " + assetPath + " -> " + destDir.getPath());
            } else {
                Log.d(TAG, "No files need to be copied, all files are up to date.");
            }

            return needCopy;
        } catch (Exception e) {
            Log.e(TAG, "copyAssetFolder error: " + e.getMessage());
            return false;
        }
    }

    private static boolean copyEntireAssetFolder(Context context, String assetPath, File destDir) {
        try {
            // Create the destination directory if it does not exist
            if (!destDir.exists()) {
                destDir.mkdirs();
            }

            String[] files = context.getAssets().list(assetPath);
            if (files == null || files.length == 0) {
                Log.d(TAG, "No files found in assets path: " + assetPath);
                return false;
            }

            for (String file : files) {
                String currentAssetPath = assetPath.isEmpty() ? file : assetPath + "/" + file;
                String[] subFiles = context.getAssets().list(currentAssetPath);

                if (subFiles == null || subFiles.length == 0) {
                    // If it's a file, copy it
                    copyAssetFile(context, currentAssetPath, destDir, file);
                } else {
                    // If it's a directory, recursively copy the subdirectory
                    copyEntireAssetFolder(context, currentAssetPath, new File(destDir, file));
                }
            }

            Log.d(TAG, "Entire assets folder copied: " + assetPath + " -> " + destDir.getPath());
            return true;
        } catch (Exception e) {
            Log.e(TAG, "copyEntireAssetFolder error: " + e.getMessage());
            return false;
        }
    }

    private static boolean needCopyFile(Context context, String assetPath, File destFile) {
        try {
            // If the destination file does not exist, it needs to be copied
            if (!destFile.exists()) {
                return true;
            }

            // Compare file sizes
            long assetFileSize = getAssetFileSize(context, assetPath);
            long destFileSize = destFile.length();
            if (assetFileSize != destFileSize) {
                return true; // File sizes differ, need to copy
            }

            // Compare file content (optional, for stricter checks)
            if (!compareFileContent(context, assetPath, destFile)) {
                return true; // File content differs, need to copy
            }

            // Files are identical, no need to copy
            return false;
        } catch (Exception e) {
            Log.e(TAG, "needCopyFile error: " + e.getMessage());
            return true; // If an exception occurs, assume the file needs to be copied
        }
    }

    private static long getAssetFileSize(Context context, String assetPath) throws Exception {
        InputStream inputStream = context.getAssets().open(assetPath);
        long size = inputStream.available();
        inputStream.close();
        return size;
    }

    private static boolean compareFileContent(Context context, String assetPath, File destFile) {
        try (InputStream assetStream = context.getAssets().open(assetPath);
             InputStream destStream = new FileInputStream(destFile)) {
            byte[] buffer1 = new byte[1024];
            byte[] buffer2 = new byte[1024];
            int len1, len2;
            while ((len1 = assetStream.read(buffer1)) > 0) {
                len2 = destStream.read(buffer2);
                if (len1 != len2 || !Arrays.equals(buffer1, buffer2)) {
                    return false; // File content differs
                }
            }
            return true; // File content is identical
        } catch (Exception e) {
            Log.e(TAG, "compareFileContent error: " + e.getMessage());
            return false; // If an exception occurs, assume the file content differs
        }
    }

    private static boolean copyAssetFile(Context context, String assetName, File destDir, String destName) {
        try (InputStream inputStream = context.getAssets().open(assetName);
             OutputStream outputStream = new FileOutputStream(new File(destDir, destName))) {
            byte[] buffer = new byte[1024];
            int length;
            while ((length = inputStream.read(buffer)) > 0) {
                outputStream.write(buffer, 0, length);
            }
            return true;
        } catch (Exception e) {
            Log.e(TAG, "copyAssetFile error: " + e.getMessage());
            return false;
        }
    }
}
