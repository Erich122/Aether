$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force vendor, vendor/imgui, build/downloads | Out-Null
    function Get-VerifiedFile($url, $dest, $hash) {
        if (!(Test-Path $dest) -or (Get-FileHash $dest).Hash -ne $hash) {
            Invoke-WebRequest $url -OutFile $dest -UseBasicParsing
        }
        if ((Get-FileHash $dest).Hash -ne $hash) { throw "SHA-256 mismatch for $dest" }
    }
    function Get-Archive($name, $url, $hash) {
        $dest = "build/downloads/$name.zip"
        Get-VerifiedFile $url $dest $hash
        Expand-Archive $dest "build/downloads/$name" -Force
    }
    Get-Archive glfw 'https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip' '54EFA829400F2A0537F742B2B3BDD74E437BB4F2F048E4B7D3C5557D11A611E6'
    $g = 'build/downloads/glfw/glfw-3.4.bin.WIN64'
    Copy-Item "$g/include/GLFW" vendor -Recurse -Force
    Copy-Item "$g/lib-mingw-w64/libglfw3.a" vendor -Force
    Copy-Item "$g/LICENSE.md" vendor/GLFW -Force
    Get-Archive glm 'https://github.com/g-truc/glm/archive/refs/tags/0.9.9.8.zip' '4605259C22FEADF35388C027F07B345AD3AA3B12631A5A316347F7566C6F1839'
    Copy-Item build/downloads/glm/glm-0.9.9.8/glm vendor -Recurse -Force
    Copy-Item build/downloads/glm/glm-0.9.9.8/copying.txt vendor/glm -Force
    Get-Archive imgui 'https://github.com/ocornut/imgui/archive/refs/tags/v1.91.9b.zip' 'FD37507C8476A6D14CC7C4B352401F31BCBD0F0D995D35390811E968C466F46E'
    $im='build/downloads/imgui/imgui-1.91.9b'
    Copy-Item "$im/*.h","$im/imgui*.cpp","$im/LICENSE.txt","$im/backends/imgui_impl_glfw.*","$im/backends/imgui_impl_opengl3*.*" vendor/imgui -Force
    $raw='https://raw.githubusercontent.com'
    Get-VerifiedFile "$raw/glfw/glfw/3.4/deps/glad/gl.h" vendor/gl.h '372D175F3D334C59357828F01893FB140605DED6A285BF2977DCB0B9EE3B39EA'
    Get-VerifiedFile "$raw/jkuhlmann/cgltf/v1.15/cgltf.h" vendor/cgltf.h 'E378A21C084BF1F288BB799DE827BB26906EFB024255F1ECF1705EA13F11C6EC'
    Get-VerifiedFile "$raw/tinyobjloader/tinyobjloader/v2.0.0rc13/tiny_obj_loader.h" vendor/tiny_obj_loader.h 'A55A0933A29CAA0E9E84EF62A45CBE8CB25DD0E17BC2850C591C6B06F95D5EBE'
    $stb="$raw/nothings/stb/21866938dc8288aec83f31bb02e655a0d3847cd7"
    Get-VerifiedFile "$stb/stb_image.h" vendor/stb_image.h 'DFC2AADDA6295F67F677587773F25E5BF8C8AD427ED0DB7C518525C91E72E020'
    Get-VerifiedFile "$stb/stb_image_write.h" vendor/stb_image_write.h '5D89EDC8BFFD848F3E138B2A1DBEC67AADBED591894BDE16ADE7C83DC233AF9B'
} finally { Pop-Location }
