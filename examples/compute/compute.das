options gen2
options persistent_heap
options gc

//! Doubles eight numbers in a compute shader and reads them back.
//! A page calls `start`, then asks `state` until it is no longer 0, then reads `result_at`.
//! Between those it calls `collect`, as a page with a long-lived library does.

require webgpu/webgpu_boost

let COUNT = 8

let SHADER = "
@group(0) @binding(0) var<storage, read_write> data : array<f32>;

@compute @workgroup_size(4)
fn main(@builtin(global_invocation_id) id : vec3<u32>) \{
    data[id.x] = data[id.x] * 2.0;
\}
"

var g_state = 0
var g_result : array<float>

def fail(text : string) {
    print("compute: {text}\n")
    g_state = -1
}

def run(device : WGPUDevice) {
    let queue = wgpuDeviceGetQueue(device)
    var input <- [for (i in range(COUNT)); float(i + 1)]
    let bytes = wgpu_byte_size(input)
    let storage = wgpu_create_buffer(device, bytes, WGPUBufferUsage_Storage | WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst)
    let readback = wgpu_create_buffer(device, bytes, WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst)
    wgpu_write_buffer(queue, storage, input)

    var pipeline_desc = WGPUComputePipelineDescriptor()
    pipeline_desc.compute._module = wgpu_create_shader_module(device, SHADER)
    pipeline_desc.compute.entryPoint = WGPUStringView("main")
    let pipeline = wgpuDeviceCreateComputePipeline(device, pipeline_desc)
    let group = wgpu_create_bind_group(device, wgpuComputePipelineGetBindGroupLayout(pipeline, 0u), [wgpu_buffer_entry(0u, storage)])

    let encoder = wgpuDeviceCreateCommandEncoder(device, null)
    let compute_pass = wgpuCommandEncoderBeginComputePass(encoder, null)
    wgpuComputePassEncoderSetPipeline(compute_pass, pipeline)
    wgpuComputePassEncoderSetBindGroup(compute_pass, 0u, group, 0ul, null)
    wgpuComputePassEncoderDispatchWorkgroups(compute_pass, uint(COUNT / 4), 1u, 1u)
    wgpuComputePassEncoderEnd(compute_pass)
    wgpuCommandEncoderCopyBufferToBuffer(encoder, storage, 0ul, readback, 0ul, bytes)
    wgpu_submit(queue, encoder)

    wgpuBufferMapAsync(readback, WGPUMapMode_Read, 0ul, bytes) <| @(status : WGPUMapAsyncStatus; message : string) {
        if (status != WGPUMapAsyncStatus.Success) {
            fail("map: {status} {message}")
            return
        }
        delete g_result
        g_result <- wgpu_read_mapped(readback, type<float>, COUNT)
        wgpuBufferUnmap(readback)
        g_state = 1
    }
}

[export]
def start() {
    g_state = 0
    let instance = wgpuCreateInstance(null)
    wgpuInstanceRequestAdapter(instance, null) <| @(status : WGPURequestAdapterStatus; adapter : WGPUAdapter; message : string) {
        if (status != WGPURequestAdapterStatus.Success) {
            fail("adapter: {status} {message}")
            return
        }
        var device_desc = WGPUDeviceDescriptor()
        wgpuDeviceDescriptorSetUncapturedErrorCallback(device_desc) <| @(kind : WGPUErrorType; text : string) {
            fail("{kind}: {text}")
        }
        wgpuAdapterRequestDevice(adapter, unsafe(addr(device_desc))) <| @(device_status : WGPURequestDeviceStatus; device : WGPUDevice; device_message : string) {
            if (device_status != WGPURequestDeviceStatus.Success) {
                fail("device: {device_status} {device_message}")
                return
            }
            run(device)
        }
    }
}

//! The page runs this while callbacks are pending: a collection must not free a lambda WebGPU still holds.
[export]
def collect() {
    unsafe(heap_collect(true, false))
}

[export]
def state() : int => g_state

[export]
def result_at(index : int) : float => g_result[index]
