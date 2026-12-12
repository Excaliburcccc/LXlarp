# Windows PowerShell 5.1 or PowerShell 7. Only install missing pinned files.
param([ValidateSet('base','agility','dlss','graphics')][string]$Group = 'graphics',
      [string]$Destination = $PSScriptRoot, [string]$Cache, [switch]$VerifyOnly)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = (Resolve-Path -LiteralPath $Destination).Path
$groups = if ($Group -eq 'graphics') { 'agility','dlss' } else { $Group }
$manifest = Get-Content -LiteralPath "$PSScriptRoot\runtime.json" -Raw | ConvertFrom-Json
function Assert-PinnedFile([string]$Path, [string]$Hash) {
  if ($Hash -notmatch '^[0-9a-f]{64}$' -or !(Test-Path -LiteralPath $Path -PathType Leaf) -or
      (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Hash) {
    throw "Missing or unexpected file: $Path. Check the package or extract into a fresh folder."
  }
}
foreach ($component in $groups) {
  $libraries = @($manifest | Where-Object { $_.group -eq $component })
  if (!$libraries.Count) { throw "No manifest entries for $component" }
  foreach ($lib in $libraries) {
    if (!$lib.files.Count -or $lib.url -notmatch '^https://') { throw 'Invalid runtime manifest' }
    $pending = @()
    foreach ($item in $lib.files) {
      if ($item.path -notmatch '^(bin|licenses)/([a-z0-9_-]+/)*[a-z0-9_-]+\.(dll|txt|md)$') { throw 'Invalid file path' }
      $path = Join-Path $root $item.path
      if ($VerifyOnly -or (Test-Path -LiteralPath $path)) { Assert-PinnedFile $path $item.sha256 }
      else { $pending += $item }
    }
    if (!$pending.Count) { continue }
    $scratch = [IO.Path]::GetTempFileName()
    $archive = $null
    try {
      $source = $scratch
      if ($Cache) {
        [void][IO.Directory]::CreateDirectory($Cache)
        $source = Join-Path $Cache $lib.sha256
      }
      if (!$Cache -or !(Test-Path -LiteralPath $source)) {
        Write-Output "Fetching $($lib.url)"
        Invoke-WebRequest -UseBasicParsing -Uri $lib.url -OutFile $scratch
        Assert-PinnedFile $scratch $lib.sha256
        if ($Cache) { Copy-Item -LiteralPath $scratch -Destination $source }
      }
      Assert-PinnedFile $source $lib.sha256
      foreach ($item in $pending) {
        $path = Join-Path $root $item.path
        [void][IO.Directory]::CreateDirectory((Split-Path $path))
        $temp = "$path.$([guid]::NewGuid()).part"
        try {
          if ($item.entry) {
            if (!$archive) { $archive = [IO.Compression.ZipFile]::OpenRead($source) }
            $entry = $archive.GetEntry($item.entry)
            if (!$entry) { throw "Missing archive entry: $($item.entry)" }
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$temp)
          } else { [IO.File]::Copy($source,$temp) }
          Assert-PinnedFile $temp $item.sha256
          [IO.File]::Move($temp,$path)
        } finally { if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp } }
      }
    } finally {
      if ($archive) { $archive.Dispose() }
      Remove-Item -LiteralPath $scratch
    }
  }
  Write-Output "Verified $component files."
}
