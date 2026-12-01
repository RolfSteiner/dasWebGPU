options gen2

//! What can be checked without a browser: the parts of the module that are not WebGPU calls.
//! Run from the package root:
//!   daslang -load_module . <das_root>/dastest/dastest.das -- --test tests

require dastest/testing_boost public
require webgpu/webgpu_boost

[test(description = "a struct made by its constructor holds WebGPU's defaults, not zeros")]
def test_constructor_defaults(t : T?) {
    t |> run("undefined markers") @(t : T?) {
        let view = WGPUTextureViewDescriptor()
        t |> equal(view.mipLevelCount, WGPU_MIP_LEVEL_COUNT_UNDEFINED)
        t |> equal(view.arrayLayerCount, WGPU_ARRAY_LAYER_COUNT_UNDEFINED)
        let entry = WGPUBindGroupEntry()
        t |> equal(entry.size, WGPU_WHOLE_SIZE)
    }
    t |> run("non-zero numbers") @(t : T?) {
        let sampler = WGPUSamplerDescriptor()
        t |> equal(sampler.lodMaxClamp, 32.0)
        t |> equal(int(sampler.maxAnisotropy), 1)
        let multisample = WGPUMultisampleState()
        t |> equal(multisample.count, 1u)
        t |> equal(multisample.mask, 0xFFFFFFFF)
    }
    t |> run("chained struct carries its type") @(t : T?) {
        let source = WGPUShaderSourceWGSL()
        t |> equal(source.chain.sType, WGPUSType.ShaderSourceWGSL)
    }
    t |> run("an unset label is the null string") @(t : T?) {
        let buffer = WGPUBufferDescriptor()
        t |> success(buffer._label.data == "")
        t |> equal(buffer._label.length, WGPU_STRLEN)
    }
}

[test(description = "text goes into a string view and comes back out of one")]
def test_string_view(t : T?) {
    let view = WGPUStringView("main")
    t |> equal(view.length, WGPU_STRLEN)
    t |> equal(string(view), "main")
    var counted = WGPUStringView("compute shader")
    counted.length = 7ul
    t |> equal(string(counted), "compute")
}

[test(description = "flags are uint64 values that combine with |")]
def test_flags(t : T?) {
    let usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst
    t |> equal(usage, 9ul)
    var descriptor = WGPUBufferDescriptor()
    descriptor.usage = usage
    t |> equal(descriptor.usage, 9ul)
}

[test(description = "an enum value that starts with a digit is reached with a leading underscore")]
def test_enum_names(t : T?) {
    t |> equal(int(WGPUTextureDimension._2D), 2)
    t |> equal(int(WGPUTextureFormat.RGBA8Unorm), 22)
}

[test(description = "the byte size of an array counts its elements at their own size")]
def test_byte_size(t : T?) {
    let floats <- [1.0, 2.0, 3.0]
    t |> equal(wgpu_byte_size(floats), 12ul)
    let wide <- [1ul, 2ul]
    t |> equal(wgpu_byte_size(wide), 16ul)
}
