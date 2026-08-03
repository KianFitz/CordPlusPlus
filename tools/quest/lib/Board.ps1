# CordQuest - console rendering for the quest board and player card.

function Write-CQRule([int]$width = 74, [string]$color = 'DarkGray', [switch]$Heavy)
{
    $ch = $Global:CQ.Glyph.Light
    if ($Heavy) { $ch = $Global:CQ.Glyph.Heavy }
    Write-Host ($ch * $width) -ForegroundColor $color
}

function Write-CQXpBar($state, [int]$width = 34)
{
    $need = Get-CQXpToNext ([int]$state.Level)
    $frac = 0.0
    if ($need -gt 0) { $frac = [math]::Min(1.0, [double]$state.Xp / $need) }
    $fill = [int][math]::Round($width * $frac)

    Write-Host '  ' -NoNewline
    Write-Host ($Global:CQ.Glyph.Full * $fill) -ForegroundColor Blue -NoNewline
    Write-Host ($Global:CQ.Glyph.Empty * ($width - $fill)) -ForegroundColor DarkGray -NoNewline
    Write-Host ("  {0}/{1} XP" -f $state.Xp, $need) -ForegroundColor DarkGray
}

function Show-CQPlayerCard($state)
{
    $rank = Get-CQRank ([int]$state.Level)
    $done = @($state.Completed).Count

    Write-Host ''
    Write-CQRule 74 'DarkBlue' -Heavy
    Write-Host ("  CORDQUEST   LVL {0}  {1}" -f $state.Level, $rank) -ForegroundColor White
    Write-CQRule 74 'DarkBlue' -Heavy
    Write-CQXpBar $state

    $bits = @()
    $bits += ("streak {0}d" -f $state.Streak)
    $bits += ("combo x{0}" -f $state.Combo)
    $bits += ("quests {0}" -f $done)
    $bits += ("total {0} XP" -f $state.TotalXp)
    $bits += ("trophies {0}/{1}" -f @($state.Trophies).Count, $Global:CQ.Trophies.Count)
    Write-Host ('  ' + ($bits -join ('  ' + $Global:CQ.Glyph.Bullet + '  '))) -ForegroundColor DarkCyan
    Write-Host ''
}

function Show-CQBoard([switch]$All)
{
    $state  = Get-CQState
    Reset-CQComboIfStale $state
    $state  = Get-CQState
    $quests = Get-CQQuests

    Show-CQPlayerCard $state

    $open   = @($quests | Where-Object { -not $_.Done })
    $closed = @($quests | Where-Object { $_.Done })
    $bounty = Get-CQTodayBounty $state $quests

    Write-Host "  QUEST BOARD" -ForegroundColor White
    Write-CQRule 74 'DarkGray'

    foreach ($rarity in $Global:CQ.Rarity.Keys)
    {
        $group = @($open | Where-Object { $_.Rarity -eq $rarity })
        if ($group.Count -eq 0) { continue }

        $color = $Global:CQ.Rarity[$rarity].Console
        foreach ($q in $group)
        {
            $mark = '  '
            if ($q.Id -eq $bounty) { $mark = $Global:CQ.Glyph.Star + ' ' }
            Write-Host ('  ' + $mark) -ForegroundColor Yellow -NoNewline
            Write-Host ('{0,-9} ' -f $rarity) -ForegroundColor $color -NoNewline
            Write-Host ('{0,3}m  ' -f $q.Minutes) -ForegroundColor DarkGray -NoNewline
            Write-Host $q.Title -ForegroundColor Gray -NoNewline
            Write-Host ('   [' + $q.Id + ']') -ForegroundColor DarkGray
        }
    }

    if ($open.Count -eq 0)
    {
        Write-Host '  The board is empty. Add one: .\quest.ps1 add "title" -Rarity Rare' -ForegroundColor DarkYellow
    }

    Write-Host ''
    Write-Host ("  {0} open  {1}  {2} cleared" -f $open.Count, $Global:CQ.Glyph.Bullet, $closed.Count) -ForegroundColor DarkGray

    if ($All -and $closed.Count -gt 0)
    {
        Write-Host ''
        Write-Host '  CLEARED' -ForegroundColor DarkGreen
        foreach ($q in $closed)
        {
            Write-Host ('    ' + $Global:CQ.Glyph.Check + ' ' + $q.Title) -ForegroundColor DarkGray
        }
    }
    Write-Host ''
}

function Show-CQTrophyCase
{
    $state = Get-CQState
    $have  = @($state.Trophies)

    Write-Host ''
    Write-Host '  TROPHY CASE' -ForegroundColor White
    Write-CQRule 74 'DarkGray'
    foreach ($t in $Global:CQ.Trophies)
    {
        if ($have -contains $t.Id)
        {
            Write-Host ('    ' + $Global:CQ.Glyph.Star + ' ') -ForegroundColor Yellow -NoNewline
            Write-Host ('{0,-18}' -f $t.Name) -ForegroundColor White -NoNewline
            Write-Host $t.Hint -ForegroundColor DarkGray
        }
        else
        {
            Write-Host ('      ' + '{0,-18}' -f $t.Name) -ForegroundColor DarkGray -NoNewline
            Write-Host $t.Hint -ForegroundColor DarkGray
        }
    }
    Write-Host ''
}

function Show-CQLog([int]$Last = 15)
{
    $state = Get-CQState
    $items = @($state.Completed) | Select-Object -Last $Last

    Write-Host ''
    Write-Host '  RECENT KILLS' -ForegroundColor White
    Write-CQRule 74 'DarkGray'
    if (@($items).Count -eq 0)
    {
        Write-Host '    nothing yet' -ForegroundColor DarkGray
    }
    foreach ($c in $items)
    {
        $when = ([datetime]$c.At).ToString('MM-dd HH:mm')
        $mins = [int][math]::Round($c.Seconds / 60)
        $color = $Global:CQ.Rarity[$c.Rarity].Console
        if (-not $color) { $color = 'Gray' }
        Write-Host ('    ' + $when) -ForegroundColor DarkGray -NoNewline
        Write-Host ('  +{0,-4} XP  ' -f $c.Xp) -ForegroundColor Yellow -NoNewline
        Write-Host ('{0,-9} ' -f $c.Rarity) -ForegroundColor $color -NoNewline
        Write-Host ('{0}  ({1}m)' -f $c.Title, $mins) -ForegroundColor Gray
    }
    Write-Host ''
}
