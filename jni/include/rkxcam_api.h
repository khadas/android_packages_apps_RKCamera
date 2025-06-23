//
/////////////////////////////////////////////////////////////////////////
// Copyright(c) 2022 by Rockchip Corp. All right reserved.
//
// This file is Rock-chip's property. It contains Rock-chip's trade secret,
// proprietary and confidential information.
// The information and code contained in this file is only for authorized
// Rock-chip employees to design, create, modify, or review.
// DO NOT DISTRIBUTE, DO NOT DUPLICATE OR TRANSMIT IN ANY FORM WITHOUT
// PROPER AUTHORIZATION.
// If you are not an intended recipient of this file, you must not copy,
// distribute, modify, or take any action in reliance on it.
// If you have received this file in error, please immediately notify
// Rock-chip and permanently delete the original and any copy of any file
// and any printout thereof.
//
//////////////////////////////////////////////////////////////////////////
//
// Last update on 2024-12-26 for v0.0.2

#pragma once
#ifndef __RKXCAM_API_H_
#define __RKXCAM_API_H_

#include <stdint.h>
#ifdef __linux__
    #include <cstddef>
#endif

#if defined(_MSC_VER)
#define RKXCAM_ATTR_ALIGN(n)  __declspec(align(n))
#elif defined(__GNUC__) || defined(__CLANG__)
#define RKXCAM_ATTR_ALIGN(n)  __attribute__((aligned(n)))
#else
#error Please set the equivalent of __attribute__((aligned(n))) for your compiler
#endif

#ifdef __cplusplus
extern "C"
{
#endif

/* flags definition for rkxcam_init() */
#define RKXCAM_FLAG_DEFAULT               (0)
#define RKXCAM_FLAG_PERF_DETAIL           (1 << 0)    /* reserved */ /* enable logging out performance info */
#define RKXCAM_FLAG_HIGH_PERFORM          (1 << 1)    /* enlarge CPU utitlization to achive high performence */
#define RKXCAM_FLAG_HIGH_PRECISION        (1 << 2)    /* reserved */ /* enlarge bit width to achive high precision */
#define RKXCAM_FLAG_ASYNC_MODE            (1 << 3)    /* flag for async processing */
#define RKXCAM_FLAG_FIX_RES_IMG_IO        (1 << 4)    /* reserved */ /* fixed resolution image input/output, better performance */
#define RKXCAM_FLAG_CIRCULAR_BUF_IN       (1 << 5)    /* circular input  buffer with same size & format, better performance */
#define RKXCAM_FLAG_CIRCULAR_BUF_OUT      (1 << 6)    /* circular output buffer with same size & format, better performance */
#define RKXCAM_FLAG_CALC_MEAN_LUMA        (1 << 7)    /* calculate mean luminance for output image */
#define RKXCAM_FLAG_CVT_RANGE_ONLY        (1 << 4)    /* deprecated */

/* const numbers definition */
#define RKXCAM_MIN_IMAGE_WIDTH            128
#define RKXCAM_MIN_IMAGE_HEIGHT           128
#define RKXCAM_MAX_IMAGE_WIDTH            16384
#define RKXCAM_MAX_IMAGE_HEIGHT           16384

#define RKXCAM_MAX_SRC_FRAME_NUM          3   // max number of input frames supported.
#define RKXCAM_MAX_DST_FRAME_NUM          2   // max number of output frames supported.

#define RKXCAM_MAX_PLANE_NUM              3   // max number of planes supported.
#define RKXCAM_MAX_PERFORM_NUM            32  // max number of proc performence count
#define RKXCAM_MAX_IMG_FMT_NUM            32  // max number of supported image formats
#define RKXCAM_MAX_CLR_SPC_NUM            32  // max number of supported color spaces
#define RKXCAM_MAX_XCAM_MODULE_NUM        64  // max number of supported XCAM module types
#define RKXCAM_MAX_PIPE_MODULE_NUM        1   // max number of supported XCAM modules in the pipeline
#define RKXCAM_MAX_MODULE_REPEAT_TIME     4   // max number of repeat time of XCAM modules in the pipeline

/* forward declaration */
typedef void * rkxcam_context;
struct _rkxcam_dmr_cfg;

/* the RKXCAM modules, use rkxcam_query() to check if supported */
typedef enum _rkxcam_module
{
    RKXCAM_MODULE_NOTUSE  = 0,        /* please DO NOT use this item! */

    /* Common Modules */
    RKXCAM_MODULE_MAX,                /* please DO NOT use this item! */

    /* AI Modules, need RKNN support */
    RKXCAM_MODULE_AI_MIN  = 100,      /* please DO NOT use this item! */
    RKXCAM_MODULE_AI_DD   = 104,      /* AI Doc Detection */
    RKXCAM_MODULE_AI_DE   = 105,      /* AI Doc Enhance */
    RKXCAM_MODULE_AI_DMR  = 107,      /* AI Demoire */
    RKXCAM_MODULE_AI_BFC  = 108,      /* AI face beautify */
    RKXCAM_MODULE_AI_SNR  = 109,      /* AI single-image noise reduction */
	RKXCAM_MODULE_AI_FCDET= 110,      /* AI face detect */
	RKXCAM_MODULE_AI_HDGST= 111,      /* AI hand gesture */
    RKXCAM_MODULE_AI_GAZE = 112,      /* AI gaze estimation */
    RKXCAM_MODULE_AI_SMLD = 113,      /* AI smile detection */
    RKXCAM_MODULE_AI_MAX,             /* please DO NOT use this item! */

    /* Mixture Modules, better performance for a specific scene */
    RKXCAM_MIXTURE_MIN     = 1000,    /* please DO NOT use this item! */
    RKXCAM_MIXTURE_MAX                /* please DO NOT use this item! */
} rkxcam_module;

/* the query commands, see rkxcam_query() for more detail infos */
typedef enum _rkxcam_query_cmd
{
    RKXCAM_QUERY_SDK_VERSION = 0,         /* get the SDK version info */
    RKXCAM_QUERY_PERF_INFO,               /* get the performence info after rkxcam_proc() */ /* reserved */
    RKXCAM_QUERY_MODULES_SUPPORT,         /* get the supported XCAM modules */
    RKXCAM_QUERY_MODULES_ROI_SUPPORT,     /* get the supported XCAM modules with ROI processing */
    RKXCAM_QUERY_IMG_RES_CHANGE_SUPPORT,  /* get the flag if allow to change image resolution when running */
    RKXCAM_QUERY_IMG_FMT_CHANGE_SUPPORT,  /* get the flag if allow to change image format when running */
    RKXCAM_QUERY_IMG_FMT_INPUT_SUPPORT,   /* get the supported image formats for input */
    RKXCAM_QUERY_IMG_FMT_OUTPUT_SUPPORT,  /* get the supported image formats for output */
    RKXCAM_QUERY_IMG_COLOR_SPACE_SUPPORT, /* get the supported image color space */
    RKXCAM_QUERY_IMG_BUF_INFO,            /* get the image buffer infos with known image format & size */
    RKXCAM_QUERY_IMG_ALIGNMENT_OCL,       /* get the OpenCL image alignment size in width, unit: pixel */
    RKXCAM_QUERY_BUF_ALIGNMENT_OCL,       /* get the OpenCL sub-buffer alignment size, unit: byte */
    RKXCAM_QUERY_RKNN_SUPPORT,            /* get the RKNN supported flag for AIXCAM */
    RKXCAM_QUERY_MEAN_LUMA_OUTPUT,        /* get the mean luma value of the output image (need RKXCAM_FLAG_CALC_MEAN_LUMA) */
    // RKXCAM_QUERY_LAST_ERRORS,             /* get the last error messages */
    RKXCAM_QUERY_MAX,                     /* the max query command value, please DO NOT use this item! */
} rkxcam_query_cmd;

/**
 * the image formats supported
 * @Detail:
 *  - bpp means 'bits per pixel',
 *  - bpc means 'bits per component'.
 */
typedef enum _rkxcam_image_format
{
    // YUV
    RKXCAM_IMG_FMT_YUV_MIN = 0,   /* the min YUV format value, please DO NOT use this item! */
    RKXCAM_IMG_FMT_NV24    = 0,   /* DRM_FORMAT_NV24,   YUV444SP, 24bpp(8|8*2)   */
    RKXCAM_IMG_FMT_NV16    = 1,   /* DRM_FORMAT_NV16,   YUV422SP, 16bpp(8|8*2/2) */
    RKXCAM_IMG_FMT_NV12    = 2,   /* DRM_FORMAT_NV12,   YUV420SP, 12bpp(8|8*2/4) */
    RKXCAM_IMG_FMT_NV30    = 3,   /* DRM_FORMAT_NV30,   YUV444SP, 30bpp(10|10*2),   10bit packed */
    RKXCAM_IMG_FMT_NV20    = 4,   /* DRM_FORMAT_NV20,   YUV422SP, 20bpp(10|10*2/2), 10bit packed */
    RKXCAM_IMG_FMT_NV15    = 5,   /* DRM_FORMAT_NV15,   YUV420SP, 15bpp(10|10*2/4), 10bit packed */
    RKXCAM_IMG_FMT_YU24    = 6,   /* DRM_FORMAT_YUV444, YUV444P,  24bpp(8|8|8)     */ /* reserved */
    RKXCAM_IMG_FMT_YU16    = 7,   /* DRM_FORMAT_YUV422, YUV422P,  16bpp(8|8/2|8/2) */ /* reserved */
    RKXCAM_IMG_FMT_YU12    = 8,   /* DRM_FORMAT_YUV420, YUV420P,  12bpp(8|8/4|8/4) */ /* reserved */
    RKXCAM_IMG_FMT_YUYV    = 9,   /* DRM_FORMAT_YUYV,   YUV422I,  16bpp(8*4/2) */     /* reserved */
    RKXCAM_IMG_FMT_VU24    = 10,  /* DRM_FORMAT_VUY888, YUV444I,  24bpp([23:0]=[V8:U8:Y8]) */
    RKXCAM_IMG_FMT_VU30    = 11,  /* DRM_FORMAT_VUY101010,YUV444I,32bpp([31:0]=[X2:V10:U10:Y10]), MSB order */ /* reserved */
    RKXCAM_IMG_FMT_Y8      = 12,  /* DRM_FORMAT_R8,   8bit YUV400, 8bpp */
    RKXCAM_IMG_FMT_UV88    = 13,  /* DRM_FORMAT_GR88, 8bit UV, 16bpp([15:0]=[V8:U8]) */
    RKXCAM_IMG_FMT_VU88    = 14,  /* DRM_FORMAT_RG88, 8bit VU, 16bpp([15:0]=[U8:V8]) */
    RKXCAM_IMG_FMT_YUV_MAX,       /* the max YUV format value, please DO NOT use this item! */

    // RGB
    RKXCAM_IMG_FMT_RGB_MIN = 1000,    /* the min RGB format value, please DO NOT use this item! */
    RKXCAM_IMG_FMT_RGBA    = 1000,    /* DRM_FORMAT_ABGR8888, RGBA8888, 32bpp([31:0]=[A8:B8:G8:R8]) */
    RKXCAM_IMG_FMT_BGRA    = 1001,    /* DRM_FORMAT_ARGB8888, BGRA8888, 32bpp([31:0]=[A8:R8:G8:B8]) */
    RKXCAM_IMG_FMT_RGB     = 1002,    /* DRM_FORMAT_BGR888,   RGB888,   24bpp([23:0]=[B8:G8:R8]) */
    RKXCAM_IMG_FMT_BGR     = 1003,    /* DRM_FORMAT_RGB888,   BGR888,   24bpp([23:0]=[R8:G8:B8]) */
    RKXCAM_IMG_FMT_RGB565  = 1004,    /* DRM_FORMAT_RGB565,   RGB565,   16bpp([15:0]=[R5:G5:B5]), MSB order */
    RKXCAM_IMG_FMT_BGR565  = 1005,    /* DRM_FORMAT_BGR565,   BGR565,   16bpp([15:0]=[B5:G5:R5]), MSB order */
    RKXCAM_IMG_FMT_RGB_MAX,           /* the max RGB format value, please DO NOT use this item! */
    // RGB Aliases
    RKXCAM_IMG_FMT_RG24    = RKXCAM_IMG_FMT_RGB,
    RKXCAM_IMG_FMT_BG24    = RKXCAM_IMG_FMT_BGR,
} rkxcam_img_fmt;

/* the color space supported */
typedef enum _rkxcam_color_space
{
    RKXCAM_CLR_SPC_YUV_601_LIMITED,       /* ITU-R BT.601 (Limited-range) for SDTV (720P) */
    RKXCAM_CLR_SPC_YUV_601_FULL,          /* ITU-R BT.601 Full-range      for SDTV (720P) */
    RKXCAM_CLR_SPC_YUV_709_LIMITED,       /* ITU-R BT.709 (Limited-range) for HDTV (1080P) */
    RKXCAM_CLR_SPC_YUV_709_FULL,          /* ITU-R BT.709 Full-range      for HDTV (1080P) */
    RKXCAM_CLR_SPC_YUV_2020_LIMITED,      /* reserved. ITU-R BT.2020 (Limited-range) for UHDTV (4K/8K) */
    RKXCAM_CLR_SPC_YUV_2020_FULL,         /* reserved. ITU-R BT.2020 Full-range      for UHDTV (4K/8K) */
    RKXCAM_CLR_SPC_RGB_LIMITED,           /* RGB Limited-range */
    RKXCAM_CLR_SPC_RGB_FULL,              /* RGB Full-range */
    RKXCAM_CLR_SPC_MAX,                   /* the max color space value, please DO NOT use this item! */
} rkxcam_clr_spc;



/* the information for RKXCAM_QUERY_SDK_VERSION */
typedef struct _rkxcam_version_info
{
    uint32_t    nVerMajor;      /* the major number */
    uint32_t    nVerMinor;      /* the minor number */
    uint32_t    nVerRvson;      /* the revision number */
    char        sVerInfo[64];   /* the full version info string */
} rkxcam_version_info;

/* the information for RKXCAM_QUERY_MODULES_SUPPORT & RKXCAM_QUERY_MODULES_ROI_SUPPORT */
typedef struct _rkxcam_module_info
{
    rkxcam_module   aValidMods[RKXCAM_MAX_XCAM_MODULE_NUM]; /* see rkxcam_module */
    uint32_t        nValidModNum;                       	/* number of valid XCAM modules, <= RKXCAM_MAX_XCAM_MODULE_NUM */
} rkxcam_module_info;

/* the information for RKXCAM_QUERY_IMG_FMT_INPUT_SUPPORT & RKXCAM_QUERY_IMG_FMT_OUTPUT_SUPPORT */
typedef struct _rkxcam_imgfmt_info
{
    rkxcam_img_fmt  aValidFmts[RKXCAM_MAX_IMG_FMT_NUM];   /* see rkxcam_img_fmt */
    uint32_t        nValidFmtNum;                       	/* number of valid formats, <= RKXCAM_MAX_IMG_FMT_NUM */
} rkxcam_imgfmt_info;

/* the information for RKXCAM_QUERY_IMG_COLOR_SPACE_SUPPORT */
typedef struct _rkxcam_clrspc_info
{
    rkxcam_clr_spc  aValidSpcs[RKXCAM_MAX_CLR_SPC_NUM];   /* see rkxcam_clr_spc */
    uint32_t        nValidSpcNum;                       	/* number of valid color spaces, <= RKXCAM_MAX_CLR_SPCE_NUM */
} rkxcam_clrspc_info;

/* the information for RKXCAM_QUERY_IMG_BUF_INFO */
typedef struct _rkxcam_imgbuf_info
{
    /* image info */
    uint32_t    nColorSpace;                        /* [i] see rkxcam_clr_spc */
    uint32_t    nPixFmt;                            /* [i] see rkxcam_img_fmt */
    uint32_t    nDrmFmt;                            /* [i/o] pixel formats described using the fourcc codes */ /* reserved */
    uint32_t    nPixWid;                            /* [i] pixel width, align with 4 */
    uint32_t    nPixHgt;                            /* [i] pixel height, align with 2 */
    uint32_t    nEleDepth;                          /* [i] element depth (bpc), unit: bit */
    uint32_t    nAlignment;                         /* [i] buffer alignment length / row pitch, unit: byte */
    uint32_t    aWidStrides[RKXCAM_MAX_PLANE_NUM];  /* [i/o] image padding width of each plane, unit: byte (at least to be aligned to 4).
                                                       aWidStrides[0] always be >= nPixWid. Set aWidStrides[0] if padding exist,
                                                       and aWidStrides[1:2] will be auto updated according to `nPixFmt`.
                                                       If aWidStrides[0] = 0, all the values will be updated with `nAlignment`. */
    uint32_t    aHgtStrides[RKXCAM_MAX_PLANE_NUM];  /* [i/o] image padding height of each plane, unit: line.
                                                       aHgtStrides[0] always be >= nPixHgt. Set aHgtStrides[0] if padding exist,
                                                       and aHgtStrides[1:2] will be auto updated according to `nPixFmt`.
                                                       If aHgtStrides[0] = 0, it will be updated equal to `nPixHgt`. */
    size_t      aPlaneSizes[RKXCAM_MAX_PLANE_NUM];  /* [o] buffer size of each plane, unit: byte */
    uint32_t    aPlaneElems[RKXCAM_MAX_PLANE_NUM];  /* [o] element number of each plane */
    uint32_t    nPlaneNum;                          /* [o] number of valid planes total */
    size_t      nFrameSize;                         /* [o] full frame size, unit: byte */

    /* buffer info */
    uint8_t    *aPlaneAddrs[RKXCAM_MAX_PLANE_NUM];  /* [i/o] virtual address of each plane, could be NULL if nFdValue set ONLY IF the buffer has not been mapped to user space! */
    int32_t     nFdValue;                           /* [i] file descriptor, used to import device buffer */
    uint32_t    nFdIndex;                           /* [i] unique identifier of the device buffer, like frame buffer id */
    size_t      nBufferSize;                        /* [i] it should be >= nFrameSize! unit: byte */
} rkxcam_imgbuf_info;

/* the information for RKXCAM_QUERY_HIST_INFO */
typedef struct _rkxcam_hist_info
{
    uint32_t    nHistSize;                          /* the size of the histogram must <= 256, default value is 0 with no histogram */
    uint32_t    aHistData[256];                     /* the histogram data */
} rkxcam_hist_info;

/* the information for RKXCAM_QUERY_ISP_PARAM */
typedef struct _rkxcam_aiq_param
{
    // exposure parameters
    float       fExpAnalogGain;                 /* Analog gain as a multiplier (e.g. 1.0), -1.0 if N/A. */
    float       fExpDigitalGain;                /* Digital gain as a multiplier (e.g. 1.0), -1.0 if N/A. */
    uint32_t    nExpTimeUs;                     /* Exposure time in microseconds, -1 if N/A. */
    uint32_t    nExpIso;                        /* ISO value corresponding to the analog gain. -1 if N/A. */

    // white balance parameters
    float       fWbRedGain;                     /* Red gain as a multiplier (e.g. 1.0), -1.0 if N/A. */
    float       fWbBlueGain;                    /* Blue gain as a multiplier (e.g. 1.0), -1.0 if N/A. */

    rkxcam_hist_info  stHistInfo;               /* see rkxcam_hist_info */

    uint32_t    aReservedData[32];              /* reserved, for future use */
} rkxcam_aiq_param;

/**
 * ROI parameters. Modules supported ROI:
 *  ...
 * NOTE: the coordinate & size should base on the resolution of the output frame
 */
typedef struct _rkxcam_roi
{
    uint32_t    bEnableRoi;     /* is enbale the ROI feature */
    uint32_t    bComplement;    /* is a complement to the ROI */

    uint32_t    x;     /* output ROI left-top coordinate of x, unit: pixel */
    uint32_t    y;     /* output ROI left-top coordinate of y, unit: pixel */
    uint32_t    w;     /* output ROI size of width , unit: pixel */
    uint32_t    h;     /* output ROI size of height, unit: pixel */
} rkxcam_roi;

/**
 * rect parameters. Modules supported rect:
 *  ...
 * NOTE: the coordinate & size should base on the resolution of the output frame
 */
typedef struct _rkxcam_rect
{
    uint32_t    x;     /* left-top coordinate of x, unit: pixel */
    uint32_t    y;     /* left-top coordinate of y, unit: pixel */
    uint32_t    w;     /* size of width , unit: pixel */
    uint32_t    h;     /* size of height, unit: pixel */
}rkxcam_rect;

typedef struct _rkxcam_gaze
{
    int32_t    x;     /* gaze point coordinate of x, unit: pixel */
    int32_t    y;     /* gaze point coordinate of y, unit: pixel */
    bool       vld;   /* gaze valid */
}rkxcam_gaze;

typedef enum _rkxcam_gaze_state {
    RKXCAM_GAZE_SUCCESS         = 0,
    RKXCAM_GAZE_FACE_DET_FAIL   = 1,
    RKXCAM_GAZE_FACE_3D_FAIL    = 2,
    RKXCAM_GAZE_VECT_EST_FAIL   = 3,
    RKXCAM_GAZE_POINT_EST_FAIL  = 4,
    RKXCAM_GAZE_OUT_STATE_BUTT
} rkxcam_gaze_state;

typedef enum _rkxcam_tablet_mode {
    RKXCAM_TABLET_000  = 0,
    RKXCAM_TABLET_090  = 1,
    RKXCAM_TABLET_180  = 2,
    RKXCAM_TABLET_270  = 3,
} rkxcam_tablet_mode;

/* initialization parameters */
typedef struct _rkxcam_init_params
{
    /* Initialization flag, control the initialization behavior of a rkxcam_context */
    uint32_t    nInitFlag;          /* [i] see RKXCAM_FLAG_XXX */

    /* Extension flag, set to 0 if no extension loaded */
    uint32_t    nExtenFlag;         /* [i] reserved */

    /**
     * set the rkxcam_module pipeline, such as: DMR
    */
    uint32_t    nModNumInPipe;                             /* [i] number of modules in the pipeline */
    uint32_t    aModPipeOrder[RKXCAM_MAX_PIPE_MODULE_NUM]; /* [i] order of the modules (see rkxcam_module) in the pipeline */

    uint32_t    bLazyInit;                               /* [i] lazy init flag: if set to 1, the modules in the pipeline will not be initialized until the first process;
                                                            if set to 0, all the modules in the pipeline will be initialized in rkxcam_init() */

    /**
     * to reduce the memory consumption & time cost of initialization, use setup flags to control the allocation of OpenCL & RKNN resouce.
     * if you want to use the default setting, just set this flags to 0.
     * supported module & setup flags:
     */
    uint32_t    aModSetupFlags[RKXCAM_MAX_PIPE_MODULE_NUM];/* [i] setup flag of the modules */

    int32_t     nMaxIoBufCacheNum;                       /* [i] the max io-buffer cache number, range:[(0), 256] (=0 means default value(32), <0 means no cache) */

    uint32_t    aReservedData[32];                       /* reserved, for future use */
} rkxcam_init_params;

/* execution parameters */
typedef struct _rkxcam_proc_params
{
    // Image & buffer info
    rkxcam_imgbuf_info stSrcImgInfos[RKXCAM_MAX_SRC_FRAME_NUM];     /* [i] src image buffers info */
    rkxcam_aiq_param   stSrcAiqParams[RKXCAM_MAX_SRC_FRAME_NUM];    /* [i] src frames aiq parameters, if needed. Otherwise, ignore it */
    rkxcam_imgbuf_info stDstImgInfos[RKXCAM_MAX_DST_FRAME_NUM];     /* [i] dst image buffers info */
    rkxcam_roi         stImgRoi;                        /* [i] dst frame ROI, use 'RKXCAM_QUERY_MODULES_ROI_SUPPORT' to query the ROI-supported modules */
    uint32_t           nSrcImgNum;                      /* [i] valid src img number, range: [1, RKXCAM_MAX_SRC_FRAME_NUM] */
    uint32_t           nDstImgNum;                      /* [i] valid dst img number, range: [1, RKXCAM_MAX_DST_FRAME_NUM] */

    // Extension config
    uint32_t           nExtenType;                      /* [i] set equal to rkxcam_init_params::nExtenFlag for now */
    void               *pExtenConfig;                   /* [i] set to NULL if no extension configuration specified */

    // Parameter info
    uint32_t           nProcIdx;                        /* [i] process index in the video sequence */
    uint32_t           bEnablePropControl;              /* [i] maybe deleted, reserved for future use */
    uint32_t           bEnableSliderControl;            /* [i] maybe deleted, reserved for future use */
    uint32_t           bEnableIncreaseCpuUtl;           /* [i] enable increasing CPU utilization, ONLY work with RKXCAM_FLAG_HIGH_PERFORM */

    uint32_t           nRotateAngle;                    /* [i] rotate angle, range: [0, 90, 180, 270] */

    uint32_t           aReservedData[32];               /* reserved, for future use */
} rkxcam_proc_params;

/**
 * the info structure for repeatable modules in the pipeline
 */
/* format change info for repeatable modules in the pipeline */
typedef struct _rkxcam_pipe_fmt_info
{
    uint32_t    nSrcClrSpc;     /* [i] see rkxcam_clr_spc */
    uint32_t    nSrcPixFmt;     /* [i] see rkxcam_img_fmt */
    uint32_t    nSrcDrmFmt;     /* reserved */

    /* NOTE: `nDstClrSpc` CANNOT be a limited-range colorspace except the LAST module in the pipeline */
    uint32_t    nDstClrSpc;     /* [i] see rkxcam_clr_spc */
    uint32_t    nDstPixFmt;     /* [i] see rkxcam_img_fmt */
    uint32_t    nDstDrmFmt;     /* reserved */
} rkxcam_pipe_fmt_info;

/* resolution change info for repeatable modules in the pipeline */
typedef struct _rkxcam_pipe_res_info
{
    uint32_t    nSrcImgWid;     /* src image width,  unit: pixel */
    uint32_t    nSrcImgHgt;     /* src image height, unit: pixel */
    uint32_t    nDstImgWid;     /* src image width,  unit: pixel */
    uint32_t    nDstImgHgt;     /* src image height, unit: pixel */
} rkxcam_pipe_res_info;

/**
 * the configurations for XCAM modules below
 */

/* AI Demoire configuration */
typedef struct _rkxcam_dmr_cfg
{
    uint32_t    bEnableDMR;             // [0, (1)]
    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_dmr_cfg;

/**/
typedef enum _rkxcam_bfc_mode_E {
    RKXCAM_BFC_MODE_FACE_VIDEO   = 0,
    RKXCAM_BFC_MODE_FACE_PICTURE = 1,
    RKXCAM_BFC_MODE_STYLE_FILTER = 2,
    RKXCAM_BFC_MODE_FACE_VIDEO_STYLE_FILTER   = 3,
    RKXCAM_BFC_MODE_FACE_PICTURE_STYLE_FILTER = 4
} rkxcam_bfc_mode;

typedef enum _rkxcam_gaze_mode_E {
    RKXCAM_GAZE_MODE_PREPARE_CALIBRATION   = 0,
    RKXCAM_GAZE_MODE_PROCESS_CALIBRATION   = 1,
    RKXCAM_GAZE_MODE_PROCESS_GAZE_ESTIMATION = 2
} rkxcam_gaze_mode;

typedef enum _rkxcam_bfc_style_E {
    RKXCAM_BFC_STYLE_USERDEFINED = 0,

    /* Color Filters */
    RKXCAM_BFC_STYLE_COLOR_GRAY = 1,
    RKXCAM_BFC_STYLE_COLOR_SOFTCOLD = 2,
    RKXCAM_BFC_STYLE_COLOR_BIBRANTCOLD = 3,
    RKXCAM_BFC_STYLE_COLOR_RICHCOLD = 4,
    RKXCAM_BFC_STYLE_COLOR_SOFTWARM = 5,
    RKXCAM_BFC_STYLE_COLOR_BIBRANTWARM = 6,
    RKXCAM_BFC_STYLE_COLOR_RICHWARM = 7,

    /* Special Effect Filters */
    RKXCAM_BFC_STYLE_EFFECT_HAZY = 8,
    RKXCAM_BFC_STYLE_EFFECT_CARTOON = 9,
    RKXCAM_BFC_STYLE_EFFECT_PIXELLATION = 10,
    RKXCAM_BFC_STYLE_EFFECT_EMBOSS = 11,
    RKXCAM_BFC_STYLE_EFFECT_SKETCH = 12,
    RKXCAM_BFC_STYLE_EFFECT_CRYSTAL = 13
} rkxcam_bfc_style;

typedef struct _rkxcam_bfc_face_attr_S {
    uint32_t    nSmooth;               /* range: [0, 255] */
    uint32_t    nFaceWhitening;        /* range: [0, 255] */
    uint32_t    nFaceSlim;             /* range: [0, 255] */
    uint32_t    nEyeZoom;              /* range: [0, 255] */
    uint32_t    nLipstick;             /* range: [0, 255] */
    uint32_t    nBlusher;              /* range: [0, 255] */

    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_bfc_face_att;

typedef struct _rkxcam_bfc_style_attr_S {
    rkxcam_bfc_style   eStyle;
    uint32_t    nSaturation;            /* range: [0, 255] */
    uint32_t    nContrast;              /* range: [0, 255] */
    uint32_t    nBrightness;            /* range: [0, 255] */
    uint32_t    nTemperature;           /* range: [0, 255] */

    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_bfc_style_attr;

/* AI beautify configuration */
/* !!!!!NOTE: in this module, the rkxcam_init() and rkxcam_proc() must be called int the same thread!!!!! */
typedef struct _rkxcam_bfc_cfg
{
    uint32_t                bEnableBFC;                 // [0, (1)]

    rkxcam_bfc_mode         eMode;                      // face video, face picture, style filter
    rkxcam_bfc_face_att     sFaceAttr;                  // face attribute, only valid when eMode is RKXCAM_BFC_MODE_FACE_VIDEO or RKXCAM_BFC_MODE_FACE_PICTURE
    rkxcam_bfc_style_attr   sStyleAttr;                 // style attribute, only valid when eMode is RKXCAM_BFC_MODE_STYLE_FILTER

    uint32_t                aReservedData[1];           // reserved for future use
} rkxcam_bfc_cfg;

/* AI gaze configuration */
typedef struct _rkxcam_gaze_cfg
{
    uint32_t                bEnableGaze;                 // [i] [0, (1)]
    float                   CameraMat[9];                // [i] camera matrix
    float                   DistCoeffs[5];               // [i] distortion matrix
    float       			ScreenRot[9];       		 // [i] screen rotation matrix
    float       			ScreenTrs[3];       		 // [i] screen translation matrix
    int32_t                 ScreenRes[2];                // [i] screen resolution wxh(pix)
    float                   ScreenSize[2];               // [i] screen size wxh(mm)
    rkxcam_tablet_mode      TabletMode;                  // [i] tablet direction
    rkxcam_gaze             cGaze;                       // [i] gaze point of calib mode by manual
    rkxcam_gaze_mode        eMode;                       // [i] gaze mode, prepare calibration, process calibration, process gaze estimation

    int	                    bEnGazeKalman;               // [i] 1-Enable kalman filter
    int                     uKalmanDt;                   // [i] kalman filter time step
    int                     uKalmanMNoise;               // [i] kalman filter measurement noise
    
    rkxcam_gaze             aGaze;                       // [o] gaze type point on screen
    uint32_t                bCalibFlag;                  // [o] calibration flag, 0: not calibrated, 1: calibrated
    rkxcam_gaze_state       GazeOutState;                // [o] gaze estimation result

    uint32_t                aReservedData[1];            // reserved for future use
} rkxcam_gaze_cfg;

/* AI DocEnhance configuration */
typedef struct _rkxcam_de_cfg
{
    uint32_t    bEnableDE;              // [0, (1)]
    int32_t     aRectPointsX[4];        // LeftTop, RightTop, LeftBottom, RightBottom
    int32_t     aRectPointsY[4];        // LeftTop, RightTop, LeftBottom, RightBottom

    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_de_cfg;

/* AI DocDetection configuration */
typedef struct _rkxcam_dd_cfg
{
    uint32_t    bEnableDD;              // [i] range: [0, (1)]
    uint32_t    bDrawLines;             // [i] draw boundary lines, ONLY valid when RGB formats input
    int32_t     aRectPointsX[4];        // [o] LeftTop, RightTop, LeftBottom, RightBottom
    int32_t     aRectPointsY[4];        // [o] LeftTop, RightTop, LeftBottom, RightBottom
    uint32_t    bResultOK;              // [o] detection result is valid or not

    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_dd_cfg;

/* AI single-image noise reduction */
typedef struct _rkxcam_snr_cfg
{
    uint32_t    bEnableSNR;             // [0, (1)]
    uint32_t    nNoiseClipMax;          // noise clip max value
    uint32_t    nNoiseRatioPercent;     // noise ratio percent
    uint32_t    aNoiseMap[256];         // noise map
    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_snr_cfg;


/* AI face detect */
#define RKXCAM_FCDET_MAX_FACE_NUM              32   // max faces supported.
typedef struct _rkxcam_fcdet_cfg
{
    uint32_t    bEnableFCDET;           // [i] [0, (1)]

    uint32_t    bDrawLines;             // [i] [(0), 1] draw boundary lines
    uint32_t    nLineThickness;         // [i] [1, 16] line thickness
    uint32_t    nLineColor;             // [i] [0, 0xFFFFFF] line r-g-b color, 0xFFFFFF means white

    uint32_t    nFaceNum;               // [o] [0, 32] face number, max 32
    rkxcam_rect aFaceRect[RKXCAM_FCDET_MAX_FACE_NUM];          // [o] face rectangles, rkxcam_rect
    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_fcdet_cfg;

/* AI smile detect */
typedef struct _rkxcam_smld_cfg
{
    uint32_t    bEnableSMLD;            // [i] [0, (1)]

    uint32_t    bDrawLines;             // [i] [(0), 1] draw boundary lines
    uint32_t    nLineThickness;         // [i] [1, 16] line thickness
    uint32_t    nLineColor;             // [i] [0, 0xFFFFFF] line r-g-b color, 0xFFFFFF means white

    uint32_t    nIsSmile;               // [o] [0, 1] 1:smile
    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_smld_cfg;


/* AI hand gesture detect */
#define RKXCAM_HDGST_MAX_HAND_NUM              32   // max hands supported.
typedef struct _rkxcam_hdgst_cfg
{
    uint32_t    bEnableHDGST;           // [i] [0, (1)]

    uint32_t    bDrawLines;             // [i] [(0), 1] draw boundary lines
    uint32_t    nLineThickness;         // [i] [1, 16] line thickness
    uint32_t    nLineColor;             // [i] [0, 0xFFFFFF] line r-g-b color, 0xFFFFFF means white

    uint32_t    nHandNum;               // [o] [0, 32] hands number, max 32
    rkxcam_rect aHandRect[RKXCAM_HDGST_MAX_HAND_NUM];          	 // [o] hands rectangles, rkxcam_rect
    uint32_t    aHandGsture[RKXCAM_HDGST_MAX_HAND_NUM];          // [o] hands gsture
    uint32_t    aReservedData[1];       // reserved for future use
} rkxcam_hdgst_cfg;

/**
 * @Function: rkxcam_init()
 * @Descrptn: rkxcam_context initialization, create a rkxcam_context instance.
 * @Params:
 *      rkxcam_context *pCtxPtr - a pointer of the xcam handle of context
 *      rkxcam_init_params *pInitParam - a pointer of the API initialization parameters
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_init(rkxcam_context *pCtxPtr, rkxcam_init_params *pInitParam);

/**
 * @Function: rkxcam_proc()
 * @Descrptn: call a rkxcam_context instance to execute RKXCAM
 * @Params:
 *      rkxcam_context ctx - the xcam handle of context
 *      rkxcam_proc_params *pProcParam - a pointer of the API execution parameters
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_proc(rkxcam_context ctx, rkxcam_proc_params *pProcParam);

/**
 * @Function: rkxcam_deinit()
 * @Descrptn: release rkxcam_context resource created by rkxcam_init().
 * @Params:
 *      rkxcam_context ctx - the xcam handle of context
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_deinit(rkxcam_context ctx);

/**
 * @Function: rkxcam_query()
 * @Descrptn: query the information about image, buffer or others.
 * @Params:
 *      rkxcam_context ctx - the xcam handle of context
 *      rkxcam_query_cmd cmd - the query command, see rkxcam_query_cmd
 *      size_t size - the buffer size of retuned information
 *      void *info - the buffer pointer of retuned information value
 * @Return: error code, 0 indicates everything is ok.
 * @Detail: the detail explanation of the arguments lists below:
 *  |       Query Command               |   Need A Context  |   Return Type     |
 *  | --------------------------------- | ----------------- | ----------------- |
 *  | RKXCAM_QUERY_SDK_VERSION            |       no          | rkxcam_version_info |
 *  | RKXCAM_QUERY_PERF_INFO              |       YES         | rkxcam_perf_info    |
 *  | RKXCAM_QUERY_MODULES_SUPPORT        |       YES         | rkxcam_module_info  |
 *  | RKXCAM_QUERY_MODULES_ROI_SUPPORT    |       YES         | rkxcam_module_info  |
 *  | RKXCAM_QUERY_IMG_RES_CHANGE_SUPPORT |       no          | uint32_t          |
 *  | RKXCAM_QUERY_IMG_FMT_CHANGE_SUPPORT |       no          | uint32_t          |
 *  | RKXCAM_QUERY_IMG_FMT_INPUT_SUPPORT  |       no          | rkxcam_imgfmt_info  |
 *  | RKXCAM_QUERY_IMG_FMT_OUTPUT_SUPPORT |       no          | rkxcam_imgfmt_info  |
 *  | RKXCAM_QUERY_IMG_COLOR_SPACE_SUPPORT|       no          | rkxcam_clrspc_info  |
 *  | RKXCAM_QUERY_IMG_BUF_INFO           |       no          | rkxcam_imgbuf_info  |
 *  | RKXCAM_QUERY_IMG_ALIGNMENT_OCL      |       YES         | uint32_t          |
 *  | RKXCAM_QUERY_BUF_ALIGNMENT_OCL      |       YES         | uint32_t          |
 *  | RKXCAM_QUERY_RKNN_SUPPORT           |       YES         | uint32_t          |
 *  | RKXCAM_QUERY_MEAN_LUMA_OUTPUT       |       YES         | int32_t           |
 *  | RKXCAM_QUERY_LAST_ERRORS            |       YES         | reserved          |
 */
int rkxcam_query(rkxcam_context ctx, rkxcam_query_cmd cmd, size_t size, void *info);

/**
 * @Function: rkxcam_set_loglevel()
 * @Descrptn: set the log level for a xcam context
 * @Params:
 *      rkxcam_context ctx - the xcam handle of context, could be 0 for all rkxcam_context
 *      int logLevel - the log level, valid range: {0-OFF, 1-FATAL, 2-ERROR, 3-WARNING, 4-INFO}
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_set_loglevel(rkxcam_context ctx, int logLevel);

/**
 * @Function: rkxcam_set_cache_path()
 * @Descrptn: set the cache data path, for fast initilization, RKNN model etc.
 *      Call this function before rkxcam_init().
 * @Params:
 *      rkxcam_context ctx - set to NULL before calling rkxcam_init()
 *      const char *pPath - the folder path, ends with '/'
 *      int target - bitfield, 1 for Ocl caches, 2 for RKNN models, 4 for license path, 8 for librga path, 0 for all
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_set_cache_path(rkxcam_context ctx, const char *pPath, int target);

/**
 * @Function: rkxcam_clear_caches()
 * @Descrptn: clear the old IO buffer caches, used when the input/output buffers are changed.
 * @Params:
 *      rkxcam_context ctx - the xcam handle of context
 *      int flag - bitfield, set to 1 for now
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_clear_caches(rkxcam_context ctx, int flag);

/**
 * @Function: rkxcam_set_default_cfg()
 * @Descrptn: set a specified module configuration to default values.
 * @Params:
 *      void *pModuleConfig - the target configuration of the specified module
 *      rkxcam_module module - the specified module
 * @Return: error code, 0 indicates everything is ok.
 */
int rkxcam_set_default_cfg(void *pModuleConfig, rkxcam_module module);

/**
 * @Function: rkxcam_get_default_cfg()
 * @Descrptn: get the specified module configuration pointer.
 * @Params:
 *      rkxcam_context ctx - the xcam handle of context
 *      int pipeOrder - the module order in the pipeline
 *      int module - see rkxcam_module
 * @Return: void * - the specified module configuration pointer, NULL indicates error happened.
 */
void *rkxcam_get_default_cfg(rkxcam_context ctx, int pipeOrder, int module);

// /**
//  * @Function: rkxcam_set_inputs() / rkxcam_set_outputs()
//  * @Descrptn: for multi-input/output modules like AI_MEMC
//  * @Params:
//  *      rkxcam_context ctx - the xcam handle of context
//  *      rkxcam_imgbuf_info *pInputBufs - the input/output buffers' info
//  *      int num - number of input/output buffers
//  * @Return: error code, 0 indicates everything is ok.
//  */
// int rkxcam_set_inputs(rkxcam_context ctx, rkxcam_imgbuf_info *pInputBufs, int num);
// int rkxcam_set_outputs(rkxcam_context ctx, rkxcam_imgbuf_info *pOutputBufs, int num);

/**
 * @Function: rkxcam_set_target_platform()
 * @Descrptn: set the target platform, such as "rk3568", "RK3576", "rk3588[s]", "RK3399[pro]" etc.
 *      Call this function before rkxcam_init() to set the target platform.
 * @Params:
 *      const char *pPlatformName - the target platform name, case insensitive
 * @Return: error code, 0 indicates everything is ok.
*/
int rkxcam_set_target_platform(const char *pPlatformName); /* Deprecated */


#ifdef __cplusplus
}
#endif


#endif // __RKXCAM_API_H_
