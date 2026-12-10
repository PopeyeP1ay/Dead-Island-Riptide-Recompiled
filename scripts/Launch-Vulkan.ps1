param(
    [Parameter(Mandatory=$true)]
    [string]$GameFiles
)

$GameFiles = (Resolve-Path $GameFiles).Path
$build = "$PSScriptRoot\..\Engine\Riptide\out\build\win-amd64\Release"

if (!(Test-Path "$build\Riptide.exe")) {
    throw "Compile Riptide before launching."
}

Push-Location $build

try {
    .\Riptide.exe "--game_data_root=$GameFiles" "--gpu.driver=vulkan" "--hid.mnk_mode=true" "--hid.mnk_mouse=true" "--hid.mnk_passthrough=false" "--hid.keybind_left_shoulder=1,J" "--hid.keybind_right_shoulder=3,H"
} finally {
    Pop-Location
}
