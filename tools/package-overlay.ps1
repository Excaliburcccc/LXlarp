# Package only our binaries and metadata. No runtime DLLs, settings or game files.
param([Parameter(Mandatory)][string]$Bin, [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$version = (Get-Content -Raw -LiteralPath "$root\VERSION").Trim()
if ($version -cnotmatch '^(0|[1-9][0-9]{0,5})(\.(0|[1-9][0-9]{0,5})){2}$') { throw 'Invalid VERSION' }
$tag = "lxlarp-$version"
$cache = Get-Content -LiteralPath "$Bin\CMakeCache.txt"
foreach ($entry in @('CMAKE_BUILD_TYPE:STRING=RelWithDebInfo','LXLARP_RELEASE:BOOL=ON','LARP_CPP_GPU:BOOL=ON','LARP_RUST_GPU:BOOL=OFF')) {
  if ($cache -cnotcontains $entry) { throw "Expected $entry in CMakeCache.txt" }
}
$commit = git -C $root rev-parse --short HEAD
if ($LASTEXITCODE) { throw 'Cannot identify checkout' }
$build = & "$Bin\larp.exe" --version
if ($LASTEXITCODE -ne 0 -or !($build -cmatch ("^" + [regex]::Escape("LXlarp++ $tag ($commit) ")))) {
  throw "Expected LXlarp++ $tag ($commit). Reconfigure and rebuild."
}
$dir = [IO.Directory]::CreateDirectory($Output).FullName
$name = "$tag-windows-nvidia-overlay.zip"
$zip = Join-Path $dir $name
if ((Test-Path -LiteralPath $zip) -or (Test-Path -LiteralPath "$zip.sha256")) { throw "Output already exists for $tag" }
function Add-OverlayText($Archive, $Path, $Value) {
  $writer = [IO.StreamWriter]::new($Archive.CreateEntry($Path).Open())
  try { $writer.WriteLine($Value) } finally { $writer.Dispose() }
}

# Use an explicit allowlist. Never copy a build tree, a game installation or user settings.
$archive = [IO.Compression.ZipFile]::Open($zip, [IO.Compression.ZipArchiveMode]::Create)
try {
  foreach ($file in @('LarpNeo.exe','larp.exe','LICENSE','THIRD-PARTY-NOTICES.md')) {
    $source = if ($file.EndsWith('.exe')) { $Bin } else { $root }
    $folder = if ($file -eq 'larp.exe') { 'LarpNeo/bin' } else { 'LarpNeo' }
    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, "$source\$file", "$folder/$file")
  }
  Add-OverlayText $archive 'LarpNeo/bin/package.txt' $tag
  Add-OverlayText $archive 'LarpNeo/BUILD.txt' @"
LXlarp++ $version (Windows NVIDIA) - experimental developer overlay
Build: $tag ($commit)
Requires the clean Neo Test 8 Windows NVIDIA FULL runtime. Use a fresh cache.
Source: https://github.com/leixner/LXlarp/commit/$commit
"@
} finally { $archive.Dispose() }
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
"$hash  $name" | Set-Content -LiteralPath "$zip.sha256" -Encoding ascii
Write-Output "$hash  $zip"
