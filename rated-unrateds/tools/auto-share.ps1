# Uploads the owner's ratings to GitHub if they changed. Windows runs this every few minutes,
# with the scheduled task called "Rated Unrateds upload".
# It waits until the ratings haven't changed for a minute, so you can finish what you're doing.
# -Save reads a different save file, for testing.
param([string]$Save)
$ErrorActionPreference = 'Stop'
$project = Split-Path $PSScriptRoot
$public = Join-Path (Split-Path $project) 'geometry-dash-mods'
$log = Join-Path $project 'build\auto-share.log'
$waiting = Join-Path $public '.git\ratings-waiting' # this file is here when an upload didn't finish
$env:GIT_TERMINAL_PROMPT = '0'
$env:GCM_INTERACTIVE = 'never'

function Write-Log($text) {
	New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
	Add-Content $log "$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') $text" -Encoding utf8
}
function Invoke-Git {
	$result = & git @args
	if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' ') didn't work" }
	$result
}

try {
	if (-not $Save) {
		$path = "$env:LOCALAPPDATA\GeometryDash\geode\mods\davidpopstarloppy.rated-unrateds\saved.json"
		if (-not (Test-Path $path)) { exit } # nothing was saved yet
		$file = Get-Item $path
		if ((Get-Date) - $file.LastWriteTime -lt [TimeSpan]::FromMinutes(1)) { exit }
	}

	# If someone is in the middle of changing the code, try again later.
	foreach ($folder in $project, $public) {
		if (Invoke-Git -C $folder status --porcelain) { exit }
		if ((Invoke-Git -C $folder branch --show-current) -ne 'main') { exit }
	}

	$options = @{}
	if ($Save) { $options.Save = $Save }
	$result = @(& (Join-Path $PSScriptRoot 'share-ratings.ps1') @options)
	if ($result[-1] -ne 'No changes.') {
		Write-Log ($result -join ' ')
		Invoke-Git -C $project commit -q -m "Share the newest ratings" -m ($result -join "`n") -- resources/ratings.json
		New-Item -ItemType File -Force $waiting | Out-Null
	}
	if (-not (Test-Path $waiting)) { exit }

	Push-Location $public
	Invoke-Git subtree pull -q --prefix=rated-unrateds $project main -m 'Share the newest Rated Unrateds' | Out-Null
	Invoke-Git push -q origin main
	Pop-Location
	Remove-Item $waiting
	Write-Log 'Uploaded!'
}
catch {
	Write-Log "Problem: $_"
	exit 1
}
