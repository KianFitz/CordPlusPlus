<#
.SYNOPSIS
    CordQuest - a summons loop that pulls you onto the forge desktop for one
    small piece of CordPlusPlus at a time, and pays you for it.

.EXAMPLE
    .\quest.ps1 start           # run the summons loop
    .\quest.ps1 board           # see the quest board + your card
    .\quest.ps1 now             # summon a quest immediately
    .\quest.ps1 forge           # just switch to the forge desktop
    .\quest.ps1 setup           # open the four apps on the forge desktop
#>
[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [ValidateSet('start', 'board', 'now', 'forge', 'back', 'setup', 'add', 'done',
                 'trophies', 'log', 'config', 'reset', 'help')]
    [string]$Command = 'board',

    [Parameter(Position = 1, ValueFromRemainingArguments = $true)]
    [string[]]$Rest,

    [ValidateSet('Common', 'Uncommon', 'Rare', 'Epic', 'Legendary')]
    [string]$Rarity = 'Uncommon',

    [int]$Minutes = 0,
    [string]$Detail = '',
    [switch]$Repeatable,
    [switch]$All,
    [int]$Every = 0
)

$ErrorActionPreference = 'Stop'
try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

. (Join-Path $PSScriptRoot 'lib\Core.ps1')
. (Join-Path $PSScriptRoot 'lib\Desktop.ps1')
. (Join-Path $PSScriptRoot 'lib\Board.ps1')
. (Join-Path $PSScriptRoot 'lib\Ui.ps1')

# ---------------------------------------------------------------------------

function Invoke-CQSummons
{
    $state = Get-CQState
    Reset-CQComboIfStale $state
    $state = Get-CQState

    $quests = Get-CQQuests
    $quest  = Select-CQQuest $state $quests
    if ($null -eq $quest)
    {
        Write-Host '  Board is empty - nothing to summon.' -ForegroundColor DarkYellow
        return 'empty'
    }

    $isBounty = ($quest.Id -eq $state.BountyId -and $state.BountyDate -eq (Get-Date -Format 'yyyy-MM-dd'))
    $choice   = Show-CQSummons $state $quest $isBounty

    if ($choice -eq 'snooze')
    {
        $state.AcceptStreak = 0
        Save-CQState $state
        return 'snooze'
    }
    if ($choice -ne 'accept')
    {
        $state.AcceptStreak = 0
        Save-CQState $state
        return 'skip'
    }

    $state.AcceptStreak = [int]$state.AcceptStreak + 1
    $state.Active = [pscustomobject]@{ Id = $quest.Id; StartedAt = (Get-Date).ToString('s') }
    Save-CQState $state

    Enter-CQForge

    # HUD is created after the switch so the window belongs to the forge desktop
    $hud = Show-CQHud $state $quest

    if ($hud.Result -eq 'done')
    {
        $state   = Get-CQState
        $quests  = Get-CQQuests
        $quest   = $quests | Where-Object { $_.Id -eq $quest.Id } | Select-Object -First 1
        $outcome = Complete-CQQuest $state $quests $quest $hud.Seconds
        $state   = Get-CQState

        Show-CQReward $state $quest $outcome

        Write-Host ''
        Write-Host ("  {0} {1}  +{2} XP" -f $Global:CQ.Glyph.Check, $quest.Title, $outcome.Reward.Total) -ForegroundColor Green
        if ($outcome.LevelsGained -gt 0)
        {
            Write-Host ("  LEVEL UP -> {0} {1}" -f $state.Level, (Get-CQRank ([int]$state.Level))) -ForegroundColor Cyan
        }
        foreach ($t in @($outcome.NewTrophies))
        {
            if ($t) { Write-Host ("  TROPHY: " + $t.Name) -ForegroundColor Yellow }
        }

        Exit-CQForge
        return 'done'
    }

    $state = Get-CQState
    $state.Active = $null
    $state.Combo  = 0
    Save-CQState $state
    Exit-CQForge
    Write-Host '  Quest abandoned - combo reset. No penalty beyond that.' -ForegroundColor DarkYellow
    return 'abandon'
}

function Start-CQLoop
{
    $cfg = Get-CQConfig
    $interval = [int]$cfg.IntervalMinutes
    if ($Every -gt 0) { $interval = $Every }

    Show-CQPlayerCard (Get-CQState)
    Write-Host ("  Summons loop armed. Every ~{0} min (+/-{1}). Ctrl+C to stand down." -f $interval, $cfg.JitterMinutes) -ForegroundColor Cyan
    Write-Host ("  Forge desktop is {0} of here." -f $cfg.ForgeDirection.ToLower()) -ForegroundColor DarkGray
    Write-Host ''

    while ($true)
    {
        $jitter = 0
        if ([int]$cfg.JitterMinutes -gt 0)
        {
            $jitter = Get-Random -Minimum (-1 * [int]$cfg.JitterMinutes) -Maximum ([int]$cfg.JitterMinutes)
        }
        $wait = [math]::Max(1, $interval + $jitter)
        $next = (Get-Date).AddMinutes($wait)

        Write-Host ("  next summons ~{0}  ({1} min)" -f $next.ToString('HH:mm'), $wait) -ForegroundColor DarkGray

        while ((Get-Date) -lt $next) { Start-Sleep -Seconds 5 }

        $idle = Get-CQIdleSeconds
        if ($idle -gt ([int]$cfg.IdleSkipMinutes * 60))
        {
            Write-Host ("  you have been away {0} min - holding the summons" -f [int]($idle / 60)) -ForegroundColor DarkGray
            continue
        }

        if (Test-CQDeepWork)
        {
            Write-Host ("  {0} has focus - you are already working, holding the summons" -f (Get-CQForegroundProcess)) -ForegroundColor DarkGray
            continue
        }

        $result = Invoke-CQSummons
        if ($result -eq 'snooze')
        {
            Write-Host '  snoozed 5 min' -ForegroundColor DarkGray
            Start-Sleep -Seconds 300
            $null = Invoke-CQSummons
        }
        if ($result -eq 'empty') { break }
    }
}

function Add-CQQuest([string]$title)
{
    if (-not $title) { throw 'Give the quest a title: .\quest.ps1 add "fix the thing"' }

    $quests = Get-CQQuests
    $slug = ($title.ToLower() -replace '[^a-z0-9]+', '-').Trim('-')
    if ($slug.Length -gt 28) { $slug = $slug.Substring(0, 28).Trim('-') }
    $id = $slug
    $n = 2
    while ($quests | Where-Object { $_.Id -eq $id }) { $id = "$slug-$n"; $n++ }

    $mins = $Minutes
    if ($mins -le 0) { $mins = [int]$Global:CQ.Rarity[$Rarity].Minutes }

    $q = [pscustomobject]@{
        Id         = $id
        Title      = $title
        Detail     = $Detail
        Rarity     = $Rarity
        Minutes    = $mins
        Tags       = @()
        Repeatable = [bool]$Repeatable
        Done       = $false
    }

    Save-CQQuests (@($quests) + @($q))
    Write-Host ''
    Write-Host ("  + {0} [{1}] {2} - {3} XP, ~{4}m" -f $title, $id, $Rarity, $Global:CQ.Rarity[$Rarity].Xp, $mins) -ForegroundColor Green
    Write-Host ''
}

function Complete-CQById([string]$id)
{
    $state  = Get-CQState
    $quests = Get-CQQuests

    if (-not $id -and $state.Active) { $id = $state.Active.Id }
    if (-not $id) { throw 'Which quest? .\quest.ps1 done <id>   (see .\quest.ps1 board)' }

    $quest = $quests | Where-Object { $_.Id -eq $id } | Select-Object -First 1
    if ($null -eq $quest) { throw "No quest with id '$id'." }

    $elapsed = -1
    if ($state.Active -and $state.Active.Id -eq $id)
    {
        $elapsed = [int]((Get-Date) - [datetime]$state.Active.StartedAt).TotalSeconds
    }

    $outcome = Complete-CQQuest $state $quests $quest $elapsed
    $state   = Get-CQState

    Write-Host ''
    Write-Host ("  {0} {1}" -f $Global:CQ.Glyph.Check, $quest.Title) -ForegroundColor Green
    Write-Host ("  +{0} XP" -f $outcome.Reward.Total) -ForegroundColor Yellow
    if ($outcome.LevelsGained -gt 0)
    {
        Write-Host ("  LEVEL UP -> {0} {1}" -f $state.Level, (Get-CQRank ([int]$state.Level))) -ForegroundColor Cyan
    }
    foreach ($t in @($outcome.NewTrophies)) { if ($t) { Write-Host ("  TROPHY: " + $t.Name) -ForegroundColor Yellow } }
    Write-CQXpBar $state
    Write-Host ''
}

function Show-CQHelp
{
    Write-Host ''
    Write-Host '  CORDQUEST' -ForegroundColor White
    Write-CQRule 74 'DarkGray'
    # ordered hashtable, not nested arrays - @() flattens those into one flat list
    $rows = [ordered]@{
        'start'     = 'run the summons loop (add -Every 20 to override the interval)'
        'now'       = 'summon a quest right now'
        'board'     = 'quest board + player card (-All to include cleared)'
        'done <id>' = 'complete a quest from the console instead of the HUD'
        'add "t"'   = 'add a quest  (-Rarity Rare -Minutes 15 -Detail "..." -Repeatable)'
        'forge'     = 'switch to the forge desktop'
        'back'      = 'switch back'
        'setup'     = 'switch to the forge desktop and launch VS, GitExt, VSCode, Claude'
        'trophies'  = 'trophy case'
        'log'       = 'recent completions'
        'config'    = 'print the config file path and current values'
        'reset'     = 'wipe progress (asks first)'
    }
    foreach ($k in $rows.Keys)
    {
        Write-Host ('    {0,-12}' -f $k) -ForegroundColor Cyan -NoNewline
        Write-Host $rows[$k] -ForegroundColor DarkGray
    }
    Write-Host ''
}

# ---------------------------------------------------------------------------

switch ($Command)
{
    'start'    { Start-CQLoop }
    'now'      { $null = Invoke-CQSummons }
    'board'    { Show-CQBoard -All:$All }
    'forge'    { Enter-CQForge; Write-Host '  -> forge' -ForegroundColor Cyan }
    'back'     { Exit-CQForge;  Write-Host '  <- world' -ForegroundColor Cyan }
    'trophies' { Show-CQTrophyCase }
    'log'      { Show-CQLog }
    'help'     { Show-CQHelp }
    'add'      { Add-CQQuest ($Rest -join ' ') }
    'done'     { Complete-CQById ($Rest -join ' ') }

    'setup'
    {
        Write-Host ''
        Write-Host '  Setting up the forge desktop.' -ForegroundColor Cyan
        Write-Host '  Make sure you have a second virtual desktop (Win+Ctrl+D) to the right.' -ForegroundColor DarkGray
        Write-Host ''
        Enter-CQForge
        Start-CQForgeApps
        Write-Host ''
        Write-Host '  Forge is lit. Run .\quest.ps1 start on the other desktop.' -ForegroundColor Green
        Write-Host ''
    }

    'config'
    {
        $cfg = Get-CQConfig
        Write-Host ''
        Write-Host ('  ' + $Global:CQ.ConfigPath) -ForegroundColor DarkGray
        $cfg | Format-List | Out-String | Write-Host
        Write-Host '  Detected apps:' -ForegroundColor DarkGray
        foreach ($a in (Get-CQForgeApps))
        {
            $p = $a.Path
            if (-not $p) { $p = '(not found)' }
            Write-Host ('    {0,-16} {1}' -f $a.Name, $p) -ForegroundColor DarkGray
        }
        Write-Host ''
    }

    'reset'
    {
        $answer = Read-Host '  Wipe all CordQuest progress? type YES'
        if ($answer -ceq 'YES')
        {
            Save-CQState (New-CQState)
            Write-Host '  Progress wiped. Quests left alone.' -ForegroundColor Yellow
        }
        else { Write-Host '  Cancelled.' -ForegroundColor DarkGray }
    }
}
