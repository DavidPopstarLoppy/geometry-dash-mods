# Copies the owner's ratings from their save into resources/ratings.json, with the next list number.
# auto-share.ps1 runs this and then uploads it.
# -Test writes the new list somewhere else and leaves ratings.json alone.
# -Save reads a different save file.
param([string]$Test, [string]$Save = "$env:LOCALAPPDATA\GeometryDash\geode\mods\davidpopstarloppy.rated-unrateds\saved.json")
$ErrorActionPreference = 'Stop'
$file = Join-Path $PSScriptRoot '..\resources\ratings.json'

if (-not (Test-Path $Save)) { 'No changes.'; exit }
$old = [IO.File]::ReadAllText($file) | ConvertFrom-Json
$mine = [IO.File]::ReadAllText($Save) | ConvertFrom-Json
if ($mine.PSObject.Properties.Name -notcontains 'ratings') { 'No changes.'; exit } # nothing was rated yet
$levels = @(foreach ($level in $mine.ratings) {
	[pscustomobject][ordered]@{
		id = $level.id; name = $level.name; creator = $level.creator
		difficulty = $level.difficulty; sparks = $level.sparks; platformer = $level.platformer; glow = [int]$level.glow; more = [int]$level.more; between = [int]$level.between; layout = [bool]$level.layout
	}
})
$oldLevels = @($old.levels | Where-Object { $_ })
if ($levels.Count -eq 0 -and $oldLevels.Count -gt 1) { throw 'Your list is empty but it had lots of levels, so nothing was changed.' }
$new = [ordered]@{ list = [int]$old.list; levels = $levels }

function Write-List { (ConvertTo-Json $new -Depth 6 -Compress) + "`n" }
$same = (ConvertTo-Json $levels -Depth 6 -Compress) -eq (ConvertTo-Json $oldLevels -Depth 6 -Compress)
if ($same) { 'No changes.'; exit }
$levels | Where-Object { $oldLevels.id -notcontains $_.id } | ForEach-Object { "Rated: $($_.name)" }
$oldLevels | Where-Object { $levels.id -notcontains $_.id } | ForEach-Object { "Unrated: $($_.name)" }
$new.list++
if ($Test) { $file = $Test }
[IO.File]::WriteAllText($file, (Write-List), (New-Object Text.UTF8Encoding $false))
"List number $($new.list) has $($levels.Count) levels."
