# Builds the static library with Visual Studio 2022 (v143), see Axodox.Common.Static.vcxproj for why
Write-Host 'Finding Visual Studio 2022...' -ForegroundColor Magenta
$vsPath = .\Tools\vswhere.exe -version "[17.0,18.0)" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
  throw "Visual Studio 2022 with the C++ toolset (v143) is required to build the static library."
}
Write-Host $vsPath

Write-Host 'Importing environment variables...' -ForegroundColor Magenta
cmd.exe /c "call `"$vsPath\VC\Auxiliary\Build\vcvars64.bat`" && set > %temp%\vcvars.txt"
Get-Content "$env:temp\vcvars.txt" | Foreach-Object {
  if ($_ -match "^(.*?)=(.*)$") {
      Set-Content "env:\$($matches[1])" $matches[2]
  }
}

$coreCount = (Get-CimInstance -class Win32_ComputerSystem).NumberOfLogicalProcessors
$configurations = "Debug", "Release"
$platforms = "x64", "Win32", "arm64"

foreach ($platform in $platforms) {
  foreach ($config in $configurations) {
    Write-Host "Building static library $platform $config..." -ForegroundColor Magenta
    MSBuild.exe .\Axodox.Common.Static\Axodox.Common.Static.vcxproj -p:Configuration=$config -p:Platform=$platform -m:$coreCount -v:m

    if ($LastExitCode -eq 0) {
      Write-Host "Building static library $platform $config succeeded!" -ForegroundColor Green
    }
    else {
      Write-Host "Building static library $platform $config failed!" -ForegroundColor Red
      throw "Building static library $platform $config failed!"
    }
  }
}
