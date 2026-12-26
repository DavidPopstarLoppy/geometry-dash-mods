# Copies the owner's map from their save into resources/plan.json, with the next map number.
# Upload plan.json to GitHub afterwards, and everyone gets the new map.
# Close Geometry Dash first, because it only saves the map when it closes.
# -Test writes the new map somewhere else and leaves plan.json alone.
# -Save reads a different save file.
param([string]$Test, [string]$Save = "$env:LOCALAPPDATA\GeometryDash\geode\mods\davidpopstarloppy.level-plan\saved.json")
$ErrorActionPreference = 'Stop'
$plan = Join-Path $PSScriptRoot '..\resources\plan.json'
if (Get-Process GeometryDash -ErrorAction SilentlyContinue) { Write-Warning 'Geometry Dash is open, so newer changes might be missing.' }

$old = [IO.File]::ReadAllText($plan) | ConvertFrom-Json
$mine = [IO.File]::ReadAllText($Save) | ConvertFrom-Json
$paths = 'path-0', 'path-1', 'path-2'
$new = [ordered]@{ map = [int]$old.map }
foreach ($path in $paths) {
	$new[$path] = @(foreach ($level in $mine.$path) {
		[pscustomobject][ordered]@{
			id = $level.id; name = $level.name; after = @($level.after); side = $level.side; x = $level.x; y = $level.y
			face = $level.face; glow = $level.glow; stars = $level.stars; requested = $level.requested; moons = $level.moons
		}
	})
}
$oldIDs = @($paths | ForEach-Object { $old.$_ } | ForEach-Object { $_.id })
$newIDs = @($paths | ForEach-Object { $new[$_] } | ForEach-Object { $_.id })
if ($newIDs.Count -eq 0) { throw 'Your map is empty, so nothing was changed.' }
$paths | ForEach-Object { $new[$_] } | Where-Object { $oldIDs -notcontains $_.id } | ForEach-Object { "Added: $($_.name)" }
$paths | ForEach-Object { $old.$_ } | Where-Object { $newIDs -notcontains $_.id } | ForEach-Object { "Taken out: $($_.name)" }

function Write-Map { (($new | ConvertTo-Json -Depth 6) -replace "`r`n", "`n") -replace '(?m)^ +', "`t" }
if ((Write-Map) -eq ([IO.File]::ReadAllText($plan) -replace "`r`n", "`n")) { 'No changes.'; exit }
$new.map++
$text = Write-Map
if ($Test) { $plan = $Test }
[IO.File]::WriteAllText($plan, $text, (New-Object Text.UTF8Encoding $false))
"Map number $($new.map) has $($newIDs.Count) levels."
