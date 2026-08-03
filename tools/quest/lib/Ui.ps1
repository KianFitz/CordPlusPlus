# CordQuest - WinForms UI: the summons card, the in-forge HUD, the reward card.
# Custom-drawn rather than system toasts so it survives PS 5.1 and so the thing
# actually looks like a game.

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$Global:CQUi = @{
    Bg      = [System.Drawing.Color]::FromArgb(255, 16, 18, 27)
    Panel   = [System.Drawing.Color]::FromArgb(255, 24, 27, 40)
    Line    = [System.Drawing.Color]::FromArgb(255, 45, 50, 70)
    Text    = [System.Drawing.Color]::FromArgb(255, 226, 232, 240)
    Dim     = [System.Drawing.Color]::FromArgb(255, 130, 140, 165)
    Accent  = [System.Drawing.Color]::FromArgb(255, 88, 101, 242)   # blurple
    Good    = [System.Drawing.Color]::FromArgb(255, 74, 222, 128)
    Warn    = [System.Drawing.Color]::FromArgb(255, 251, 191, 36)
}

function ConvertTo-CQColor([string]$hex)
{
    return [System.Drawing.ColorTranslator]::FromHtml($hex)
}

function New-CQFont([single]$size, [string]$style = 'Regular', [string]$family = 'Segoe UI')
{
    return New-Object System.Drawing.Font($family, $size, [System.Drawing.FontStyle]::$style)
}

function New-CQLabel($text, $font, $color, $x, $y, $w, $h)
{
    $l = New-Object System.Windows.Forms.Label
    $l.Text      = $text
    $l.Font      = $font
    $l.ForeColor = $color
    $l.BackColor = [System.Drawing.Color]::Transparent
    $l.Location  = New-Object System.Drawing.Point($x, $y)
    $l.Size      = New-Object System.Drawing.Size($w, $h)
    return $l
}

function New-CQButton($text, $back, $fore, $x, $y, $w, $h)
{
    $b = New-Object System.Windows.Forms.Button
    $b.Text      = $text
    $b.Font      = (New-CQFont 9.5 'Bold')
    $b.ForeColor = $fore
    $b.BackColor = $back
    $b.FlatStyle = 'Flat'
    $b.FlatAppearance.BorderSize = 0
    $b.Location  = New-Object System.Drawing.Point($x, $y)
    $b.Size      = New-Object System.Drawing.Size($w, $h)
    $b.Cursor    = [System.Windows.Forms.Cursors]::Hand
    return $b
}

function Add-CQXpBar($form, $state, $x, $y, $w)
{
    $need = Get-CQXpToNext ([int]$state.Level)
    $frac = 0.0
    if ($need -gt 0) { $frac = [math]::Min(1.0, [double]$state.Xp / $need) }

    $track = New-Object System.Windows.Forms.Panel
    $track.BackColor = $Global:CQUi.Line
    $track.Location  = New-Object System.Drawing.Point($x, $y)
    $track.Size      = New-Object System.Drawing.Size($w, 6)

    $fillW = [int]([math]::Max(2, $w * $frac))
    $fill  = New-Object System.Windows.Forms.Panel
    $fill.BackColor = $Global:CQUi.Accent
    $fill.Location  = New-Object System.Drawing.Point(0, 0)
    $fill.Size      = New-Object System.Drawing.Size($fillW, 6)
    $track.Controls.Add($fill)
    $form.Controls.Add($track)

    $caption = "LVL {0}  {1}   {2}/{3} XP" -f $state.Level, (Get-CQRank ([int]$state.Level)), $state.Xp, $need
    $form.Controls.Add((New-CQLabel $caption (New-CQFont 8) $Global:CQUi.Dim $x ($y + 10) $w 18))
}

function New-CQForm([int]$w, [int]$h, [string]$title)
{
    $f = New-Object System.Windows.Forms.Form
    $f.Text            = $title
    $f.FormBorderStyle = 'None'
    $f.BackColor       = $Global:CQUi.Bg
    $f.Size            = New-Object System.Drawing.Size($w, $h)
    $f.TopMost         = $true
    $f.ShowInTaskbar   = $false
    $f.StartPosition   = 'Manual'
    $f.Padding         = New-Object System.Windows.Forms.Padding(1)

    # 1px accent border by painting the form edge
    $f.Add_Paint({
        param($sender, $e)
        $pen = New-Object System.Drawing.Pen($Global:CQUi.Line, 2)
        $e.Graphics.DrawRectangle($pen, 0, 0, $sender.Width - 1, $sender.Height - 1)
        $pen.Dispose()
    })

    # drag anywhere
    $f.Add_MouseDown({
        param($sender, $e)
        if ($e.Button -eq 'Left')
        {
            $script:cqDrag = $true
            $script:cqDragOrigin = [System.Windows.Forms.Cursor]::Position
            $script:cqFormOrigin = $sender.Location
        }
    })
    $f.Add_MouseMove({
        param($sender, $e)
        if ($script:cqDrag)
        {
            $now = [System.Windows.Forms.Cursor]::Position
            $sender.Location = New-Object System.Drawing.Point(
                ($script:cqFormOrigin.X + $now.X - $script:cqDragOrigin.X),
                ($script:cqFormOrigin.Y + $now.Y - $script:cqDragOrigin.Y))
        }
    })
    $f.Add_MouseUp({ $script:cqDrag = $false })

    return $f
}

function Set-CQFormCorner($form, [int]$marginX = 24, [int]$marginY = 24)
{
    $wa = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
    $form.Location = New-Object System.Drawing.Point(
        ($wa.Right - $form.Width - $marginX),
        ($wa.Bottom - $form.Height - $marginY))
}

function Set-CQFormTopCenter($form, [int]$marginY = 40)
{
    $wa = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
    $form.Location = New-Object System.Drawing.Point(
        ($wa.Left + [int](($wa.Width - $form.Width) / 2)),
        ($wa.Top + $marginY))
}

function Invoke-CQChime([string]$kind = 'summons')
{
    try
    {
        switch ($kind)
        {
            'summons' { [console]::Beep(660, 90); [console]::Beep(880, 140) }
            'reward'  { [console]::Beep(784, 80); [console]::Beep(988, 80); [console]::Beep(1319, 200) }
            'levelup' { [console]::Beep(523, 90); [console]::Beep(659, 90); [console]::Beep(784, 90); [console]::Beep(1047, 260) }
        }
    }
    catch { }
}

# ---------------------------------------------------------------------------
# The summons: "a quest appears". Returns 'accept' | 'snooze' | 'skip'.
# ---------------------------------------------------------------------------
function Show-CQSummons($state, $quest, [bool]$isBounty)
{
    $rarity = $Global:CQ.Rarity[$quest.Rarity]
    if ($null -eq $rarity) { $rarity = $Global:CQ.Rarity['Common'] }
    $rc = ConvertTo-CQColor $rarity.Hex

    $f = New-CQForm 460 340 'CordQuest'
    # a hashtable, not a $script: var - it is a reference type, so mutations
    # made inside GetNewClosure()'d handlers are visible out here.
    $out = @{ Value = 'skip' }

    # rarity stripe down the left edge
    $stripe = New-Object System.Windows.Forms.Panel
    $stripe.BackColor = $rc
    $stripe.Location  = New-Object System.Drawing.Point(2, 2)
    $stripe.Size      = New-Object System.Drawing.Size(5, 336)
    $f.Controls.Add($stripe)

    $kicker = 'A QUEST APPEARS'
    if ($isBounty) { $kicker = 'DAILY BOUNTY  x2 XP' }
    $f.Controls.Add((New-CQLabel $kicker (New-CQFont 9 'Bold') $Global:CQUi.Accent 26 22 400 18))

    $tier = New-CQLabel ($quest.Rarity.ToUpper() + '   ' + $rarity.Xp + ' XP BASE   ~' + $quest.Minutes + ' MIN') (New-CQFont 8 'Bold') $rc 26 44 400 16
    $f.Controls.Add($tier)

    $title = New-CQLabel $quest.Title (New-CQFont 14 'Bold') $Global:CQUi.Text 26 70 410 52
    $f.Controls.Add($title)

    $detail = New-CQLabel $quest.Detail (New-CQFont 9.5) $Global:CQUi.Dim 26 126 410 76
    $f.Controls.Add($detail)

    # projected reward - show the multipliers, that is the hook
    $proj  = Get-CQReward $state $quest -1
    $parts = @("base $($proj.Base)")
    if ($proj.Combo  -gt 1) { $parts += ("combo x{0:N2}"  -f $proj.Combo) }
    if ($proj.Streak -gt 1) { $parts += ("streak x{0:N1}" -f $proj.Streak) }
    if ($proj.Bounty -gt 1) { $parts += 'bounty x2' }
    $parts += 'swift +25% if under time'

    $f.Controls.Add((New-CQLabel ("REWARD  " + $proj.Total + " XP") (New-CQFont 11 'Bold') $Global:CQUi.Warn 26 208 200 20))
    $f.Controls.Add((New-CQLabel ($parts -join '  |  ') (New-CQFont 8) $Global:CQUi.Dim 26 230 410 16))

    Add-CQXpBar $f $state 26 254 408

    $accept = New-CQButton 'ENTER THE FORGE' $Global:CQUi.Accent ([System.Drawing.Color]::White) 26 292 200 32
    $accept.Add_Click({ $out.Value = 'accept'; $f.Close() }.GetNewClosure())
    $f.Controls.Add($accept)

    $snooze = New-CQButton 'SNOOZE 5m' $Global:CQUi.Panel $Global:CQUi.Dim 234 292 100 32
    $snooze.Add_Click({ $out.Value = 'snooze'; $f.Close() }.GetNewClosure())
    $f.Controls.Add($snooze)

    $skip = New-CQButton 'NOT NOW' $Global:CQUi.Panel $Global:CQUi.Dim 342 292 92 32
    $skip.Add_Click({ $out.Value = 'skip'; $f.Close() }.GetNewClosure())
    $f.Controls.Add($skip)

    Set-CQFormCorner $f
    Invoke-CQChime 'summons'
    $f.Add_Shown({ $f.Activate() }.GetNewClosure())
    [void]$f.ShowDialog()
    $f.Dispose()

    return $out.Value
}

# ---------------------------------------------------------------------------
# The HUD: created AFTER the desktop switch so it lives on the forge desktop.
# Returns 'done' | 'abandon'.
# ---------------------------------------------------------------------------
function Show-CQHud($state, $quest)
{
    $rarity = $Global:CQ.Rarity[$quest.Rarity]
    if ($null -eq $rarity) { $rarity = $Global:CQ.Rarity['Common'] }
    $rc = ConvertTo-CQColor $rarity.Hex

    $target = [int]$quest.Minutes
    if ($target -le 0) { $target = [int]$rarity.Minutes }

    $f = New-CQForm 430 132 'CordQuest HUD'
    $out = @{ Value = 'abandon'; Start = (Get-Date) }

    $stripe = New-Object System.Windows.Forms.Panel
    $stripe.BackColor = $rc
    $stripe.Location  = New-Object System.Drawing.Point(2, 2)
    $stripe.Size      = New-Object System.Drawing.Size(5, 128)
    $f.Controls.Add($stripe)

    $f.Controls.Add((New-CQLabel ('ACTIVE QUEST  ' + $quest.Rarity.ToUpper()) (New-CQFont 8 'Bold') $rc 22 14 300 14))

    $title = New-CQLabel $quest.Title (New-CQFont 10.5 'Bold') $Global:CQUi.Text 22 34 300 40
    $f.Controls.Add($title)

    $clock = New-CQLabel '' (New-CQFont 20 'Bold' 'Consolas') $Global:CQUi.Good 320 30 100 32
    $f.Controls.Add($clock)

    $sub = New-CQLabel ("target " + $target + ":00") (New-CQFont 8) $Global:CQUi.Dim 320 64 100 14
    $f.Controls.Add($sub)

    $done = New-CQButton 'QUEST COMPLETE' $Global:CQUi.Good ([System.Drawing.Color]::FromArgb(255,12,20,14)) 22 88 190 30
    $done.Add_Click({ $out.Value = 'done'; $f.Close() }.GetNewClosure())
    $f.Controls.Add($done)

    $bail = New-CQButton 'ABANDON' $Global:CQUi.Panel $Global:CQUi.Dim 220 88 100 30
    $bail.Add_Click({ $out.Value = 'abandon'; $f.Close() }.GetNewClosure())
    $f.Controls.Add($bail)

    $timer = New-Object System.Windows.Forms.Timer
    $timer.Interval = 500
    $timer.Add_Tick({
        $el = (Get-Date) - $out.Start
        $clock.Text = '{0:d2}:{1:d2}' -f [int][math]::Floor($el.TotalMinutes), $el.Seconds
        if ($el.TotalSeconds -ge ($target * 60))
        {
            $clock.ForeColor = $Global:CQUi.Warn
            $sub.Text = 'over target - still worth XP'
        }
    }.GetNewClosure())
    $timer.Start()

    Set-CQFormTopCenter $f
    $f.Add_Shown({ $f.Activate() }.GetNewClosure())
    [void]$f.ShowDialog()
    $timer.Stop(); $timer.Dispose()
    $elapsed = [int]((Get-Date) - $out.Start).TotalSeconds
    $f.Dispose()

    return [pscustomobject]@{ Result = $out.Value; Seconds = $elapsed }
}

# ---------------------------------------------------------------------------
# The payoff card.
# ---------------------------------------------------------------------------
function Show-CQReward($state, $quest, $outcome)
{
    $h = 250
    if ($outcome.LevelsGained -gt 0) { $h += 40 }
    if ($outcome.NewTrophies.Count -gt 0) { $h += (24 * $outcome.NewTrophies.Count) + 20 }

    $f = New-CQForm 420 $h 'CordQuest'
    $y = 22

    $f.Controls.Add((New-CQLabel 'QUEST COMPLETE' (New-CQFont 9 'Bold') $Global:CQUi.Good 26 $y 360 18)); $y += 24
    $f.Controls.Add((New-CQLabel $quest.Title (New-CQFont 12 'Bold') $Global:CQUi.Text 26 $y 370 40)); $y += 46

    $f.Controls.Add((New-CQLabel ('+' + $outcome.Reward.Total + ' XP') (New-CQFont 22 'Bold') $Global:CQUi.Warn 26 $y 200 34))

    $side = @()
    if ($outcome.Reward.Swift -gt 0) { $side += ('SWIFT STRIKE +' + $outcome.Reward.Swift) }
    if ([int]$state.Combo -gt 1) { $side += ('COMBO x' + $state.Combo) }
    if ([int]$state.Streak -gt 1) { $side += ('{0} DAY STREAK' -f $state.Streak) }
    $f.Controls.Add((New-CQLabel ($side -join "`n") (New-CQFont 8.5 'Bold') $Global:CQUi.Good 230 ($y + 4) 170 40))
    $y += 46

    if ($outcome.LevelsGained -gt 0)
    {
        $f.Controls.Add((New-CQLabel ('LEVEL UP  ' + $Global:CQ.Glyph.Arrow + '  ' + (Get-CQRank ([int]$state.Level))) (New-CQFont 11 'Bold') $Global:CQUi.Accent 26 $y 370 24))
        $y += 34
    }

    foreach ($t in @($outcome.NewTrophies))
    {
        if ($null -eq $t) { continue }
        $f.Controls.Add((New-CQLabel ($Global:CQ.Glyph.Star + ' TROPHY  ' + $t.Name) (New-CQFont 9.5 'Bold') $Global:CQUi.Warn 26 $y 370 20))
        $y += 24
    }
    if ($outcome.NewTrophies.Count -gt 0) { $y += 8 }

    Add-CQXpBar $f $state 26 $y 368
    $y += 40

    $ok = New-CQButton 'BACK TO THE WORLD' $Global:CQUi.Accent ([System.Drawing.Color]::White) 26 $y 368 32
    $ok.Add_Click({ $f.Close() }.GetNewClosure())
    $f.Controls.Add($ok)

    $f.Height = $y + 32 + 26
    Set-CQFormTopCenter $f 60

    if ($outcome.LevelsGained -gt 0) { Invoke-CQChime 'levelup' } else { Invoke-CQChime 'reward' }
    $f.Add_Shown({ $f.Activate() }.GetNewClosure())
    [void]$f.ShowDialog()
    $f.Dispose()
}
