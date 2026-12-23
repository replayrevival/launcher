# Shared by sync_publish.ps1 and package.ps1.

# Lists text that must not appear in a public copy: the current user's name and profile path, and any per-user profile path.
# (third_party and .git are skipped.)
function Find-PersonalText {
    param([Parameter(Mandatory)][string]$Root)
    $patterns = @([regex]::Escape($env:USERNAME), [regex]::Escape($env:USERPROFILE), '[A-Za-z]:\\Users\\[^\\ ]+')
    Get-ChildItem $Root -Recurse -File |
        Where-Object { $_.FullName -notmatch '\\third_party\\|\\\.git\\' -and $_.Extension -notin '.exe', '.dll', '.png', '.ttf', '.zip' } |
        Select-String -Pattern $patterns -List
}

# capabilities.json must list what the game exe reports. From build c490 the exe holds "STE_FEATURES=a,b,c;"; for older builds pass
# -Reference (a capabilities.json known to belong to that build). Returns the problem as text, or nothing when the two sets are equal.
function Test-Capabilities([string]$GameExe, [string]$CapFile, [string]$Reference) {
    $text = [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($GameExe))
    $m = [regex]::Match($text, 'STE_FEATURES=([a-z0-9_]+(,[a-z0-9_]+)*);')
    if ($m.Success) { $want = $m.Groups[1].Value.Split(','); $from = 'the game exe' }
    elseif ($Reference) { $want = @((Get-Content $Reference -Raw | ConvertFrom-Json).features); $from = $Reference }
    else { return "this game exe does not list its features: pass -CapsReference with the capabilities.json that belongs to this build" }
    if (-not (Test-Path $CapFile)) { return "no capabilities.json at $CapFile" }
    $have = @((Get-Content $CapFile -Raw | ConvertFrom-Json).features)
    $missing = @($want | Where-Object { $have -notcontains $_ }); $extra = @($have | Where-Object { $want -notcontains $_ })
    if ($missing -or $extra) { return "capabilities.json does not match $from. Missing: $($missing -join ', '). Extra: $($extra -join ', '). ($CapFile)" }
}
