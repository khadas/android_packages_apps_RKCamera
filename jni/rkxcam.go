package librkxcam

import (
    "android/soong/android"
    "android/soong/cc"
    "fmt"
    "strings"
)

var SUPPORT_TARGET_PLATFORM = [...]string{
    "rk3588",
    "rk3576",
}

func init() {
    fmt.Println("librkxcam want to conditional Compile")
    android.RegisterModuleType("cc_librkxcam_prebuilt_library_shared", LibrkxcamFactory)
}

func LibrkxcamFactory() (android.Module) {
    module := cc.PrebuiltSharedLibraryFactory()
    android.AddLoadHook(module, LibrkxcamPrebuiltLibrary)
    return module
}

func LibrkxcamPrebuiltLibrary(ctx android.LoadHookContext) {

    type props struct {
        Multilib struct {
            Lib64 struct {
                Srcs []string
            }
            Lib32 struct {
                Srcs []string
            }
        }
    }
    p := &props{}

    p.Multilib.Lib64.Srcs = getLibrkxcamLibrary(ctx, "arm64-v8a")
    p.Multilib.Lib32.Srcs = getLibrkxcamLibrary(ctx, "armeabi-v7a")
    ctx.AppendProperties(p)
}

func checkEnabled(ctx android.LoadHookContext) (string) {
    var soc string = getTargetSoc(ctx)
    for i := 0; i < len(SUPPORT_TARGET_PLATFORM); i++ {
        if (strings.EqualFold(SUPPORT_TARGET_PLATFORM[i], soc)) {
            fmt.Println("librkxcam enabled on " + soc)
            return SUPPORT_TARGET_PLATFORM[i]
        }
    }
    fmt.Println("librkxcam disabled on " + soc)
    return "rk3576"
}

func getLibrkxcamLibrary(ctx android.LoadHookContext, arch string) ([]string) {
    var src []string
    var prefix string = checkEnabled(ctx)

    src = append(src, "libs/" + arch + "/" + prefix + "/librkxcam.so")

    return src
}

func getTargetSoc(ctx android.LoadHookContext) (string) {
    var target_board_platform string = ctx.Config().VendorConfig("core_rockchip").String("platform")
    return target_board_platform
}
