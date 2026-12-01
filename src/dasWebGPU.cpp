#include "daScript/misc/platform.h"
#include "daScript/ast/ast.h"
#include "daScript/ast/ast_interop.h"
#include "daScript/ast/ast_handle.h"
#include "daScript/simulate/bind_enum.h"
#include "dasWebGPU.h"

namespace das {

// a pending callback: the lambda stays a root of its context's garbage collector until it has run
struct WgpuCallback {
    GcRootLambda lambda;
    WgpuCallback ( Lambda callback, Context * context ) : lambda(callback, context) {}
};

static char * wgpu_message ( Context * context, WGPUStringView message ) {
    if ( !message.data ) return nullptr;
    auto length = message.length == WGPU_STRLEN ? strlen(message.data) : message.length;
    return context->allocateString(message.data, uint64_t(length), nullptr);
}

static WgpuCallback * wgpu_hold ( Lambda callback, Context * context ) {
    return new WgpuCallback(callback, context);
}

static void on_request_adapter ( WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPURequestAdapterStatus,WGPUAdapter,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, adapter, wgpu_message(cb->lambda.context, message));
}

static void on_request_device ( WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPURequestDeviceStatus,WGPUDevice,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, device, wgpu_message(cb->lambda.context, message));
}

static void on_buffer_map ( WGPUMapAsyncStatus status, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPUMapAsyncStatus,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, wgpu_message(cb->lambda.context, message));
}

static void on_compute_pipeline ( WGPUCreatePipelineAsyncStatus status, WGPUComputePipeline pipeline, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPUCreatePipelineAsyncStatus,WGPUComputePipeline,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, pipeline, wgpu_message(cb->lambda.context, message));
}

static void on_render_pipeline ( WGPUCreatePipelineAsyncStatus status, WGPURenderPipeline pipeline, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPUCreatePipelineAsyncStatus,WGPURenderPipeline,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, pipeline, wgpu_message(cb->lambda.context, message));
}

static void on_pop_error_scope ( WGPUPopErrorScopeStatus status, WGPUErrorType type, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPUPopErrorScopeStatus,WGPUErrorType,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, type, wgpu_message(cb->lambda.context, message));
}

static void on_work_done ( WGPUQueueWorkDoneStatus status, WGPUStringView message, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPUQueueWorkDoneStatus,char *>(cb->lambda.context, nullptr, cb->lambda,
        status, wgpu_message(cb->lambda.context, message));
}

static void on_compilation_info ( WGPUCompilationInfoRequestStatus status, const WGPUCompilationInfo * info, void * userdata1, void * ) {
    unique_ptr<WgpuCallback> cb((WgpuCallback *) userdata1);
    das_invoke_lambda<void>::invoke<WGPUCompilationInfoRequestStatus,const WGPUCompilationInfo *>(cb->lambda.context, nullptr, cb->lambda,
        status, info);
}

// the device calls these two for as long as it lives, so their holders are never freed
static void on_uncaptured_error ( WGPUDevice const *, WGPUErrorType type, WGPUStringView message, void * userdata1, void * ) {
    auto cb = (WgpuCallback *) userdata1;
    das_invoke_lambda<void>::invoke<WGPUErrorType,char *>(cb->lambda.context, nullptr, cb->lambda,
        type, wgpu_message(cb->lambda.context, message));
}

static void on_device_lost ( WGPUDevice const *, WGPUDeviceLostReason reason, WGPUStringView message, void * userdata1, void * ) {
    auto cb = (WgpuCallback *) userdata1;
    das_invoke_lambda<void>::invoke<WGPUDeviceLostReason,char *>(cb->lambda.context, nullptr, cb->lambda,
        reason, wgpu_message(cb->lambda.context, message));
}

uint64_t das_wgpuInstanceRequestAdapter ( WGPUInstance instance, const WGPURequestAdapterOptions * options,
        TLambda<void,const WGPURequestAdapterStatus,const WGPUAdapter,const char *> callback, Context * context ) {
    WGPURequestAdapterCallbackInfo info = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_request_adapter;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuInstanceRequestAdapter(instance, options, info).id;
}

uint64_t das_wgpuAdapterRequestDevice ( WGPUAdapter adapter, const WGPUDeviceDescriptor * descriptor,
        TLambda<void,const WGPURequestDeviceStatus,const WGPUDevice,const char *> callback, Context * context ) {
    WGPURequestDeviceCallbackInfo info = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_request_device;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuAdapterRequestDevice(adapter, descriptor, info).id;
}

uint64_t das_wgpuBufferMapAsync ( WGPUBuffer buffer, WGPUMapMode mode, uint64_t offset, uint64_t size,
        TLambda<void,const WGPUMapAsyncStatus,const char *> callback, Context * context ) {
    WGPUBufferMapCallbackInfo info = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_buffer_map;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuBufferMapAsync(buffer, mode, size_t(offset), size_t(size), info).id;
}

uint64_t das_wgpuDeviceCreateComputePipelineAsync ( WGPUDevice device, const WGPUComputePipelineDescriptor & descriptor,
        TLambda<void,const WGPUCreatePipelineAsyncStatus,const WGPUComputePipeline,const char *> callback, Context * context ) {
    WGPUCreateComputePipelineAsyncCallbackInfo info = WGPU_CREATE_COMPUTE_PIPELINE_ASYNC_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_compute_pipeline;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuDeviceCreateComputePipelineAsync(device, &descriptor, info).id;
}

uint64_t das_wgpuDeviceCreateRenderPipelineAsync ( WGPUDevice device, const WGPURenderPipelineDescriptor & descriptor,
        TLambda<void,const WGPUCreatePipelineAsyncStatus,const WGPURenderPipeline,const char *> callback, Context * context ) {
    WGPUCreateRenderPipelineAsyncCallbackInfo info = WGPU_CREATE_RENDER_PIPELINE_ASYNC_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_render_pipeline;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuDeviceCreateRenderPipelineAsync(device, &descriptor, info).id;
}

uint64_t das_wgpuDevicePopErrorScope ( WGPUDevice device,
        TLambda<void,const WGPUPopErrorScopeStatus,const WGPUErrorType,const char *> callback, Context * context ) {
    WGPUPopErrorScopeCallbackInfo info = WGPU_POP_ERROR_SCOPE_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_pop_error_scope;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuDevicePopErrorScope(device, info).id;
}

uint64_t das_wgpuQueueOnSubmittedWorkDone ( WGPUQueue queue,
        TLambda<void,const WGPUQueueWorkDoneStatus,const char *> callback, Context * context ) {
    WGPUQueueWorkDoneCallbackInfo info = WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_work_done;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuQueueOnSubmittedWorkDone(queue, info).id;
}

uint64_t das_wgpuShaderModuleGetCompilationInfo ( WGPUShaderModule shaderModule,
        TLambda<void,const WGPUCompilationInfoRequestStatus,const WGPUCompilationInfo * const> callback, Context * context ) {
    WGPUCompilationInfoCallbackInfo info = WGPU_COMPILATION_INFO_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = on_compilation_info;
    info.userdata1 = wgpu_hold(callback, context);
    return wgpuShaderModuleGetCompilationInfo(shaderModule, info).id;
}

void das_wgpuDeviceDescriptorSetUncapturedErrorCallback ( WGPUDeviceDescriptor & descriptor,
        TLambda<void,const WGPUErrorType,const char *> callback, Context * context ) {
    descriptor.uncapturedErrorCallbackInfo.callback = on_uncaptured_error;
    descriptor.uncapturedErrorCallbackInfo.userdata1 = wgpu_hold(callback, context);
}

void das_wgpuDeviceDescriptorSetDeviceLostCallback ( WGPUDeviceDescriptor & descriptor,
        TLambda<void,const WGPUDeviceLostReason,const char *> callback, Context * context ) {
    descriptor.deviceLostCallbackInfo.mode = WGPUCallbackMode_AllowSpontaneous;
    descriptor.deviceLostCallbackInfo.callback = on_device_lost;
    descriptor.deviceLostCallbackInfo.userdata1 = wgpu_hold(callback, context);
}

WGPUStringView das_WGPUStringView_from ( const char * text ) {
    return WGPUStringView{ text, WGPU_STRLEN };
}

char * das_wgpuStringViewToString ( const WGPUStringView & view, Context * context ) {
    return wgpu_message(context, view);
}

void Module_dasWebGPU::initCallbacks() {
    addExtern<DAS_BIND_FUN(das_wgpuInstanceRequestAdapter)>(*this, lib, "wgpuInstanceRequestAdapter",
        SideEffects::worstDefault, "das_wgpuInstanceRequestAdapter")
            ->args({"instance","options","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuAdapterRequestDevice)>(*this, lib, "wgpuAdapterRequestDevice",
        SideEffects::worstDefault, "das_wgpuAdapterRequestDevice")
            ->args({"adapter","descriptor","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuBufferMapAsync)>(*this, lib, "wgpuBufferMapAsync",
        SideEffects::worstDefault, "das_wgpuBufferMapAsync")
            ->args({"buffer","mode","offset","size","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuDeviceCreateComputePipelineAsync)>(*this, lib, "wgpuDeviceCreateComputePipelineAsync",
        SideEffects::worstDefault, "das_wgpuDeviceCreateComputePipelineAsync")
            ->args({"device","descriptor","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuDeviceCreateRenderPipelineAsync)>(*this, lib, "wgpuDeviceCreateRenderPipelineAsync",
        SideEffects::worstDefault, "das_wgpuDeviceCreateRenderPipelineAsync")
            ->args({"device","descriptor","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuDevicePopErrorScope)>(*this, lib, "wgpuDevicePopErrorScope",
        SideEffects::worstDefault, "das_wgpuDevicePopErrorScope")
            ->args({"device","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuQueueOnSubmittedWorkDone)>(*this, lib, "wgpuQueueOnSubmittedWorkDone",
        SideEffects::worstDefault, "das_wgpuQueueOnSubmittedWorkDone")
            ->args({"queue","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuShaderModuleGetCompilationInfo)>(*this, lib, "wgpuShaderModuleGetCompilationInfo",
        SideEffects::worstDefault, "das_wgpuShaderModuleGetCompilationInfo")
            ->args({"shaderModule","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuDeviceDescriptorSetUncapturedErrorCallback)>(*this, lib, "wgpuDeviceDescriptorSetUncapturedErrorCallback",
        SideEffects::worstDefault, "das_wgpuDeviceDescriptorSetUncapturedErrorCallback")
            ->args({"descriptor","callback","context"});
    addExtern<DAS_BIND_FUN(das_wgpuDeviceDescriptorSetDeviceLostCallback)>(*this, lib, "wgpuDeviceDescriptorSetDeviceLostCallback",
        SideEffects::worstDefault, "das_wgpuDeviceDescriptorSetDeviceLostCallback")
            ->args({"descriptor","callback","context"});
    addExtern<DAS_BIND_FUN(das_WGPUStringView_from), SimNode_ExtFuncCallAndCopyOrMove>(*this, lib, "WGPUStringView",
        SideEffects::none, "das_WGPUStringView_from")
            ->arg("text");
    addExtern<DAS_BIND_FUN(das_wgpuStringViewToString)>(*this, lib, "string",
        SideEffects::none, "das_wgpuStringViewToString")
            ->args({"view","context"});
}

Module_dasWebGPU::Module_dasWebGPU() : Module("webgpu") {
}

bool Module_dasWebGPU::initDependencies() {
    if ( initialized ) return true;
    initialized = true;
    lib.addModule(this);
    lib.addBuiltInModule();
    initConsts();
    initEnums();
    initStructs();
    initFunctions();
    initCallbacks();
    return true;
}

REGISTER_DYN_MODULE(Module_dasWebGPU,Module_dasWebGPU);
}
REGISTER_MODULE_IN_NAMESPACE(Module_dasWebGPU,das);
