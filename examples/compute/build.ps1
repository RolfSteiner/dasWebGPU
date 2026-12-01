<#
.SYNOPSIS
Builds compute.das into a wasm64 library: build\compute_lib.mjs and build\compute_lib.wasm.

.PARAMETER Daslang
The daslang checkout: bin\Release\daslang.exe and the wasm64 runtime in web\output64\lib.
Default: the environment variable DASLANG_ROOT.

.PARAMETER Emsdk
The emscripten SDK. Default: the environment variable EMSDK.

.PARAMETER Threads
Link the threaded archive (_wasm) instead of the single-threaded one (_wasm_st). It has to
match the daslang wasm runtime in web\output64\lib.
#>
param(
	[string]$Daslang = $env:DASLANG_ROOT,
	[string]$Emsdk = $env:EMSDK,
	[switch]$Threads
)

$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$package = (Resolve-Path (Join-Path $here '..\..')).Path
$flavor = if ($Threads) { '_wasm' } else { '_wasm_st' }
$archive = Join-Path $package "$flavor\liblibDasModuleWebGPU.a"
$compiler = Join-Path $Daslang 'bin\Release\daslang.exe'
$emsdkEnv = Join-Path $Emsdk 'emsdk_env.ps1'
foreach ($needed in $compiler, $archive, $emsdkEnv) {
	if (-not (Test-Path $needed)) { throw "Not found: $needed. See Get-Help .\build.ps1 and the package README." }
}

$env:EMSDK_QUIET = '1'
& $emsdkEnv | Out-Null

$build = Join-Path $here 'build'
New-Item -ItemType Directory -Force $build | Out-Null

$linker = @(
	($archive -replace '\\', '/'),
	'--use-port=emdawnwebgpu',
	'-sEXPORTED_RUNTIME_METHODS=UTF8ToString'
) -join ' '

Push-Location $here
try {
	& $compiler -load_module ($package -replace '\\', '/') -lib -lib-export-all compute.das -output build/compute_lib -- --jit-target=wasm64-unknown-emscripten "--jit-linker-string=$linker"
	if ($LASTEXITCODE -ne 0) { throw "daslang failed with exit code $LASTEXITCODE" }
} finally {
	Pop-Location
}
"Built: $(Join-Path $build 'compute_lib.mjs'), $(Join-Path $build 'compute_lib.wasm')"
