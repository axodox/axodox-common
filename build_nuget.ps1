param(
  # Dynamic: Axodox.Common package with DLLs, Static: Axodox.Common.Static-vc<toolset version> package with static libraries
  [ValidateSet('Dynamic', 'Static')]
  [string]$Linkage = 'Dynamic',

  # MSVC toolset of static builds (e.g. v143), defaults to the toolset of the selected Visual Studio
  [string]$Toolset,

  # MSVC tools version to build with (e.g. 14.42), defaults to the newest one installed. A static library only links with the
  # same or newer tools, so static builds use the oldest version they support.
  [string]$ToolsVersion,

  # Visual Studio to build with, when several are installed
  [ValidateSet('Latest', '2022', '2026')]
  [string]$VisualStudio = 'Latest'
)

# Initialize build environment
Write-Host 'Finding Visual Studio...' -ForegroundColor Magenta
$vsFilter = switch ($VisualStudio) {
  '2022' { @('-version', '[17.0,18.0)') }
  '2026' { @('-version', '[18.0,19.0)') }
  default { @() }
}
$vsPath = .\Tools\vswhere.exe -latest @vsFilter -property installationPath
if (-not $vsPath) {
  throw "Visual Studio $VisualStudio is not installed."
}
$vsVersion = [version](.\Tools\vswhere.exe -latest @vsFilter -property installationVersion)
Write-Host "$vsPath ($vsVersion)"

Write-Host 'Importing environment variables...' -ForegroundColor Magenta
$vcvarsArguments = if ($ToolsVersion) { "-vcvars_ver=$ToolsVersion" } else { '' }
Remove-Item "$env:temp\vcvars.txt" -ErrorAction SilentlyContinue
cmd.exe /c "call `"$vsPath\VC\Auxiliary\Build\vcvars64.bat`" $vcvarsArguments && set > %temp%\vcvars.txt"
Get-Content "$env:temp\vcvars.txt" | Foreach-Object {
  if ($_ -match "^(.*?)=(.*)$") {
      Set-Content "env:\$($matches[1])" $matches[2]
  }
}

# Select package flavor
$buildProperties = @()
if ($ToolsVersion) {
  if (-not "$env:VCToolsVersion".StartsWith("$ToolsVersion.")) {
    throw "MSVC $ToolsVersion is not installed in $vsPath."
  }

  $buildProperties += "-p:VCToolsVersion=$env:VCToolsVersion"
  Write-Host "Building with MSVC $env:VCToolsVersion" -ForegroundColor Magenta
}

if ($Linkage -eq 'Static') {
  if (-not $Toolset) {
    $Toolset = switch ($vsVersion.Major) {
      17 { 'v143' }
      18 { 'v145' }
      default { throw "No default toolset is known for Visual Studio $vsVersion, specify one with -Toolset." }
    }
  }

  if ($Toolset -notmatch '^v(\d+)$') {
    throw "Invalid toolset $Toolset, expected a value like v143."
  }
  $toolsetVersion = $matches[1]

  $buildProperties += '-p:AxodoxCommonLinkage=Static', "-p:PlatformToolset=$Toolset"
  Write-Host "Building static libraries with the $Toolset toolset" -ForegroundColor Magenta
}

# Restore packages - C++/WinRT comes from a NuGet package, so its version does not depend on the Windows SDK installed
Write-Host 'Restoring packages...' -ForegroundColor Magenta
.\Tools\nuget.exe restore .\Axodox.Common.sln -NonInteractive
if ($LastExitCode -ne 0) {
  throw 'Restoring packages failed!'
}

# Build projects - only the libraries the package ships, the tests are built and run by run_tests.ps1
$coreCount = (Get-CimInstance -class Win32_ComputerSystem).NumberOfLogicalProcessors
$targets = "Axodox_Common_Desktop;Axodox_Common_Universal"
$configurations = "Debug", "Release"
$platforms = "x64", "x86", "arm64"

foreach ($platform in $platforms) {
  foreach ($config in $configurations) {
    Write-Host "Building $platform $config..." -ForegroundColor Magenta
    MSBuild.exe .\Axodox.Common.sln "-t:$targets" -p:Configuration=$config -p:Platform=$platform @buildProperties -m:$coreCount -v:m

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
New-Item -Path '.\Output' -ItemType Directory -Force | Out-Null

$version = if ($env:PACKAGE_VERSION) { $env:PACKAGE_VERSION } elseif ($env:APPVEYOR_BUILD_VERSION) { $env:APPVEYOR_BUILD_VERSION } else { "1.0.0.0" }
$branch = if ($env:GITHUB_REF_NAME) { $env:GITHUB_REF_NAME } elseif ($env:APPVEYOR_REPO_BRANCH) { $env:APPVEYOR_REPO_BRANCH } else { "main" }
$commit = if ($env:GITHUB_SHA) { $env:GITHUB_SHA } elseif ($env:APPVEYOR_REPO_COMMIT) { $env:APPVEYOR_REPO_COMMIT } else { $null }

# Static package templates contain $toolset$ and $toolsetVersion$ tokens
function Read-Template([string]$name) {
  $text = [IO.File]::ReadAllText("$PSScriptRoot\$name")
  if ($Linkage -eq 'Static') {
    $text = $text.Replace('$toolsetVersion$', $toolsetVersion).Replace('$toolset$', $Toolset)
  }
  return $text
}

function New-Package([string]$nuspecName, [string]$targetsName) {
  Write-Host "Patching $nuspecName..." -ForegroundColor Magenta
  $patchedFiles = @()
  try {
    if ($targetsName) {
      $patchedTargets = "$PSScriptRoot\$($targetsName -replace '\.targets$', '.Patched.targets')"
      [IO.File]::WriteAllText($patchedTargets, (Read-Template $targetsName))
      $patchedFiles += $patchedTargets
    }

    $nuspec = [xml](Read-Template $nuspecName)
    $metadata = $nuspec.package.metadata
    $metadata.version = $version
    $metadata.repository.branch = $branch
    if ($null -ne $commit) {
      $metadata.repository.SetAttribute("commit", $commit)
    }

    # Companion packages must match the exact same build
    foreach ($dependency in @($nuspec.GetElementsByTagName('dependency'))) {
      $dependency.SetAttribute('version', "[$version]")
    }

    $patchedNuspec = "$PSScriptRoot\$($nuspecName -replace '\.nuspec$', '.Patched.nuspec')"
    $nuspec.Save($patchedNuspec)
    $patchedFiles += $patchedNuspec

    Write-Host "Creating nuget package $($metadata.id)..." -ForegroundColor Magenta
    .\Tools\nuget.exe pack $patchedNuspec -OutputDirectory .\Output -BasePath $PSScriptRoot

    if ($LastExitCode -ne 0) {
      throw "Creating nuget package $($metadata.id) failed!"
    }
  }
  finally {
    Remove-Item -Path $patchedFiles -ErrorAction SilentlyContinue
  }
}

if ($Linkage -eq 'Static') {
  New-Package 'Axodox.Common.Static.nuspec' 'Axodox.Common.Static.targets'
  New-Package 'Axodox.Common.Static.Symbols.nuspec' 'Axodox.Common.Static.Symbols.targets'
}
else {
  New-Package 'Axodox.Common.nuspec'
}
