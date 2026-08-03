# CordQuest - core state, XP math, quest selection.
# Pure ASCII source on purpose: Windows PowerShell 5.1 mis-decodes BOM-less
# UTF-8 script files, so every glyph is built from [char] codes instead.

$Global:CQ = @{}
$Global:CQ.Root      = Split-Path -Parent $PSScriptRoot
$Global:CQ.RepoRoot  = Split-Path -Parent (Split-Path -Parent $Global:CQ.Root)
$Global:CQ.StatePath  = Join-Path $Global:CQ.Root 'state.json'
$Global:CQ.QuestPath  = Join-Path $Global:CQ.Root 'quests.json'
$Global:CQ.ConfigPath = Join-Path $Global:CQ.Root 'config.json'

$Global:CQ.Glyph = @{
    Heavy  = [string][char]0x2550
    Light  = [string][char]0x2500
    Full   = [string][char]0x2588
    Empty  = [string][char]0x2591
    Star   = [string][char]0x2605
    Arrow  = [string][char]0x00BB
    Bullet = [string][char]0x2022
    Check  = [string][char]0x221A
}

$Global:CQ.Rarity = [ordered]@{
    Common    = @{ Xp = 15;  Minutes = 5;  Console = 'DarkGray'; Hex = '#9AA4B0' }
    Uncommon  = @{ Xp = 30;  Minutes = 10; Console = 'Green';    Hex = '#4ADE80' }
    Rare      = @{ Xp = 55;  Minutes = 15; Console = 'Cyan';     Hex = '#38BDF8' }
    Epic      = @{ Xp = 95;  Minutes = 25; Console = 'Magenta';  Hex = '#C084FC' }
    Legendary = @{ Xp = 160; Minutes = 40; Console = 'Yellow';   Hex = '#FBBF24' }
}

$Global:CQ.Ranks = @(
    'Uninitialized', 'Header Scribe', 'Pointer Apprentice', 'RAII Adherent',
    'Template Dabbler', 'Const Correct', 'Move Semanticist', 'Coroutine Wrangler',
    'Lifetime Auditor', 'Zero-Overhead Adept', 'Concept Architect',
    'Executor of Executors', 'UB Whisperer', 'Committee Menace', 'Rule of Zero'
)

$Global:CQ.Trophies = @(
    @{ Id = 'first-blood'; Name = 'First Blood';      Hint = 'Complete your first quest.' }
    @{ Id = 'ten-down';    Name = 'Ten Down';         Hint = 'Complete 10 quests.' }
    @{ Id = 'fifty-down';  Name = 'Half Century';     Hint = 'Complete 50 quests.' }
    @{ Id = 'streak-3';    Name = 'Three-Day Forge';  Hint = 'Hold a 3-day streak.' }
    @{ Id = 'streak-7';    Name = 'Week of Iron';     Hint = 'Hold a 7-day streak.' }
    @{ Id = 'speedrun';    Name = 'Speedrunner';      Hint = 'Earn 5 Swift Strike bonuses.' }
    @{ Id = 'combo-5';     Name = 'On Fire';          Hint = 'Reach a 5x session combo.' }
    @{ Id = 'boss';        Name = 'Boss Slayer';      Hint = 'Fell a Legendary quest.' }
    @{ Id = 'night-owl';   Name = 'Night Owl';        Hint = 'Finish a quest after 01:00.' }
    @{ Id = 'no-snooze';   Name = 'Ever Ready';       Hint = 'Accept 5 summons in a row.' }
)

function Get-CQConfig
{
    $default = [pscustomobject]@{
        IntervalMinutes     = 45
        JitterMinutes       = 12
        ComboWindowMin      = 25
        IdleSkipMinutes     = 12
        ForgeDirection      = 'Right'
        QuietHours          = @()
        # Process names (no .exe) that mean "already deep in it - do not
        # interrupt". Checked against the FOREGROUND window only, so merely
        # having these open in the background never blocks a summons.
        SkipWhenForeground  = @('devenv')
        Apps                = [pscustomobject]@{
            VisualStudio  = ''
            GitExtensions = ''
            VSCode        = ''
            Terminal      = ''
        }
    }

    if (Test-Path $Global:CQ.ConfigPath)
    {
        $cfg = Get-Content -Raw -Encoding UTF8 $Global:CQ.ConfigPath | ConvertFrom-Json

        # backfill keys added after this config file was written, so upgrading
        # never silently loses a feature to a $null setting
        $added = $false
        foreach ($p in $default.PSObject.Properties)
        {
            if ($null -eq $cfg.PSObject.Properties[$p.Name])
            {
                Add-Member -InputObject $cfg -NotePropertyName $p.Name -NotePropertyValue $p.Value
                $added = $true
            }
        }
        if ($added) { Save-CQConfig $cfg }
        return $cfg
    }

    Save-CQConfig $default
    return $default
}

function Save-CQConfig($cfg)
{
    $cfg | ConvertTo-Json -Depth 6 | Out-File -FilePath $Global:CQ.ConfigPath -Encoding utf8
}

function New-CQState
{
    return [pscustomobject]@{
        Xp             = 0
        TotalXp        = 0
        Level          = 1
        Streak         = 0
        BestStreak     = 0
        LastQuestDate  = ''
        Combo          = 0
        BestCombo      = 0
        LastCompleted  = ''
        AcceptStreak   = 0
        SwiftCount     = 0
        Completed      = @()
        Trophies       = @()
        BountyDate     = ''
        BountyId       = ''
        Active         = $null
    }
}

function Get-CQState
{
    if (-not (Test-Path $Global:CQ.StatePath))
    {
        $s = New-CQState
        Save-CQState $s
        return $s
    }

    $s = Get-Content -Raw -Encoding UTF8 $Global:CQ.StatePath | ConvertFrom-Json
    $s.Completed = @($s.Completed)
    $s.Trophies  = @($s.Trophies)
    return $s
}

function Save-CQState($state)
{
    # -InputObject, not the pipeline: piping unrolls collections and mangles the
    # shape (a one-element array comes back as a bare object, and an explicit
    # array wrapper comes back nested).
    ConvertTo-Json -InputObject $state -Depth 8 | Out-File -FilePath $Global:CQ.StatePath -Encoding utf8
}

# PS 5.1 hands a JSON array to the pipeline as ONE object rather than
# enumerating it, so `@(... | ConvertFrom-Json)` yields an array-of-one-array.
# Round-tripping that shape through ConvertTo-Json produces a {value,Count}
# wrapper, which then poisons every later read. Normalise on the way in.
function Expand-CQArray($parsed)
{
    $items = @($parsed)
    while ($items.Count -eq 1 -and $null -ne $items[0])
    {
        $inner = $items[0]
        if ($inner -is [System.Collections.IEnumerable] -and $inner -isnot [string])
        {
            $items = @($inner)
            continue
        }
        if ($null -ne $inner.PSObject.Properties['value'] -and
            $null -ne $inner.PSObject.Properties['Count'])
        {
            $items = @($inner.value)
            continue
        }
        break
    }
    return $items
}

function Get-CQQuests
{
    $raw = Get-Content -Raw -Encoding UTF8 $Global:CQ.QuestPath | ConvertFrom-Json
    return (Expand-CQArray $raw)
}

function Save-CQQuests($quests)
{
    $flat = Expand-CQArray $quests
    ConvertTo-Json -InputObject $flat -Depth 6 | Out-File -FilePath $Global:CQ.QuestPath -Encoding utf8
}

# --- progression math -------------------------------------------------------

function Get-CQXpToNext([int]$level)
{
    return 100 + (60 * ($level - 1))
}

function Get-CQRank([int]$level)
{
    $ranks = $Global:CQ.Ranks
    if ($level -le $ranks.Count) { return $ranks[$level - 1] }
    $extra = [math]::Floor(($level - 1) / $ranks.Count)
    return ($ranks[($level - 1) % $ranks.Count] + (' ' + ($Global:CQ.Glyph.Star * [math]::Min($extra, 3))))
}

function Get-CQStreakMultiplier([int]$streak)
{
    if ($streak -le 1) { return 1.0 }
    return [math]::Min(1.5, 1.0 + (0.1 * ($streak - 1)))
}

function Get-CQComboMultiplier([int]$combo)
{
    if ($combo -le 1) { return 1.0 }
    return [math]::Min(2.0, 1.0 + (0.25 * ($combo - 1)))
}

# Rolls the reward for a quest given current state. Returns a breakdown so the
# UI can show *why* the number is what it is - that is most of the dopamine.
function Get-CQReward($state, $quest, [int]$elapsedSeconds = -1)
{
    $rarity = $Global:CQ.Rarity[$quest.Rarity]
    if ($null -eq $rarity) { $rarity = $Global:CQ.Rarity['Common'] }

    $base   = [int]$rarity.Xp
    $combo  = Get-CQComboMultiplier ([int]$state.Combo + 1)
    $streak = Get-CQStreakMultiplier ([int]$state.Streak)
    $bounty = 1.0
    if ($state.BountyId -eq $quest.Id -and $state.BountyDate -eq (Get-Date -Format 'yyyy-MM-dd'))
    {
        $bounty = 2.0
    }

    $swift = 0
    $target = [int]$quest.Minutes
    if ($target -le 0) { $target = [int]$rarity.Minutes }
    if ($elapsedSeconds -ge 0 -and $elapsedSeconds -lt ($target * 60))
    {
        $swift = [int][math]::Round($base * 0.25)
    }

    $total = [int][math]::Round(($base * $combo * $streak * $bounty)) + $swift

    return [pscustomobject]@{
        Base       = $base
        Combo      = $combo
        Streak     = $streak
        Bounty     = $bounty
        Swift      = $swift
        Total      = $total
        TargetMins = $target
    }
}

function Get-CQTodayBounty($state, $quests)
{
    $today = Get-Date -Format 'yyyy-MM-dd'
    if ($state.BountyDate -eq $today -and $state.BountyId)
    {
        $hit = $quests | Where-Object { $_.Id -eq $state.BountyId -and -not $_.Done }
        if ($hit) { return $state.BountyId }
    }

    $open = @($quests | Where-Object { -not $_.Done })
    if ($open.Count -eq 0) { return '' }

    $pick = $open | Get-Random
    $state.BountyDate = $today
    $state.BountyId   = $pick.Id
    Save-CQState $state
    return $pick.Id
}

# Weighted pick: prefers cheap quests when the combo is cold (easy to say yes
# to), and lets bigger ones surface once you are warmed up.
function Select-CQQuest($state, $quests)
{
    $open = @($quests | Where-Object { -not $_.Done })
    if ($open.Count -eq 0) { return $null }

    $bountyId = Get-CQTodayBounty $state $quests
    $combo    = [int]$state.Combo

    $pool = @()
    foreach ($q in $open)
    {
        $weight = switch ($q.Rarity)
        {
            'Common'    { 40 }
            'Uncommon'  { 30 }
            'Rare'      { 18 + (6 * [math]::Min($combo, 3)) }
            'Epic'      { 8  + (6 * [math]::Min($combo, 3)) }
            'Legendary' { 2  + (5 * [math]::Min($combo, 3)) }
            default     { 20 }
        }
        if ($q.Id -eq $bountyId) { $weight = $weight * 3 }
        if ($q.Id -eq $state.LastCompleted) { $weight = 1 }

        for ($i = 0; $i -lt $weight; $i++) { $pool += $q }
    }

    if ($pool.Count -eq 0) { return ($open | Get-Random) }
    return ($pool | Get-Random)
}

# --- completion -------------------------------------------------------------

function Complete-CQQuest($state, $quests, $quest, [int]$elapsedSeconds)
{
    $reward = Get-CQReward $state $quest $elapsedSeconds
    $today  = Get-Date -Format 'yyyy-MM-dd'
    $now    = Get-Date

    # daily streak
    if ($state.LastQuestDate -ne $today)
    {
        $yesterday = (Get-Date).AddDays(-1).ToString('yyyy-MM-dd')
        if ($state.LastQuestDate -eq $yesterday) { $state.Streak = [int]$state.Streak + 1 }
        else { $state.Streak = 1 }
        $state.LastQuestDate = $today
    }
    if ([int]$state.Streak -gt [int]$state.BestStreak) { $state.BestStreak = [int]$state.Streak }

    # session combo
    $state.Combo = [int]$state.Combo + 1
    if ([int]$state.Combo -gt [int]$state.BestCombo) { $state.BestCombo = [int]$state.Combo }

    if ($reward.Swift -gt 0) { $state.SwiftCount = [int]$state.SwiftCount + 1 }

    $levelsGained = 0
    $state.Xp      = [int]$state.Xp + $reward.Total
    $state.TotalXp = [int]$state.TotalXp + $reward.Total
    while ([int]$state.Xp -ge (Get-CQXpToNext ([int]$state.Level)))
    {
        $state.Xp    = [int]$state.Xp - (Get-CQXpToNext ([int]$state.Level))
        $state.Level = [int]$state.Level + 1
        $levelsGained++
    }

    $state.LastCompleted = $quest.Id
    $state.Completed = @($state.Completed) + @([pscustomobject]@{
        Id      = $quest.Id
        Title   = $quest.Title
        Rarity  = $quest.Rarity
        Xp      = $reward.Total
        At      = $now.ToString('s')
        Seconds = $elapsedSeconds
    })

    if (-not $quest.Repeatable)
    {
        foreach ($q in $quests) { if ($q.Id -eq $quest.Id) { $q.Done = $true } }
        Save-CQQuests $quests
    }

    $new = Update-CQTrophies $state $quest $reward $now
    $state.Active = $null
    Save-CQState $state

    return [pscustomobject]@{
        Reward       = $reward
        LevelsGained = $levelsGained
        NewTrophies  = $new
    }
}

function Update-CQTrophies($state, $quest, $reward, $now)
{
    $have  = @($state.Trophies)
    $count = @($state.Completed).Count

    $conditions = [ordered]@{
        'first-blood' = ($count -ge 1)
        'ten-down'    = ($count -ge 10)
        'fifty-down'  = ($count -ge 50)
        'streak-3'    = ([int]$state.Streak -ge 3)
        'streak-7'    = ([int]$state.Streak -ge 7)
        'speedrun'    = ([int]$state.SwiftCount -ge 5)
        'combo-5'     = ([int]$state.Combo -ge 5)
        'boss'        = ($quest.Rarity -eq 'Legendary')
        'night-owl'   = ($now.Hour -ge 1 -and $now.Hour -lt 5)
        'no-snooze'   = ([int]$state.AcceptStreak -ge 5)
    }

    $earned = @()
    foreach ($id in $conditions.Keys)
    {
        if ($conditions[$id] -and ($have -notcontains $id))
        {
            $have += $id
            $earned += ($Global:CQ.Trophies | Where-Object { $_.Id -eq $id })
        }
    }

    $state.Trophies = $have
    return $earned
}

function Reset-CQComboIfStale($state)
{
    $cfg = Get-CQConfig
    $last = @($state.Completed) | Select-Object -Last 1
    if ($null -eq $last) { return }
    $age = (Get-Date) - [datetime]$last.At
    if ($age.TotalMinutes -gt [int]$cfg.ComboWindowMin -and [int]$state.Combo -gt 0)
    {
        $state.Combo = 0
        Save-CQState $state
    }
}
