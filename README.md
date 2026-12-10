# dasWebGPU

WebGPU for [daslang](https://daslang.io/) programs that are compiled to WebAssembly and run in a
browser. The module binds `webgpu.h` as emscripten's
[emdawnwebgpu](https://dawn.googlesource.com/dawn/+/refs/heads/main/src/emdawnwebgpu/pkg/README.md)
port implements it: 204 functions, 89 structs, 54 enums.

It works in the browser only. On the desktop the module loads so that a program can be
compiled, checked and cross-compiled, but every `wgpu*` call there is an empty stub.

## What you need

- a daslang build with LLVM (the wasm cross-compile) and its wasm64 runtime archives in
  `<daslang>/web/output64/lib`
- the emscripten SDK, 4.0.10 or newer; the vendored header is the one emsdk 6.0.12 pins
  (Dawn release v20260423.175430)
- CMake, and Ninja for the wasm build

## Install

```sh
daslang utils/daspkg/main.das -- install <path or URL of this package> --root <your project>
```

This builds `dasModuleWebGPU.shared_module`, the desktop half. The wasm half is built
separately, in one of two flavours that must match the daslang wasm runtime you link:

```sh
# threaded runtime (what `daspkg build --wasm` makes): _wasm/liblibDasModuleWebGPU.a
emcmake cmake -S . -B _wasm_build -DDASLANG_DIR=<daslang> -DCMAKE_BUILD_TYPE=Release -G Ninja
cmake --build _wasm_build

# single-threaded runtime: _wasm_st/liblibDasModuleWebGPU.a
emcmake cmake -S . -B _wasm_build_st -DDASLANG_DIR=<daslang> -DCMAKE_BUILD_TYPE=Release -G Ninja -DDAS_WEBGPU_WASM_PTHREADS=OFF
cmake --build _wasm_build_st
```

`daspkg release wasm` runs the first of these by itself when a released program requires the
module, and adds `--use-port=emdawnwebgpu` to the link.

## Building a program

A library for a page to call is compiled with `daslang -lib` to a wasm64 object and a C header:

```powershell
daslang.exe -load_module <this package> -lib -lib-export-all compute.das -output build/compute_lib -- `
    --jit-target=wasm64-unknown-emscripten
```

daslang as it is released (0.6.6) stops there, and emscripten links the module: `emcc` with
the object, daslang's wasm64 runtime archive, this package's archive and
`--use-port=emdawnwebgpu`, the flags the runtime was built with (`-fwasm-exceptions
-sWASM_LEGACY_EXCEPTIONS=0 -msimd128 -sMEMORY64=2`), and the functions of the header as
`-sEXPORTED_FUNCTIONS`. A daslang whose `-lib` build links the ES module itself takes the last
two on its link line instead:
`"--jit-linker-string=<this package>/_wasm_st/liblibDasModuleWebGPU.a --use-port=emdawnwebgpu"`,
which is what `build.ps1` of the example relies on.

`-load_module` is not needed once the package is installed under the project's `modules/`.
[examples/compute](examples/compute) is a complete case: `build.ps1` builds it, `node serve.mjs`
serves it, and the page shows eight numbers a compute shader doubled.

## Writing against it

```das
require webgpu                  // the binding
require webgpu/webgpu_boost     // the binding plus a few helpers
```

Names are the C names: `wgpuDeviceCreateBuffer`, `WGPUBufferDescriptor`, `WGPUBufferUsage_Storage`.
What differs from C:

- **Make a struct with its constructor.** `WGPUBufferDescriptor()` holds WebGPU's defaults
  (`WGPU_BUFFER_DESCRIPTOR_INIT`); then assign fields. `WGPUBufferDescriptor(size = 16ul)` is
  daslang's plain field initialisation: it never calls the constructor and leaves every other
  field zero, which for many structs is not the default (`mipLevelCount`, `depthClearValue`,
  the `sType` of a chained struct).
- **Three field names are daslang keywords** and carry a leading underscore: `_label`, `_type`,
  `_module`. An enum value that starts with a digit does too: `WGPUTextureDimension._2D`.
- **Enums** drop their prefix: `WGPUMapAsyncStatus.Success`. **Flags** are `uint64` constants
  with their C names, combined with `|`.
- **Handles** (`WGPUDevice`, `WGPUBuffer`, ...) are pointers; `null` is no object.
- **A pointer to one struct is a reference.** `wgpuDeviceCreateBuffer(device, descriptor)`
  takes the descriptor itself. Where C allows `NULL` the argument stays a pointer:
  `wgpuDeviceCreateCommandEncoder(device, null)`, or `unsafe(addr(descriptor))`. Arrays stay
  pointers with a count.
- **`size_t` is `uint64`.**
- **Strings** are `WGPUStringView`. `WGPUStringView("text")` makes one that points at the
  daslang string, and `string(view)` copies one out.
- **Callbacks are lambdas**, last argument, and the call returns the future's id:

  ```das
  wgpuBufferMapAsync(buffer, WGPUMapMode_Read, 0ul, bytes) <| @(status : WGPUMapAsyncStatus; message : string) {
      ...
  }
  ```

  The same goes for `wgpuInstanceRequestAdapter`, `wgpuAdapterRequestDevice`,
  `wgpuDeviceCreateComputePipelineAsync`, `wgpuDeviceCreateRenderPipelineAsync`,
  `wgpuDevicePopErrorScope`, `wgpuQueueOnSubmittedWorkDone` and
  `wgpuShaderModuleGetCompilationInfo`. A device's two standing callbacks are set on its
  descriptor with `wgpuDeviceDescriptorSetUncapturedErrorCallback` and
  `wgpuDeviceDescriptorSetDeviceLostCallback`. A callback runs when the browser gets to it,
  after the daslang call that asked has returned; a pending lambda is kept alive across
  `heap_collect`.
- `wgpuGetProcAddress` is not bound.

`webgpu_boost` adds `wgpu_create_shader_module`, `wgpu_create_buffer`, `wgpu_write_buffer`,
`wgpu_read_mapped`, `wgpu_buffer_entry`, `wgpu_create_bind_group`, `wgpu_submit` and
`wgpu_byte_size`.

## Tests

```sh
daslang -load_module . <daslang>/dastest/dastest.das -- --test tests
```

checks what needs no browser: constructors, string views, flags, names. The WebGPU calls
themselves are checked by the compute example in a browser; its page leaves the outcome in
`window.report`.

## The generated sources

`src/dasWebGPU.gen*` are written by `bind/bind_webgpu.das` from `web_include/webgpu/webgpu.h`;
`src/dasWebGPU.cpp` holds what is written by hand, the callbacks and the string helpers.

```sh
daslang bind/bind_webgpu.das
```

After an emsdk update that moves the port to another Dawn release, the wasm build fails in
`dasWebGPU.gen_check.cpp` if a struct or an enum value changed: the cross-compiling host reads
struct layouts from the vendored header, so the two must agree. Copy the port's `webgpu.h` over
`web_include/webgpu/webgpu.h`, run the generator, and rebuild both halves.

## Licences

BSD 3-Clause, see [LICENSE](LICENSE). `web_include/webgpu/webgpu.h` is the "WebGPU native"
header, BSD 3-Clause as well; its text is at the top of the file.
