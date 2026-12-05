# ScreenSaver v0.6.0 · Build 22 · 2026-12-05
# Veröffentlicht auf GitHub (housi666/ScreenSaver): Code pushen und neues Release mit dem Installer aus fertig\.
# Aufruf über veroeffentlichen.bat. Vorher build.bat ausführen.
# Das Release heisst vX.Y.Z (Tag), die Datei ScreenSaver-Setup-vX.Y.Z-BuildN.exe (daraus liest die Update-Funktion Version und Build).
# Der Text kommt aus Changelog.txt. Danach werden ältere Releases gelöscht, die Tags bleiben (Regelwerk P60).
$ErrorActionPreference = 'Stop'
$top = Split-Path -Parent $PSScriptRoot           # ...\ScreenSaver
$repo = 'housi666/ScreenSaver'
Set-Location $top

try {
    # 1. Version und Build aus Source\Version.h
    $vt = [System.IO.File]::ReadAllText((Join-Path $top 'Source\Version.h'))
    $ver = [regex]::Match($vt, '#define BSL_VERSION\s+"([^"]+)"').Groups[1].Value
    $bld = [regex]::Match($vt, '#define BSL_BUILD\s+"(\d+)"').Groups[1].Value
    if (-not $ver -or -not $bld) { throw 'Version oder Build in Source\Version.h nicht gefunden.' }
    $setup = Join-Path $top ("fertig\ScreenSaver-Setup-v{0}-Build{1}.exe" -f $ver, $bld)
    if (-not (Test-Path $setup)) { throw "Installer nicht gefunden: $setup – zuerst build.bat ausführen." }
    Write-Host "Veröffentliche ScreenSaver v$ver · Build $bld"

    # 2. GitHub CLI
    $gh = (Get-Command gh -ErrorAction SilentlyContinue).Source
    if (-not $gh -and (Test-Path 'C:\Program Files\GitHub CLI\gh.exe')) { $gh = 'C:\Program Files\GitHub CLI\gh.exe' }
    if (-not $gh) { throw 'GitHub CLI fehlt. Einmal installieren: winget install GitHub.cli, danach gh auth login' }

    # 3. Release-Text aus Changelog.txt (Abschnitt dieser Version)
    $zeilen = [System.IO.File]::ReadAllLines((Join-Path $top 'Changelog.txt'), [System.Text.Encoding]::UTF8)
    $kopf = "v$ver · Build $bld "
    $text = New-Object System.Collections.Generic.List[string]
    $drin = $false
    foreach ($z in $zeilen) {
        if ($z.StartsWith($kopf)) { $drin = $true; continue }
        if ($drin) { if ($z.Trim() -eq '') { break }; $text.Add($z) }
    }
    if ($text.Count -eq 0) { $text.Add("ScreenSaver v$ver · Build $bld") }
    $text.Add('')
    $text.Add('Installer herunterladen und ausführen, danach im Windows-Dialog «Bildschirmschonereinstellungen» ScreenSaver auswählen. Oder im Programm: Einstellungen → Update → «Update suchen».')
    $notes = Join-Path $env:TEMP 'screensaver_release.txt'
    [System.IO.File]::WriteAllLines($notes, $text, (New-Object System.Text.UTF8Encoding($false)))

    # 4. Code committen und pushen
    $ErrorActionPreference = 'Continue'
    git add -A
    git diff --cached --quiet
    if ($LASTEXITCODE -ne 0) {
        git commit -q -m "ScreenSaver v$ver · Build $bld" -m "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
    }
    git push -q origin HEAD 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) { throw 'git push fehlgeschlagen.' }

    # 5. Release mit dem Installer
    $tag = "v$ver"
    & $gh release view $tag --repo $repo *> $null
    if ($LASTEXITCODE -eq 0) { throw "Release $tag gibt es schon. Zuerst Version erhöhen." }
    & $gh release create $tag $setup --repo $repo --title "ScreenSaver v$ver · Build $bld" --notes-file $notes --latest
    if ($LASTEXITCODE -ne 0) { throw 'Release konnte nicht erstellt werden.' }

    # 6. Ältere Releases löschen, nur das neueste bleibt online (Regelwerk P60).
    #    Die Tags bleiben als Geschichte im Repo erhalten (kein --cleanup-tag).
    $alte = & $gh release list --repo $repo --limit 200 --json tagName --jq '.[].tagName' 2>$null
    foreach ($t in $alte) {
        $t = "$t".Trim()
        if ($t -and $t -ne $tag) {
            & $gh release delete $t --repo $repo --yes 2>$null
            if ($LASTEXITCODE -eq 0) { Write-Host "Altes Release gelöscht: $t" }
        }
    }
    $ErrorActionPreference = 'Stop'
    Write-Host ''
    Write-Host "Fertig: https://github.com/$repo/releases/tag/$tag" -ForegroundColor Green
}
catch {
    Write-Host ''
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
