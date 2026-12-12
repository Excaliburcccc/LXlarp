# Run the pinned project's standalone shader compiler driver in a fresh source export.
param([Parameter(Mandatory)][string]$Work, [string]$Source = "$PSScriptRoot\..\third_party\larp")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$pin = git -C $root rev-parse HEAD:third_party/larp
if ($LASTEXITCODE -or $pin -notmatch '^[a-f0-9]{40}$') { throw 'Cannot determine pinned LarpCity revision' }
if (Test-Path -LiteralPath $Work) { throw "Use a fresh shader work directory: $Work" }
$Work = [IO.Directory]::CreateDirectory($Work).FullName
git -C $Source archive --format=zip "--output=$Work\source.zip" $pin shaders apps/larp/build.rs apps/larp/build_support LICENSE
if ($LASTEXITCODE) { throw "Initialize third_party/larp at $pin" }
[IO.Compression.ZipFile]::ExtractToDirectory("$Work\source.zip", "$Work\src")
$previous = $env:CARGO_MANIFEST_DIR
try {
  $env:CARGO_MANIFEST_DIR = "$Work\src\apps\larp"
  rustc +1.98.1-x86_64-pc-windows-msvc --edition=2024 "$env:CARGO_MANIFEST_DIR\build.rs" -o "$Work\compile.exe"
  if ($LASTEXITCODE) { throw 'Shader driver build failed' }
  & "$Work\compile.exe"
  if ($LASTEXITCODE) { throw 'Shader compilation failed' }
} finally { $env:CARGO_MANIFEST_DIR = $previous }
$pack = "$Work\src\target\shader-replace"
$files = @(Get-ChildItem -LiteralPath $pack -File -Recurse)
if ($files.Count -ne 243) { throw "Expected 243 shader files at $pin, got $($files.Count)" }
foreach ($file in $files) {
  if (!$file.Length -or $file.Extension -notin '.dxil','.interface','.views') { throw "Bad shader output $file" }
}
Write-Output "Built $($files.Count) files from $pin"
