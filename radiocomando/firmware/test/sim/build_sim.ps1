# APEX | Compila e lancia il simulatore PC dell'interfaccia (LVGL reale, dati finti).
# Richiede g++/gcc (Strawberry) e che "pio run -e radio" abbia gia' scaricato LVGL.
$ErrorActionPreference = "Stop"
$root = Resolve-Path "$PSScriptRoot\..\.."
$lv = Join-Path $root ".pio\libdeps\radio\lvgl"
$out = Join-Path $root "build_host\sim"
$obj = Join-Path $out "obj"
New-Item -ItemType Directory -Force $obj | Out-Null
$cflags = @("-O1", "-DLV_CONF_INCLUDE_SIMPLE", "-I$root\include", "-I$root\test\sim", "-I$lv")

if (-not (Test-Path (Join-Path $obj "lv_obj.o"))) {
    Write-Host "Compilo LVGL (una volta sola)..."
    Push-Location $obj
    $files = Get-ChildItem "$lv\src" -Recurse -Filter *.c | ForEach-Object { $_.FullName }
    & gcc -c @cflags @files 2>&1 | Select-String -Pattern "error" | ForEach-Object { $_.Line }
    Pop-Location
}
$fonts = Get-ChildItem "$root\src\radio\fonts" -Filter *.c | ForEach-Object { $_.FullName }
Push-Location $obj
& gcc -c @cflags @fonts
Pop-Location

$cpp = @("$root\test\sim\sim_main.cpp", "$root\src\radio\ui_common.cpp", "$root\src\radio\ui_main.cpp",
         "$root\src\radio\ui_menu.cpp", "$root\src\radio\ui_tools.cpp", "$root\lib\apex_core\src\apex_core.cpp")
$objs = Get-ChildItem $obj -Filter *.o | ForEach-Object { $_.FullName }
& g++ -std=gnu++17 -O1 -Wall @cflags "-I$root\lib\apex_core\src" @cpp @objs -o "$out\apex_sim.exe"
if ($LASTEXITCODE -ne 0) { throw "compilazione simulatore fallita" }
$shots = Join-Path $out "schermate"
New-Item -ItemType Directory -Force $shots | Out-Null
& "$out\apex_sim.exe" $shots
