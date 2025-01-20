#pragma once
#include <android/hardware_buffer_jni.h>

void initHumanBlur(unsigned char *model, int modelSize);
void applyHumanBlur(AHardwareBuffer *hardwareBuffer,void* data,int size);
void destroyHumanBlur();