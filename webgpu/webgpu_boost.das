options gen2

//! Helpers over the raw `webgpu` module for the calls that otherwise take a chained struct,
//! a pointer or a byte count.

module webgpu_boost public

require webgpu public

//! compiles WGSL source
def wgpu_create_shader_module(device : WGPUDevice; wgsl : string) : WGPUShaderModule {
    var source = WGPUShaderSourceWGSL()
    source.code = WGPUStringView(wgsl)
    var descriptor = WGPUShaderModuleDescriptor()
    descriptor.nextInChain = unsafe(addr(source.chain))
    return wgpuDeviceCreateShaderModule(device, descriptor)
}

//! `size` is in bytes; `usage` is WGPUBufferUsage_* flags
def wgpu_create_buffer(device : WGPUDevice; size : uint64; usage : WGPUBufferUsage) : WGPUBuffer {
    var descriptor = WGPUBufferDescriptor()
    descriptor.size = size
    descriptor.usage = usage
    return wgpuDeviceCreateBuffer(device, descriptor)
}

//! bytes an array's elements take
def wgpu_byte_size(data : array<auto(T)>) : uint64 => uint64(long_length(data)) * uint64(typeinfo sizeof(type<T>))

//! queues a copy of the whole array into `buffer`, `offset` bytes in
def wgpu_write_buffer(queue : WGPUQueue; buffer : WGPUBuffer; data : array<auto(T)>; offset : uint64 = 0ul) {
    return if (empty(data))
    wgpuQueueWriteBuffer(queue, buffer, offset, unsafe(addr(data[0])), wgpu_byte_size(data))
}

//! the first `count` elements of a mapped buffer; call it in the wgpuBufferMapAsync callback, before wgpuBufferUnmap
def wgpu_read_mapped(buffer : WGPUBuffer; element : auto(T); count : int) : array<T -const> {
    var data : array<T -const>
    data |> resize(count)
    if (count != 0) {
        let bytes = wgpu_byte_size(data)
        unsafe {
            memcpy(addr(data[0]), wgpuBufferGetConstMappedRange(buffer, 0ul, bytes), int64(bytes))
        }
    }
    return <- data
}

//! a bind group entry for the whole of `buffer`
def wgpu_buffer_entry(binding : uint; buffer : WGPUBuffer) : WGPUBindGroupEntry {
    var entry = WGPUBindGroupEntry()
    entry.binding = binding
    entry.buffer = buffer
    return entry
}

def wgpu_create_bind_group(device : WGPUDevice; layout : WGPUBindGroupLayout; entries : array<WGPUBindGroupEntry>) : WGPUBindGroup {
    var descriptor = WGPUBindGroupDescriptor()
    descriptor.layout = layout
    descriptor.entryCount = uint64(long_length(entries))
    if (!empty(entries)) {
        descriptor.entries = unsafe(addr(entries[0]))
    }
    return wgpuDeviceCreateBindGroup(device, descriptor)
}

//! finishes the encoder and submits what it recorded
def wgpu_submit(queue : WGPUQueue; encoder : WGPUCommandEncoder) {
    let commands = wgpuCommandEncoderFinish(encoder, null)
    wgpuQueueSubmit(queue, 1ul, unsafe(addr(commands)))
}
