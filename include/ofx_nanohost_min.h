#pragma once

#include <cstddef>
#include <cstdint>

typedef void* OfxPropertySetHandle;
typedef void* OfxImageEffectHandle;
typedef void* OfxParamSetHandle;
typedef void* OfxParamHandle;
typedef int OfxStatus;

#define kOfxStatOK 0
#define kOfxStatFailed 1
#define kOfxStatErrFatal 2
#define kOfxStatErrUnknown 3
#define kOfxStatErrMissingHostFeature 4
#define kOfxStatReplyDefault 14

#define kOfxActionLoad "OfxActionLoad"
#define kOfxActionUnload "OfxActionUnload"
#define kOfxActionDescribe "OfxActionDescribe"
#define kOfxActionCreateInstance "OfxActionCreateInstance"
#define kOfxActionDestroyInstance "OfxActionDestroyInstance"
#define kOfxActionInstanceChanged "OfxActionInstanceChanged"

#define kOfxImageEffectActionDescribeInContext "OfxImageEffectActionDescribeInContext"
#define kOfxImageEffectActionRender "OfxImageEffectActionRender"

#define kOfxTypeParameter "OfxTypeParameter"
#define kOfxTypeImage "OfxTypeImage"
#define kOfxChangeUserEdited "OfxChangeUserEdited"

#define kOfxPropName "OfxPropName"
#define kOfxPropLabel "OfxPropLabel"
#define kOfxPropVersion "OfxPropVersion"
#define kOfxPropType "OfxPropType"
#define kOfxPropChangeReason "OfxPropChangeReason"
#define kOfxPropTime "OfxPropTime"

#define kOfxImageEffectPropContext "OfxImageEffectPropContext"
#define kOfxImageEffectContextFilter "OfxImageEffectContextFilter"
#define kOfxImageEffectPropRenderScale "OfxImageEffectPropRenderScale"
#define kOfxImageEffectPropRenderWindow "OfxImageEffectPropRenderWindow"
#define kOfxImageEffectPropFieldToRender "OfxImageEffectPropFieldToRender"
#define kOfxImageEffectPropSupportsTiles "OfxImageEffectPropSupportsTiles"
#define kOfxImageEffectPropSupportsMultiResolution "OfxImageEffectPropSupportsMultiResolution"
#define kOfxImageEffectPropTemporalClipAccess "OfxImageEffectPropTemporalClipAccess"
#define kOfxImageEffectPropSupportsMultipleClipPARs "OfxImageEffectPropSupportsMultipleClipPARs"
#define kOfxImageEffectPropSupportsMultipleClipDepths "OfxImageEffectPropSupportsMultipleClipDepths"
#define kOfxImageEffectPropParamSet "OfxImageEffectPropParamSet"
#define kOfxImageEffectPropPixelDepth "OfxImageEffectPropPixelDepth"
#define kOfxImageEffectPropFrameRange "OfxImageEffectPropFrameRange"
#define kOfxImageEffectPropFrameRate "OfxImageEffectPropFrameRate"

#define kOfxImagePropData "OfxImagePropData"
#define kOfxImagePropBounds "OfxImagePropBounds"
#define kOfxImagePropRegionOfDefinition "OfxImagePropRegionOfDefinition"
#define kOfxImagePropRowBytes "OfxImagePropRowBytes"
#define kOfxImagePropPixelDepth "OfxImagePropPixelDepth"
#define kOfxImagePropComponents "OfxImagePropComponents"
#define kOfxImagePropPixelAspectRatio "OfxImagePropPixelAspectRatio"

#define kOfxImageClipPropFieldOrder "OfxImageClipPropFieldOrder"
#define kOfxImageFieldNone "OfxImageFieldNone"

#define kOfxImageComponentRGBA "OfxImageComponentRGBA"
#define kOfxBitDepthByte "OfxBitDepthByte"

#define kOfxParamPropType "OfxParamPropType"

#define kOfxPropertySuite "OfxPropertySuite"
#define kOfxImageEffectSuite "OfxImageEffectSuite"
#define kOfxParameterSuite "OfxParameterSuite"
#define kOfxMessageSuite "OfxMessageSuite"
#define kOfxMemorySuite "OfxMemorySuite"
#define kOfxMultiThreadSuite "OfxMultiThreadSuite"
#define kOfxProgressSuite "OfxProgressSuite"
#define kOfxDialogSuite "OfxDialogSuite"

struct OfxRectD {
    double x1;
    double y1;
    double x2;
    double y2;
};

struct OfxHost {
    OfxPropertySetHandle host;
    void* (*fetchSuite)(OfxPropertySetHandle host, const char* suiteName, int suiteVersion);
};

typedef OfxStatus (*OfxPluginMainEntry)(
    const char* action,
    const void* handle,
    OfxPropertySetHandle inArgs,
    OfxPropertySetHandle outArgs
);

typedef void (*OfxPluginSetHost)(OfxHost* host);

struct OfxPlugin {
    const char* pluginApi;
    int apiVersion;
    const char* pluginIdentifier;
    unsigned int pluginVersionMajor;
    unsigned int pluginVersionMinor;
    OfxPluginSetHost setHost;
    OfxPluginMainEntry mainEntry;
};

typedef int (*OfxGetNumberOfPluginsProc)();
typedef OfxPlugin* (*OfxGetPluginProc)(int nth);

struct OfxPropertySuiteV1 {
    OfxStatus (*propSetPointer)(OfxPropertySetHandle, const char*, int, void*);
    OfxStatus (*propSetString)(OfxPropertySetHandle, const char*, int, const char*);
    OfxStatus (*propSetDouble)(OfxPropertySetHandle, const char*, int, double);
    OfxStatus (*propSetInt)(OfxPropertySetHandle, const char*, int, int);
    OfxStatus (*propSetPointerN)(OfxPropertySetHandle, const char*, int, void**);
    OfxStatus (*propSetStringN)(OfxPropertySetHandle, const char*, int, const char**);
    OfxStatus (*propSetDoubleN)(OfxPropertySetHandle, const char*, int, double*);
    OfxStatus (*propSetIntN)(OfxPropertySetHandle, const char*, int, int*);
    OfxStatus (*propGetPointer)(OfxPropertySetHandle, const char*, int, void**);
    OfxStatus (*propGetString)(OfxPropertySetHandle, const char*, int, char**);
    OfxStatus (*propGetDouble)(OfxPropertySetHandle, const char*, int, double*);
    OfxStatus (*propGetInt)(OfxPropertySetHandle, const char*, int, int*);
    OfxStatus (*propGetPointerN)(OfxPropertySetHandle, const char*, int, void**);
    OfxStatus (*propGetStringN)(OfxPropertySetHandle, const char*, int, char**);
    OfxStatus (*propGetDoubleN)(OfxPropertySetHandle, const char*, int, double*);
    OfxStatus (*propGetIntN)(OfxPropertySetHandle, const char*, int, int*);
    OfxStatus (*propReset)(OfxPropertySetHandle, const char*);
    OfxStatus (*propGetDimension)(OfxPropertySetHandle, const char*, int*);
};

struct OfxImageEffectSuiteV1 {
    OfxStatus (*getPropertySet)(OfxImageEffectHandle, OfxPropertySetHandle*);
    OfxStatus (*getParamSet)(OfxImageEffectHandle, OfxParamSetHandle*);
    OfxStatus (*clipDefine)(OfxImageEffectHandle, const char*, OfxPropertySetHandle*);
    OfxStatus (*clipGetHandle)(OfxImageEffectHandle, const char*, void**, OfxPropertySetHandle*);
    OfxStatus (*clipGetPropertySet)(void*, OfxPropertySetHandle*);
    OfxStatus (*clipGetImage)(void*, double, const void*, OfxPropertySetHandle*);
    OfxStatus (*clipReleaseImage)(OfxPropertySetHandle);
    OfxStatus (*clipGetRegionOfDefinition)(void*, double, const double[2], OfxRectD*);
    int (*abort)(OfxImageEffectHandle);
    OfxStatus (*imageMemoryAlloc)(OfxImageEffectHandle, size_t, void**);
    OfxStatus (*imageMemoryFree)(void*);
    OfxStatus (*imageMemoryLock)(void*, void**);
    OfxStatus (*imageMemoryUnlock)(void*);
};

struct OfxParameterSuiteV1 {
    OfxStatus (*paramDefine)(OfxParamSetHandle, const char*, const char*, OfxPropertySetHandle*);
    OfxStatus (*paramGetHandle)(OfxParamSetHandle, const char*, OfxParamHandle*, OfxPropertySetHandle*);
    OfxStatus (*paramSetGetPropertySet)(OfxParamSetHandle, OfxPropertySetHandle*);
    OfxStatus (*paramGetPropertySet)(OfxParamHandle, OfxPropertySetHandle*);
    OfxStatus (*paramGetValue)(OfxParamHandle, ...);
    OfxStatus (*paramGetValueAtTime)(OfxParamHandle, double, ...);
    OfxStatus (*paramGetDerivative)(OfxParamHandle, double, ...);
    OfxStatus (*paramGetIntegral)(OfxParamHandle, double, double, ...);
    OfxStatus (*paramSetValue)(OfxParamHandle, ...);
    OfxStatus (*paramSetValueAtTime)(OfxParamHandle, double, ...);
    OfxStatus (*paramGetNumKeys)(OfxParamHandle, unsigned int*);
    OfxStatus (*paramGetKeyTime)(OfxParamHandle, int, double*);
    OfxStatus (*paramGetKeyIndex)(OfxParamHandle, double, int, int*);
    OfxStatus (*paramDeleteKey)(OfxParamHandle, double);
    OfxStatus (*paramDeleteAllKeys)(OfxParamHandle);
    OfxStatus (*paramCopy)(OfxParamHandle, OfxParamHandle, double, const void*);
    OfxStatus (*paramEditBegin)(OfxParamSetHandle, const char*);
    OfxStatus (*paramEditEnd)(OfxParamSetHandle);
};

struct OfxMessageSuiteV1 {
    OfxStatus (*message)(void*, const char*, const char*, const char*, ...);
    OfxStatus (*setPersistentMessage)(void*, const char*, const char*, const char*, ...);
    OfxStatus (*clearPersistentMessage)(void*);
};

struct OfxMemorySuiteV1 {
    OfxStatus (*memoryAlloc)(void*, size_t, void**);
    OfxStatus (*memoryFree)(void*);
};

struct OfxMultiThreadSuiteV1 {
    OfxStatus (*multiThread)(void (*)(unsigned int, unsigned int, void*), unsigned int, void*);
    OfxStatus (*multiThreadNumCPUs)(unsigned int*);
    OfxStatus (*multiThreadIndex)(unsigned int*);
    int (*multiThreadIsSpawnedThread)();
    OfxStatus (*mutexCreate)(void**, int);
    OfxStatus (*mutexDestroy)(void*);
    OfxStatus (*mutexLock)(void*);
    OfxStatus (*mutexUnLock)(void*);
    OfxStatus (*mutexTryLock)(void*);
};

struct OfxProgressSuiteV1 {
    OfxStatus (*progressStart)(void*, const char*);
    OfxStatus (*progressUpdate)(void*, double);
    OfxStatus (*progressEnd)(void*);
};
