#include "ofx_nanohost_min.h"

#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <vector>
#include <thread>

static constexpr int kFrameWidth = 640;
static constexpr int kFrameHeight = 480;
static constexpr int kClipLength = 1000;
static constexpr int kChannels = 4;
static constexpr int kBytesPerChannel = 1;
static constexpr int kRowBytes = kFrameWidth * kChannels * kBytesPerChannel;

struct PropValue {
    std::vector<void*> pointers;
    std::vector<std::string> strings;
    std::vector<double> doubles;
    std::vector<int> ints;
};

struct PropSet {
    std::map<std::string, PropValue> values;
};

struct Param {
    std::string name;
    std::string type;
    PropSet props;
};

struct ParamSet {
    PropSet props;
    std::map<std::string, std::unique_ptr<Param>> params;
};

struct Clip {
    std::string name;
    PropSet props;
};

struct Image {
    PropSet props;
    std::vector<unsigned char> pixels;
};

struct Effect {
    PropSet props;
    ParamSet paramSet;
    std::map<std::string, std::unique_ptr<Clip>> clips;
};

static PropSet* asProps(OfxPropertySetHandle handle)
{
    return reinterpret_cast<PropSet*>(handle);
}

static Effect* asEffect(OfxImageEffectHandle handle)
{
    return reinterpret_cast<Effect*>(handle);
}

static ParamSet* asParamSet(OfxParamSetHandle handle)
{
    return reinterpret_cast<ParamSet*>(handle);
}

static Param* asParam(OfxParamHandle handle)
{
    return reinterpret_cast<Param*>(handle);
}

static PropSet* newProps()
{
    return new PropSet();
}

template <typename T>
static void ensureIndex(std::vector<T>& values, int index)
{
    if (index >= 0 && static_cast<int>(values.size()) <= index) {
        values.resize(index + 1);
    }
}

static OfxStatus propSetPointer(OfxPropertySetHandle handle, const char* property, int index, void* value)
{
    if (!handle || !property) return kOfxStatFailed;

    auto* props = asProps(handle);
    ensureIndex(props->values[property].pointers, index);
    props->values[property].pointers[index] = value;

    return kOfxStatOK;
}

static OfxStatus propSetString(OfxPropertySetHandle handle, const char* property, int index, const char* value)
{
    if (!handle || !property) return kOfxStatFailed;

    auto* props = asProps(handle);
    ensureIndex(props->values[property].strings, index);
    props->values[property].strings[index] = value ? value : "";

    return kOfxStatOK;
}

static OfxStatus propSetDouble(OfxPropertySetHandle handle, const char* property, int index, double value)
{
    if (!handle || !property) return kOfxStatFailed;

    auto* props = asProps(handle);
    ensureIndex(props->values[property].doubles, index);
    props->values[property].doubles[index] = value;

    return kOfxStatOK;
}

static OfxStatus propSetInt(OfxPropertySetHandle handle, const char* property, int index, int value)
{
    if (!handle || !property) return kOfxStatFailed;

    auto* props = asProps(handle);
    ensureIndex(props->values[property].ints, index);
    props->values[property].ints[index] = value;

    return kOfxStatOK;
}

static OfxStatus propSetPointerN(OfxPropertySetHandle handle, const char* property, int count, void** values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        propSetPointer(handle, property, i, values[i]);
    }

    return kOfxStatOK;
}

static OfxStatus propSetStringN(OfxPropertySetHandle handle, const char* property, int count, const char** values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        propSetString(handle, property, i, values[i]);
    }

    return kOfxStatOK;
}

static OfxStatus propSetDoubleN(OfxPropertySetHandle handle, const char* property, int count, double* values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        propSetDouble(handle, property, i, values[i]);
    }

    return kOfxStatOK;
}

static OfxStatus propSetIntN(OfxPropertySetHandle handle, const char* property, int count, int* values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        propSetInt(handle, property, i, values[i]);
    }

    return kOfxStatOK;
}

static OfxStatus propGetPointer(OfxPropertySetHandle handle, const char* property, int index, void** value)
{
    std::cerr << "[nanohost] propGetPointer: " << (property ? property : "<null>") << "[" << index << "]\n";

    if (!handle || !property || !value) return kOfxStatFailed;

    auto* props = asProps(handle);
    auto it = props->values.find(property);

    if (it == props->values.end()) return kOfxStatFailed;
    if (index < 0 || index >= static_cast<int>(it->second.pointers.size())) return kOfxStatFailed;

    *value = it->second.pointers[index];

    return kOfxStatOK;
}

static OfxStatus propGetString(OfxPropertySetHandle handle, const char* property, int index, char** value)
{
    std::cerr << "[nanohost] propGetString: " << (property ? property : "<null>") << "[" << index << "]\n";

    if (!handle || !property || !value) return kOfxStatFailed;

    auto* props = asProps(handle);
    auto it = props->values.find(property);

    if (it == props->values.end()) return kOfxStatFailed;
    if (index < 0 || index >= static_cast<int>(it->second.strings.size())) return kOfxStatFailed;

    *value = const_cast<char*>(it->second.strings[index].c_str());

    return kOfxStatOK;
}

static OfxStatus propGetDouble(OfxPropertySetHandle handle, const char* property, int index, double* value)
{
    std::cerr << "[nanohost] propGetDouble: " << (property ? property : "<null>") << "[" << index << "]\n";

    if (!handle || !property || !value) return kOfxStatFailed;

    auto* props = asProps(handle);
    auto it = props->values.find(property);

    if (it == props->values.end()) return kOfxStatFailed;
    if (index < 0 || index >= static_cast<int>(it->second.doubles.size())) return kOfxStatFailed;

    *value = it->second.doubles[index];

    return kOfxStatOK;
}

static OfxStatus propGetInt(OfxPropertySetHandle handle, const char* property, int index, int* value)
{
    std::cerr << "[nanohost] propGetInt: " << (property ? property : "<null>") << "[" << index << "]\n";

    if (!handle || !property || !value) return kOfxStatFailed;

    auto* props = asProps(handle);
    auto it = props->values.find(property);

    if (it == props->values.end()) return kOfxStatFailed;
    if (index < 0 || index >= static_cast<int>(it->second.ints.size())) return kOfxStatFailed;

    *value = it->second.ints[index];

    return kOfxStatOK;
}

static OfxStatus propGetPointerN(OfxPropertySetHandle handle, const char* property, int count, void** values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        if (propGetPointer(handle, property, i, &values[i]) != kOfxStatOK) return kOfxStatFailed;
    }

    return kOfxStatOK;
}

static OfxStatus propGetStringN(OfxPropertySetHandle handle, const char* property, int count, char** values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        if (propGetString(handle, property, i, &values[i]) != kOfxStatOK) return kOfxStatFailed;
    }

    return kOfxStatOK;
}

static OfxStatus propGetDoubleN(OfxPropertySetHandle handle, const char* property, int count, double* values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        if (propGetDouble(handle, property, i, &values[i]) != kOfxStatOK) return kOfxStatFailed;
    }

    return kOfxStatOK;
}

static OfxStatus propGetIntN(OfxPropertySetHandle handle, const char* property, int count, int* values)
{
    if (!values) return kOfxStatFailed;

    for (int i = 0; i < count; ++i) {
        if (propGetInt(handle, property, i, &values[i]) != kOfxStatOK) return kOfxStatFailed;
    }

    return kOfxStatOK;
}

static OfxStatus propReset(OfxPropertySetHandle handle, const char* property)
{
    if (!handle || !property) return kOfxStatFailed;

    asProps(handle)->values.erase(property);

    return kOfxStatOK;
}

static OfxStatus propGetDimension(OfxPropertySetHandle handle, const char* property, int* count)
{
    std::cerr << "[nanohost] propGetDimension: " << (property ? property : "<null>") << "\n";

    if (!handle || !property || !count) return kOfxStatFailed;

    auto* props = asProps(handle);
    auto it = props->values.find(property);

    if (it == props->values.end()) {
        *count = 0;
        return kOfxStatFailed;
    }

    *count = static_cast<int>(
        std::max({
            it->second.pointers.size(),
            it->second.strings.size(),
            it->second.doubles.size(),
            it->second.ints.size()
        })
    );

    return kOfxStatOK;
}

static void setFrameRange(PropSet* props)
{
    double frameRange[2] = {0.0, static_cast<double>(kClipLength)};

    propSetDoubleN(
        props,
        kOfxImageEffectPropFrameRange,
        2,
        frameRange
    );

    propSetDouble(
        props,
        kOfxImageEffectPropFrameRate,
        0,
        24.0
    );
}

static void setCommonEffectProps(PropSet* props)
{
    propSetInt(props, kOfxImageEffectPropSupportsTiles, 0, 0);
    propSetInt(props, kOfxImageEffectPropSupportsMultiResolution, 0, 1);
    propSetInt(props, kOfxImageEffectPropTemporalClipAccess, 0, 1);
    propSetInt(props, kOfxImageEffectPropSupportsMultipleClipPARs, 0, 1);
    propSetInt(props, kOfxImageEffectPropSupportsMultipleClipDepths, 0, 1);

    propSetString(props, kOfxImageEffectPropPixelDepth, 0, kOfxBitDepthByte);

    setFrameRange(props);
}

static void setCommonClipProps(Clip* clip)
{
    propSetString(&clip->props, kOfxPropName, 0, clip->name.c_str());
    propSetString(&clip->props, kOfxImagePropComponents, 0, kOfxImageComponentRGBA);
    propSetString(&clip->props, kOfxImagePropPixelDepth, 0, kOfxBitDepthByte);
    propSetString(&clip->props, kOfxImageEffectPropPixelDepth, 0, kOfxBitDepthByte);
    propSetString(&clip->props, kOfxImageClipPropFieldOrder, 0, kOfxImageFieldNone);
    propSetDouble(&clip->props, kOfxImagePropPixelAspectRatio, 0, 1.0);

    setFrameRange(&clip->props);
}

static OfxStatus imgGetPropertySet(OfxImageEffectHandle imageEffect, OfxPropertySetHandle* propHandle)
{
    if (!imageEffect || !propHandle) return kOfxStatFailed;

    *propHandle = &asEffect(imageEffect)->props;

    return kOfxStatOK;
}

static OfxStatus imgGetParamSet(OfxImageEffectHandle imageEffect, OfxParamSetHandle* paramSet)
{
    if (!imageEffect || !paramSet) return kOfxStatFailed;

    *paramSet = &asEffect(imageEffect)->paramSet;

    return kOfxStatOK;
}

static OfxStatus clipDefine(OfxImageEffectHandle imageEffect, const char* name, OfxPropertySetHandle* propertySet)
{
    if (!imageEffect || !name) return kOfxStatFailed;

    auto* effect = asEffect(imageEffect);
    auto clip = std::make_unique<Clip>();

    clip->name = name;
    setCommonClipProps(clip.get());

    Clip* clipPtr = clip.get();
    effect->clips[clip->name] = std::move(clip);

    if (propertySet) {
        *propertySet = &clipPtr->props;
    }

    std::cerr << "[nanohost] clipDefine: " << clipPtr->name << "\n";

    return kOfxStatOK;
}

static OfxStatus clipGetHandle(
    OfxImageEffectHandle imageEffect,
    const char* name,
    void** clipHandle,
    OfxPropertySetHandle* propertySet)
{
    if (!imageEffect || !name) return kOfxStatFailed;

    auto* effect = asEffect(imageEffect);
    auto it = effect->clips.find(name);

    if (it == effect->clips.end()) {
        std::cerr << "[nanohost] clipGetHandle missing: " << name << "\n";
        return kOfxStatFailed;
    }

    Clip* clip = it->second.get();

    if (clipHandle) {
        *clipHandle = clip;
    }

    if (propertySet) {
        *propertySet = &clip->props;
    }

    std::cerr << "[nanohost] clipGetHandle: " << name << "\n";

    return kOfxStatOK;
}

static OfxStatus clipGetPropertySet(void* clip, OfxPropertySetHandle* propHandle)
{
    if (!clip || !propHandle) return kOfxStatFailed;

    *propHandle = &reinterpret_cast<Clip*>(clip)->props;

    return kOfxStatOK;
}

static void fillNoiseFrame(Image* image, int frameNumber)
{
    std::mt19937 rng(static_cast<std::mt19937::result_type>(frameNumber));
    std::uniform_int_distribution<int> dist(0, 255);

    image->pixels.resize(kFrameHeight * kRowBytes);

    for (int y = 0; y < kFrameHeight; ++y) {
        unsigned char* row = image->pixels.data() + y * kRowBytes;

        for (int x = 0; x < kFrameWidth; ++x) {
            row[x * 4 + 0] = static_cast<unsigned char>(dist(rng));
            row[x * 4 + 1] = static_cast<unsigned char>(dist(rng));
            row[x * 4 + 2] = static_cast<unsigned char>(dist(rng));
            row[x * 4 + 3] = 255;
        }
    }
}

static OfxStatus clipGetImage(
    void* clipHandle,
    double time,
    const void* region,
    OfxPropertySetHandle* imageHandle)
{
    if (!clipHandle || !imageHandle) return kOfxStatFailed;

    auto* clip = reinterpret_cast<Clip*>(clipHandle);
    int frameNumber = std::clamp(static_cast<int>(time), 0, kClipLength - 1);

    auto* image = new Image();
    fillNoiseFrame(image, frameNumber);

    propSetString(&image->props, kOfxPropType, 0, kOfxTypeImage);
    propSetPointer(&image->props, kOfxImagePropData, 0, image->pixels.data());

    int bounds[4] = {0, 0, kFrameWidth, kFrameHeight};

    propSetIntN(&image->props, kOfxImagePropBounds, 4, bounds);
    propSetIntN(&image->props, kOfxImagePropRegionOfDefinition, 4, bounds);
    propSetInt(&image->props, kOfxImagePropRowBytes, 0, kRowBytes);
    propSetString(&image->props, kOfxImagePropPixelDepth, 0, kOfxBitDepthByte);
    propSetString(&image->props, kOfxImageEffectPropPixelDepth, 0, kOfxBitDepthByte);
    propSetString(&image->props, kOfxImagePropComponents, 0, kOfxImageComponentRGBA);
    propSetString(&image->props, kOfxImageClipPropFieldOrder, 0, kOfxImageFieldNone);
    propSetDouble(&image->props, kOfxImagePropPixelAspectRatio, 0, 1.0);

    *imageHandle = &image->props;

    std::cerr
        << "[nanohost] clipGetImage: "
        << clip->name
        << " time="
        << time
        << " frame="
        << frameNumber
        << " region="
        << region
        << " image="
        << image
        << "\n";

    return kOfxStatOK;
}

static OfxStatus clipReleaseImage(OfxPropertySetHandle imageHandle)
{
    std::cerr << "[nanohost] clipReleaseImage: " << imageHandle << "\n";

    // Intentional leak for early ABI experiments.
    return kOfxStatOK;
}

static OfxStatus clipGetRegionOfDefinition(void*, double, const double[2], OfxRectD* bounds)
{
    if (!bounds) return kOfxStatFailed;

    bounds->x1 = 0.0;
    bounds->y1 = 0.0;
    bounds->x2 = static_cast<double>(kFrameWidth);
    bounds->y2 = static_cast<double>(kFrameHeight);

    std::cerr << "[nanohost] clipGetRegionOfDefinition\n";

    return kOfxStatOK;
}

static int imgAbort(OfxImageEffectHandle)
{
    return 0;
}

static OfxStatus imageMemoryAlloc(OfxImageEffectHandle, size_t nBytes, void** memoryHandle)
{
    if (!memoryHandle) return kOfxStatFailed;

    *memoryHandle = std::malloc(nBytes);

    return *memoryHandle ? kOfxStatOK : kOfxStatFailed;
}

static OfxStatus imageMemoryFree(void* memoryHandle)
{
    std::free(memoryHandle);
    return kOfxStatOK;
}

static OfxStatus imageMemoryLock(void* memoryHandle, void** returnedPtr)
{
    if (!returnedPtr) return kOfxStatFailed;

    *returnedPtr = memoryHandle;

    return kOfxStatOK;
}

static OfxStatus imageMemoryUnlock(void*)
{
    return kOfxStatOK;
}

static OfxStatus paramDefine(
    OfxParamSetHandle paramSetHandle,
    const char* paramType,
    const char* name,
    OfxPropertySetHandle* propertySet)
{
    if (!paramSetHandle || !paramType || !name) return kOfxStatFailed;

    auto* paramSet = asParamSet(paramSetHandle);
    auto param = std::make_unique<Param>();

    param->name = name;
    param->type = paramType;

    propSetString(&param->props, kOfxPropName, 0, param->name.c_str());
    propSetString(&param->props, kOfxParamPropType, 0, param->type.c_str());

    if (propertySet) {
        *propertySet = &param->props;
    }

    paramSet->params[param->name] = std::move(param);

    std::cerr << "[nanohost] paramDefine: " << name << " type=" << paramType << "\n";

    return kOfxStatOK;
}

static OfxStatus paramGetHandle(
    OfxParamSetHandle paramSetHandle,
    const char* name,
    OfxParamHandle* param,
    OfxPropertySetHandle* propertySet)
{
    if (!paramSetHandle || !name) return kOfxStatFailed;

    auto* paramSet = asParamSet(paramSetHandle);
    auto it = paramSet->params.find(name);

    if (it == paramSet->params.end()) {
        std::cerr << "[nanohost] paramGetHandle missing: " << name << "\n";
        return kOfxStatFailed;
    }

    if (param) {
        *param = it->second.get();
    }

    if (propertySet) {
        *propertySet = &it->second->props;
    }

    return kOfxStatOK;
}

static OfxStatus paramSetGetPropertySet(OfxParamSetHandle paramSetHandle, OfxPropertySetHandle* propHandle)
{
    if (!paramSetHandle || !propHandle) return kOfxStatFailed;

    *propHandle = &asParamSet(paramSetHandle)->props;

    return kOfxStatOK;
}

static OfxStatus paramGetPropertySet(OfxParamHandle param, OfxPropertySetHandle* propHandle)
{
    if (!param || !propHandle) return kOfxStatFailed;

    *propHandle = &asParam(param)->props;

    return kOfxStatOK;
}

static OfxStatus paramUnsupported(...)
{
    std::cerr << "[nanohost] paramUnsupported called\n";
    return kOfxStatReplyDefault;
}

static OfxStatus paramEditBegin(OfxParamSetHandle, const char* name)
{
    std::cerr << "[nanohost] paramEditBegin: " << (name ? name : "") << "\n";
    return kOfxStatOK;
}

static OfxStatus paramEditEnd(OfxParamSetHandle)
{
    std::cerr << "[nanohost] paramEditEnd\n";
    return kOfxStatOK;
}

static OfxStatus messageFn(void*, const char* messageType, const char* messageId, const char* format, ...)
{
    std::cerr
        << "[nanohost message] "
        << (messageType ? messageType : "")
        << " "
        << (messageId ? messageId : "")
        << " ";

    if (format) {
        va_list args;
        va_start(args, format);
        vfprintf(stderr, format, args);
        va_end(args);
    }

    std::cerr << "\n";

    return kOfxStatOK;
}

static OfxStatus clearPersistentMessage(void*)
{
    return kOfxStatOK;
}

static OfxStatus memoryAlloc(void*, size_t nBytes, void** allocatedData)
{
    if (!allocatedData) return kOfxStatFailed;

    *allocatedData = std::malloc(nBytes);

    return *allocatedData ? kOfxStatOK : kOfxStatFailed;
}

static OfxStatus memoryFree(void* allocatedData)
{
    std::free(allocatedData);
    return kOfxStatOK;
}

static OfxStatus multiThread(
    void (*function)(unsigned int, unsigned int, void*),
    unsigned int nThreads,
    void* customArg)
{
    if (!function) return kOfxStatFailed;
    if (nThreads == 0) nThreads = 1;

    for (unsigned int i = 0; i < nThreads; ++i) {
        function(i, nThreads, customArg);
    }

    return kOfxStatOK;
}

static OfxStatus multiThreadNumCPUs(unsigned int* nCPUs)
{
    if (!nCPUs) return kOfxStatFailed;

    *nCPUs = 1;

    return kOfxStatOK;
}

static OfxStatus multiThreadIndex(unsigned int* threadIndex)
{
    if (!threadIndex) return kOfxStatFailed;

    *threadIndex = 0;

    return kOfxStatOK;
}

static int multiThreadIsSpawnedThread()
{
    return 0;
}

static OfxStatus mutexCreate(void** mutex, int)
{
    if (!mutex) return kOfxStatFailed;

    *mutex = new std::mutex();

    return kOfxStatOK;
}

static OfxStatus mutexDestroy(void* mutex)
{
    delete reinterpret_cast<std::mutex*>(mutex);
    return kOfxStatOK;
}

static OfxStatus mutexLock(void* mutex)
{
    if (!mutex) return kOfxStatFailed;

    reinterpret_cast<std::mutex*>(mutex)->lock();

    return kOfxStatOK;
}

static OfxStatus mutexUnLock(void* mutex)
{
    if (!mutex) return kOfxStatFailed;

    reinterpret_cast<std::mutex*>(mutex)->unlock();

    return kOfxStatOK;
}

static OfxStatus mutexTryLock(void* mutex)
{
    if (!mutex) return kOfxStatFailed;

    return reinterpret_cast<std::mutex*>(mutex)->try_lock()
        ? kOfxStatOK
        : kOfxStatFailed;
}

static OfxStatus progressStart(void*, const char* label)
{
    std::cerr << "[nanohost] progressStart: " << (label ? label : "") << "\n";
    return kOfxStatOK;
}

static OfxStatus progressUpdate(void*, double progress)
{
    std::cerr << "[nanohost] progressUpdate: " << progress << "\n";
    return kOfxStatOK;
}

static OfxStatus progressEnd(void*)
{
    std::cerr << "[nanohost] progressEnd\n";
    return kOfxStatOK;
}

static OfxPropertySuiteV1 gPropertySuite = {
    propSetPointer,
    propSetString,
    propSetDouble,
    propSetInt,
    propSetPointerN,
    propSetStringN,
    propSetDoubleN,
    propSetIntN,
    propGetPointer,
    propGetString,
    propGetDouble,
    propGetInt,
    propGetPointerN,
    propGetStringN,
    propGetDoubleN,
    propGetIntN,
    propReset,
    propGetDimension
};

static OfxImageEffectSuiteV1 gImageEffectSuite = {
    imgGetPropertySet,
    imgGetParamSet,
    clipDefine,
    clipGetHandle,
    clipGetPropertySet,
    clipGetImage,
    clipReleaseImage,
    clipGetRegionOfDefinition,
    imgAbort,
    imageMemoryAlloc,
    imageMemoryFree,
    imageMemoryLock,
    imageMemoryUnlock
};

static OfxParameterSuiteV1 gParameterSuite = {
    paramDefine,
    paramGetHandle,
    paramSetGetPropertySet,
    paramGetPropertySet,
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetValue)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetValueAtTime)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetDerivative)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetIntegral)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramSetValue)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramSetValueAtTime)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetNumKeys)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetKeyTime)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramGetKeyIndex)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramDeleteKey)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramDeleteAllKeys)>(paramUnsupported),
    reinterpret_cast<decltype(OfxParameterSuiteV1::paramCopy)>(paramUnsupported),
    paramEditBegin,
    paramEditEnd
};

static OfxMessageSuiteV1 gMessageSuite = {
    messageFn,
    messageFn,
    clearPersistentMessage
};

static OfxMemorySuiteV1 gMemorySuite = {
    memoryAlloc,
    memoryFree
};

static OfxMultiThreadSuiteV1 gThreadSuite = {
    multiThread,
    multiThreadNumCPUs,
    multiThreadIndex,
    multiThreadIsSpawnedThread,
    mutexCreate,
    mutexDestroy,
    mutexLock,
    mutexUnLock,
    mutexTryLock
};

static OfxProgressSuiteV1 gProgressSuite = {
    progressStart,
    progressUpdate,
    progressEnd
};

static void* fetchSuite(OfxPropertySetHandle, const char* suiteName, int suiteVersion)
{
    std::cerr << "[nanohost] fetchSuite: " << (suiteName ? suiteName : "<null>") << " v" << suiteVersion << "\n";

    if (!suiteName) return nullptr;
    if (!std::strcmp(suiteName, kOfxPropertySuite) && suiteVersion == 1) return &gPropertySuite;
    if (!std::strcmp(suiteName, kOfxImageEffectSuite) && suiteVersion == 1) return &gImageEffectSuite;
    if (!std::strcmp(suiteName, kOfxParameterSuite) && suiteVersion == 1) return &gParameterSuite;
    if (!std::strcmp(suiteName, kOfxMessageSuite) && suiteVersion == 1) return &gMessageSuite;
    if (!std::strcmp(suiteName, kOfxMemorySuite) && suiteVersion == 1) return &gMemorySuite;
    if (!std::strcmp(suiteName, kOfxMultiThreadSuite) && suiteVersion == 1) return &gThreadSuite;
    if (!std::strcmp(suiteName, kOfxProgressSuite) && suiteVersion == 1) return &gProgressSuite;

    if (!std::strcmp(suiteName, kOfxDialogSuite) && suiteVersion == 1) {
        std::cerr << "[nanohost] DialogSuite intentionally unsupported\n";
        return nullptr;
    }

    return nullptr;
}

static void dumpParams(ParamSet& paramSet)
{
    std::cerr << "[nanohost] defined params:\n";

    for (const auto& item : paramSet.params) {
        std::cerr << "  " << item.first << " type=" << item.second->type << "\n";
    }
}

static void dumpClips(Effect& effect)
{
    std::cerr << "[nanohost] defined clips:\n";

    for (const auto& item : effect.clips) {
        std::cerr << "  " << item.first << "\n";
    }
}

static OfxStatus call(
    OfxPlugin* plugin,
    const char* action,
    const void* handle,
    OfxPropertySetHandle inArgs,
    OfxPropertySetHandle outArgs)
{
    std::cerr << "[nanohost] action: " << action << "\n";

    OfxStatus status = plugin->mainEntry(action, handle, inArgs, outArgs);

    std::cerr << "[nanohost] status: " << status << "\n";

    return status;
}

static void copyDescriptorToInstance(const Effect& descriptor, Effect& instance)
{
    for (const auto& item : descriptor.paramSet.params) {
        auto param = std::make_unique<Param>();

        param->name = item.second->name;
        param->type = item.second->type;
        param->props = item.second->props;

        instance.paramSet.params[param->name] = std::move(param);
    }

    for (const auto& item : descriptor.clips) {
        auto clip = std::make_unique<Clip>();

        clip->name = item.second->name;
        clip->props = item.second->props;

        instance.clips[clip->name] = std::move(clip);
    }
}

static OfxPropertySetHandle makeRenderArgs(double time)
{
    auto* renderArgs = newProps();

    propSetDouble(renderArgs, kOfxPropTime, 0, time);

    double scale[2] = {1.0, 1.0};
    propSetDoubleN(renderArgs, kOfxImageEffectPropRenderScale, 2, scale);

    int renderWindow[4] = {0, 0, kFrameWidth, kFrameHeight};
    propSetIntN(renderArgs, kOfxImageEffectPropRenderWindow, 4, renderWindow);

    propSetString(renderArgs, kOfxImageEffectPropFieldToRender, 0, kOfxImageFieldNone);

    return renderArgs;
}

static void renderAllFrames(OfxPlugin* plugin, Effect& instance)
{
    std::cerr << "[nanohost] render loop begin: 0.." << (kClipLength - 1) << "\n";

    for (int frame = 0; frame < kClipLength; ++frame) {
        auto* renderArgs = makeRenderArgs(static_cast<double>(frame));

        std::cerr << "[nanohost] render frame: " << frame << "\n";

        OfxStatus status = call(
            plugin,
            kOfxImageEffectActionRender,
            &instance,
            renderArgs,
            nullptr
        );

        std::this_thread::yield();

        if (status != kOfxStatOK && status != kOfxStatReplyDefault) {
            std::cerr
                << "[nanohost] render stopped at frame "
                << frame
                << " with status "
                << status
                << "\n";

            break;
        }
    }

    std::cerr << "[nanohost] render loop end\n";
}

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::cerr
            << "Usage:\n"
            << "  ofx_nanohost <pluginBinary> <buttonParamName> [pluginIndex]\n\n"
            << "Example:\n"
            << "  ./build/ofx_nanohost "
            << "\"/Library/OFX/Plugins/Test.ofx.bundle/Contents/MacOS/Test\" "
            << "\"OpenUI\"\n";

        return 2;
    }

    std::string pluginBinary = argv[1];
    std::string buttonName = argv[2];
    int pluginIndex = argc >= 4 ? std::atoi(argv[3]) : 0;

    std::cerr << "[nanohost] dlopen: " << pluginBinary << "\n";

    void* lib = dlopen(pluginBinary.c_str(), RTLD_NOW | RTLD_LOCAL);

    if (!lib) {
        std::cerr << "[nanohost] dlopen failed: " << dlerror() << "\n";
        return 1;
    }

    auto getNumber = reinterpret_cast<OfxGetNumberOfPluginsProc>(
        dlsym(lib, "OfxGetNumberOfPlugins")
    );

    auto getPlugin = reinterpret_cast<OfxGetPluginProc>(
        dlsym(lib, "OfxGetPlugin")
    );

    if (!getNumber || !getPlugin) {
        std::cerr << "[nanohost] OFX entry points not found\n";
        return 1;
    }

    int count = getNumber();

    std::cerr << "[nanohost] plugin count: " << count << "\n";

    if (pluginIndex < 0 || pluginIndex >= count) {
        std::cerr << "[nanohost] Invalid plugin index\n";
        return 1;
    }

    OfxPlugin* plugin = getPlugin(pluginIndex);

    std::cerr << "[nanohost] plugin id: " << (plugin->pluginIdentifier ? plugin->pluginIdentifier : "<null>") << "\n";
    std::cerr << "[nanohost] plugin api: " << (plugin->pluginApi ? plugin->pluginApi : "<null>") << "\n";

    auto* hostProps = newProps();

    propSetString(hostProps, kOfxPropName, 0, "DaVinciResolve");
    propSetString(hostProps, kOfxPropLabel, 0, "DaVinci Resolve");
    propSetInt(hostProps, kOfxPropVersion, 0, 18);
    propSetInt(hostProps, kOfxPropVersion, 1, 6);
    propSetInt(hostProps, kOfxPropVersion, 2, 0);

    OfxHost host{};
    host.host = hostProps;
    host.fetchSuite = fetchSuite;

    if (plugin->setHost) {
        plugin->setHost(&host);
        std::cerr << "[nanohost] setHost done\n";
    }

    Effect descriptor;
    setCommonEffectProps(&descriptor.props);
    propSetPointer(&descriptor.props, kOfxImageEffectPropParamSet, 0, &descriptor.paramSet);

    call(plugin, kOfxActionLoad, nullptr, nullptr, nullptr);
    call(plugin, kOfxActionDescribe, &descriptor, nullptr, nullptr);

    auto* contextArgs = newProps();
    propSetString(contextArgs, kOfxImageEffectPropContext, 0, kOfxImageEffectContextFilter);

    call(plugin, kOfxImageEffectActionDescribeInContext, &descriptor, contextArgs, nullptr);

    dumpParams(descriptor.paramSet);
    dumpClips(descriptor);

    Effect instance;
    setCommonEffectProps(&instance.props);
    copyDescriptorToInstance(descriptor, instance);
    propSetPointer(&instance.props, kOfxImageEffectPropParamSet, 0, &instance.paramSet);

    call(plugin, kOfxActionCreateInstance, &instance, nullptr, nullptr);

    if (!instance.paramSet.params.count(buttonName)) {
        std::cerr << "[nanohost] Warning: button param is not defined: " << buttonName << "\n";
    }

    auto* changedArgs = newProps();

    propSetString(changedArgs, kOfxPropType, 0, kOfxTypeParameter);
    propSetString(changedArgs, kOfxPropName, 0, buttonName.c_str());
    propSetString(changedArgs, kOfxPropChangeReason, 0, kOfxChangeUserEdited);
    propSetDouble(changedArgs, kOfxPropTime, 0, 0.0);

    double scale[2] = {1.0, 1.0};
    propSetDoubleN(changedArgs, kOfxImageEffectPropRenderScale, 2, scale);

    std::cerr << "[nanohost] pressing button: " << buttonName << "\n";
    call(plugin, kOfxActionInstanceChanged, &instance, changedArgs, nullptr);

    renderAllFrames(plugin, instance);

    call(plugin, kOfxActionDestroyInstance, &instance, nullptr, nullptr);
    call(plugin, kOfxActionUnload, nullptr, nullptr, nullptr);

    dlclose(lib);

    return 0;
}
