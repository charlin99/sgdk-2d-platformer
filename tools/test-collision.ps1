$ErrorActionPreference = 'Stop'
$root = Join-Path (Split-Path $PSScriptRoot -Parent) 'tmp/collision-test'
foreach ($dir in @('res','src','inc')) { New-Item -ItemType Directory -Force (Join-Path $root $dir) | Out-Null }
function Write-Fixture($path, $text) { [IO.File]::WriteAllText((Join-Path $root $path), $text) }
Write-Fixture 'res/resources.res' 'MAP test_map "test.tmx" LevelDesign BEST'
$tileset = '<tileset tilecount="6">'
$id = 0
foreach ($kind in @('none','solid','one_way','spike_floor','spike_ceiling','spike_wall')) {
    $tileset += "<tile id=`"$id`"><properties><property name=`"collision`" value=`"$kind`"/></properties></tile>"
    $id++
}
$tileset += '</tileset>'
Write-Fixture 'res/test.tsx' $tileset
# Empty cell, all types, H/V flips; firstgid differs from one.
Write-Fixture 'res/test.tmx' '<map infinite="0" tilewidth="8" tileheight="8" width="10" height="1"><tileset firstgid="10" source="test.tsx"/><layer name="LevelDesign" width="10" height="1"><data encoding="csv">0,10,11,12,13,14,15,1073741837,1073741838,2147483663</data></layer></map>'
& "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root
$generated = [IO.File]::ReadAllText((Join-Path $root 'src/collision_data.c'))
if (-not $generated.Contains('0,0,1,2,3,4,5,4,3,5,')) { throw 'Incorrect collision types or flipped spikes' }
$generatedHeader = [IO.File]::ReadAllText((Join-Path $root 'inc/collision_data.h'))
if (-not $generatedHeader.Contains('#define TEST_MAP_WIDTH_PIXELS 80')) { throw 'Map width was not exported in pixels' }
$timestamp = (Get-Item (Join-Path $root 'src/collision_data.c')).LastWriteTimeUtc
& "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root
if ((Get-Item (Join-Path $root 'src/collision_data.c')).LastWriteTimeUtc -ne $timestamp) { throw 'Unchanged output was rewritten' }
# Every H/V/diagonal combination preserves full solid and empty cells.
$originalMap = [IO.File]::ReadAllText((Join-Path $root 'res/test.tmx'))
$rotatedCells = foreach ($flags in @(0,536870912,1073741824,1610612736,2147483648,2684354560,3221225472,3758096384)) {
    ([uint64]$flags + 10).ToString()
    ([uint64]$flags + 11).ToString()
}
$rotationMap = '<map infinite="0" tilewidth="8" tileheight="8" width="16" height="1"><tileset firstgid="10" source="test.tsx"/><layer name="LevelDesign" width="16" height="1"><data encoding="csv">' + ($rotatedCells -join ',') + '</data></layer></map>'
Write-Fixture 'res/test.tmx' $rotationMap
& "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root
if (-not ([IO.File]::ReadAllText((Join-Path $root 'src/collision_data.c'))).Contains('0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,')) { throw 'Rotated solid/empty cells changed collision' }
Write-Fixture 'res/test.tmx' ($rotationMap.Replace(($rotatedCells -join ','), '536870924,' + (($rotatedCells | Select-Object -Skip 1) -join ',')))
$rejected = $false
try { & "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root } catch { $rejected = $true }
if (-not $rejected) { throw 'Unsupported diagonal one-way platform was accepted' }
Write-Fixture 'res/test.tmx' $originalMap
# Changing one property must change all occurrences without touching graphics.
Write-Fixture 'res/test.tsx' ($tileset.Replace('value="solid"','value="none"'))
& "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root
if (-not ([IO.File]::ReadAllText((Join-Path $root 'src/collision_data.c'))).Contains('0,0,0,2,3,4,5,4,3,5,')) { throw 'Property change was not exported' }
Write-Fixture 'res/test.tsx' ($tileset.Replace('value="solid"','value="typo"'))
$rejected = $false
try { & "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root } catch { $rejected = $true }
if (-not $rejected) { throw 'Invalid property was accepted' }
Write-Fixture 'res/test.tsx' ($tileset.Replace('<property name="collision" value="solid"/>',''))
$rejected = $false
try { & "$PSScriptRoot/generate-collision.ps1" -ProjectRoot $root } catch { $rejected = $true }
if (-not $rejected) { throw 'Missing property was accepted' }
Write-Output 'PASS: collision types, empty cells, firstgid, flips, solid/empty rotations, directional rotation rejection, property edits, stable output, invalid/missing properties.'
