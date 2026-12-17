param([string]$Compiler = 'clang++.exe',[switch]$Check)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$cc = (Get-Command $Compiler).Source
if (!(Test-Path vendor/stb_image_write.h)) { & ./dependencies.ps1 }
New-Item -ItemType Directory -Force build | Out-Null
$flags = @('-std=c++17','-O2','-Ivendor','-Ivendor/imgui')
$files = @('src/deps.cpp','src/loaders.cpp','src/main.cpp','vendor/imgui/imgui.cpp','vendor/imgui/imgui_widgets.cpp',
    'vendor/imgui/imgui_tables.cpp','vendor/imgui/imgui_draw.cpp','vendor/imgui/imgui_impl_glfw.cpp',
    'vendor/imgui/imgui_impl_opengl3.cpp')
$objects = foreach ($src in $files) {
    $out = 'build/' + [IO.Path]::GetFileNameWithoutExtension($src) + '.o'
    Write-Host "Compiling $src"
    & $cc @flags -c $src -o $out
    if ($LASTEXITCODE) {throw "Compile failed for $src"}
    $out
}
& $cc -static -mwindows @objects vendor/libglfw3.a -lgdi32 -luser32 -lshell32 -lopengl32 -lcomdlg32 -o Aether.exe
if ($LASTEXITCODE) { throw 'Link failed' }
if ($Check) {
    $p=Start-Process .\Aether.exe -ArgumentList '--check' -PassThru -Wait -WindowStyle Hidden
    if ($p.ExitCode -ne 0) {throw 'Graphics test failed. See error.log'}
    Write-Host 'Graphics checks passed'
}

