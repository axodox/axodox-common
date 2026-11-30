# Initialize build environment
Write-Host 'Finding Visual Studio...' -ForegroundColor Magenta
$vsPath = .\Tools\vswhere.exe -latest -property installationPath
Write-Host $vsPath

Write-Host 'Importing environment variables...' -ForegroundColor Magenta
cmd.exe /c "call `"$vsPath\VC\Auxiliary\Build\vcvars64.bat`" && set > %temp%\vcvars.txt"
Get-Content "$env:temp\vcvars.txt" | Foreach-Object {
  if ($_ -match "^(.*?)=(.*)$") {
      Set-Content "env:\$($matches[1])" $matches[2]
  }
}

# Build projects - only the libraries the package ships, the tests are built and run by run_tests.ps1
$coreCount = (Get-CimInstance -class Win32_ComputerSystem).NumberOfLogicalProcessors
$targets = "Axodox_Common_Desktop;Axodox_Common_Universal"
$configurations = "Debug", "Release"
$platforms = "x64", "x86", "arm64"

foreach ($platform in $platforms) {
  foreach ($config in $configurations) {
    Write-Host "Building $platform $config..." -ForegroundColor Magenta
    MSBuild.exe .\Axodox.Common.sln "-t:$targets" -p:Configuration=$config -p:Platform=$platform -m:$coreCount -v:m

    if ($LastExitCode -eq 0) {
      Write-Host "Building $platform $config succeeded!" -ForegroundColor Green
    }
    else {
      Write-Host "Building $platform $config failed!" -ForegroundColor Red 
      throw "Building $platform $config failed!"
    }
  }
}

# Pack nuget
Write-Host 'Creating output directory...' -ForegroundColor Magenta
New-Item -Path '.\Output' -ItemType Directory -Force

# The static library is built by build_static.ps1 with Visual Studio 2022, which the CI runs as a separate job
if (-not (Get-ChildItem -Path '.\Axodox.Common.Static\bin' -Filter '*.lib' -Recurse -ErrorAction SilentlyContinue)) {
  throw "The static library is missing, run build_static.ps1 first."
}

function Pack-Nuspec($name) {
  Write-Host "Patching $name nuspec..." -ForegroundColor Magenta
  $nuspec = [xml](Get-Content "$PSScriptRoot\$name.nuspec")

  $nuspec.package.metadata.version = if ($env:PACKAGE_VERSION) { $env:PACKAGE_VERSION } elseif ($env:APPVEYOR_BUILD_VERSION) { $env:APPVEYOR_BUILD_VERSION } else { "1.0.0.0" }
  $nuspec.package.metadata.repository.branch = if ($env:GITHUB_REF_NAME) { $env:GITHUB_REF_NAME } elseif ($env:APPVEYOR_REPO_BRANCH) { $env:APPVEYOR_REPO_BRANCH } else { "main" }
  $commit = if ($env:GITHUB_SHA) { $env:GITHUB_SHA } elseif ($env:APPVEYOR_REPO_COMMIT) { $env:APPVEYOR_REPO_COMMIT } else { $null }
  if ($null -ne $commit) {
    $nuspec.package.metadata.repository.SetAttribute("commit", $commit)
  }

  $nuspec.Save("$PSScriptRoot\$name.Patched.nuspec")

  Write-Host "Creating $name nuget package..." -ForegroundColor Magenta
  .\Tools\nuget.exe pack ".\$name.Patched.nuspec" -OutputDirectory .\Output
  Remove-Item -Path ".\$name.Patched.nuspec"
}

Pack-Nuspec 'Axodox.Common'
Pack-Nuspec 'Axodox.Common.Static-vc143'
