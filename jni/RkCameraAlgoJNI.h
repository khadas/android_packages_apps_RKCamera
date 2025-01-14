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

#include <jni.h>
#include "android/log.h"
#include "rkxcam_api.h"

#include <assert.h>
#include <dirent.h>
#include <memory.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <termios.h>
#include <unistd.h>
#include <android/hardware_buffer.h>
#include <android/hardware_buffer_jni.h>
#include <private/android/AHardwareBufferHelpers.h>
#include <vndk/hardware_buffer.h>
#include <ui/GraphicBuffer.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <vndk/window.h>
#include <fstream>
#include <iostream>

static const char *TAG = "NDK_RkCameraAlgo";

#define LOGD(fmt, args...) __android_log_print(ANDROID_LOG_DEBUG, TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
#define LOGI(fmt, args...) __android_log_print(ANDROID_LOG_INFO,  TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
#define LOGW(fmt, args...) __android_log_print(ANDROID_LOG_WARN,  TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
#define LOGE(fmt, args...) __android_log_print(ANDROID_LOG_ERROR, TAG, "%s:line %d | " fmt, __func__, __LINE__, ##args)
