# CordQuest - Windows virtual desktop control + idle detection.
# Desktop switching is done by synthesising the real Win+Ctrl+Arrow chord, which
# needs no external module and works on every Windows 10/11 build.

if (-not ('CordQuest.Native' -as [type]))
{
    Add-Type -Namespace CordQuest -Name Native -MemberDefinition @'
    [DllImport("user32.dll")]
    public static extern void keybd_event(byte bVk, byte bScan, uint dwFlags, UIntPtr dwExtraInfo);

    [StructLayout(LayoutKind.Sequential)]
    public struct LASTINPUTINFO { public uint cbSize; public uint dwTime; }

    [DllImport("user32.dll")]
    public static extern bool GetLastInputInfo(ref LASTINPUTINFO plii);

    [DllImport("kernel32.dll")]
    public static extern uint GetTickCount();

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern IntPtr GetForegroundWindow();

    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);

    public static uint ForegroundPid()
    {
        IntPtr hwnd = GetForegroundWindow();
        if (hwnd == IntPtr.Zero) return 0;
        uint pid = 0;
        GetWindowThreadProcessId(hwnd, out pid);
        return pid;
    }

    public const byte VK_CONTROL = 0x11;
    public const byte VK_LWIN    = 0x5B;
    public const byte VK_LEFT    = 0x25;
    public const byte VK_RIGHT   = 0x27;
    public const uint KEYUP      = 0x0002;
    public const uint EXTENDED   = 0x0001;

    public static void SwitchDesktop(bool right)
    {
        byte arrow = right ? VK_RIGHT : VK_LEFT;
        keybd_event(VK_CONTROL, 0, 0, UIntPtr.Zero);
        keybd_event(VK_LWIN,    0, 0, UIntPtr.Zero);
        keybd_event(arrow, 0, EXTENDED, UIntPtr.Zero);
        keybd_event(arrow, 0, EXTENDED | KEYUP, UIntPtr.Zero);
        keybd_event(VK_LWIN,    0, KEYUP, UIntPtr.Zero);
        keybd_event(VK_CONTROL, 0, KEYUP, UIntPtr.Zero);
    }

    public static uint IdleSeconds()
    {
        LASTINPUTINFO lii = new LASTINPUTINFO();
        lii.cbSize = (uint)Marshal.SizeOf(lii);
        if (!GetLastInputInfo(ref lii)) return 0;
        return (GetTickCount() - lii.dwTime) / 1000;
    }
'@
}

function Switch-CQDesktop([ValidateSet('Left', 'Right')][string]$Direction)
{
    [CordQuest.Native]::SwitchDesktop($Direction -eq 'Right')
    Start-Sleep -Milliseconds 550   # let the desktop slide animation settle
}

function Enter-CQForge
{
    $cfg = Get-CQConfig
    Switch-CQDesktop -Direction $cfg.ForgeDirection
}

function Exit-CQForge
{
    $cfg = Get-CQConfig
    $back = 'Left'
    if ($cfg.ForgeDirection -eq 'Left') { $back = 'Right' }
    Switch-CQDesktop -Direction $back
}

function Get-CQIdleSeconds
{
    return [int][CordQuest.Native]::IdleSeconds()
}

# The process owning the ACTIVE window right now, or '' if it cannot be read.
# GetForegroundWindow is inherently scoped to the desktop you are looking at,
# so this answers "what am I actually working in", not "what is running".
function Get-CQForegroundProcess
{
    $fgPid = [CordQuest.Native]::ForegroundPid()   # not $pid - that is an automatic
    if ($fgPid -eq 0) { return '' }

    $proc = Get-Process -Id $fgPid -ErrorAction SilentlyContinue
    if ($null -eq $proc) { return '' }
    return $proc.ProcessName
}

# True when the focused window belongs to something the user marked as
# "leave me alone" (Visual Studio by default).
function Test-CQDeepWork
{
    $cfg = Get-CQConfig
    $names = @($cfg.SkipWhenForeground)
    if ($names.Count -eq 0) { return $false }

    $fg = Get-CQForegroundProcess
    if (-not $fg) { return $false }

    foreach ($n in $names)
    {
        if (-not $n) { continue }
        if ($fg -eq ($n -replace '\.exe$', '')) { return $true }
    }
    return $false
}

# --- forge desktop app launcher --------------------------------------------

function Resolve-CQApp([string]$configured, [string[]]$candidates, [string]$command)
{
    if ($configured -and (Test-Path $configured)) { return $configured }

    foreach ($c in $candidates)
    {
        $hit = @(Get-ChildItem -Path $c -ErrorAction SilentlyContinue) | Select-Object -First 1
        if ($hit) { return $hit.FullName }
    }

    if ($command)
    {
        $cmd = Get-Command $command -ErrorAction SilentlyContinue
        if ($cmd) { return $cmd.Source }
    }
    return ''
}

function Get-CQForgeApps
{
    $cfg = Get-CQConfig
    $pf  = ${env:ProgramFiles}
    $pf86 = ${env:ProgramFiles(x86)}
    $local = $env:LOCALAPPDATA

    return @(
        [pscustomobject]@{
            Name = 'Visual Studio'
            Path = (Resolve-CQApp $cfg.Apps.VisualStudio @(
                        "$pf\Microsoft Visual Studio\*\*\Common7\IDE\devenv.exe"
                        "$pf86\Microsoft Visual Studio\*\*\Common7\IDE\devenv.exe"
                    ) 'devenv')
            Args = @()
        }
        [pscustomobject]@{
            Name = 'Git Extensions'
            Path = (Resolve-CQApp $cfg.Apps.GitExtensions @(
                        "$pf\GitExtensions\GitExtensions.exe"
                        "$pf86\GitExtensions\GitExtensions.exe"
                        "$local\Programs\GitExtensions\GitExtensions.exe"
                    ) 'gitextensions')
            Args = @('browse', $Global:CQ.RepoRoot)
        }
        [pscustomobject]@{
            Name = 'VS Code'
            Path = (Resolve-CQApp $cfg.Apps.VSCode @(
                        "$local\Programs\Microsoft VS Code\Code.exe"
                        "$pf\Microsoft VS Code\Code.exe"
                    ) 'code')
            Args = @($Global:CQ.RepoRoot)
        }
        [pscustomobject]@{
            Name = 'Claude Code'
            Path = (Resolve-CQApp $cfg.Apps.Terminal @(
                        "$local\Microsoft\WindowsApps\wt.exe"
                    ) 'wt')
            Args = @('-d', $Global:CQ.RepoRoot, 'powershell', '-NoExit', '-Command', 'claude')
        }
    )
}

function Start-CQForgeApps
{
    $solution = @(Get-ChildItem -Path $Global:CQ.RepoRoot -Filter '*.slnx' -ErrorAction SilentlyContinue) |
                Select-Object -First 1
    if (-not $solution)
    {
        $solution = @(Get-ChildItem -Path $Global:CQ.RepoRoot -Filter '*.sln' -ErrorAction SilentlyContinue) |
                    Select-Object -First 1
    }

    foreach ($app in (Get-CQForgeApps))
    {
        if (-not $app.Path)
        {
            Write-Host ("  {0} skipped - not found (set its path in tools/quest/config.json)" -f $app.Name) -ForegroundColor DarkYellow
            continue
        }

        $appArgs = @($app.Args)
        if ($app.Name -eq 'Visual Studio' -and $solution) { $appArgs = @($solution.FullName) }

        Write-Host ("  launching {0}" -f $app.Name) -ForegroundColor DarkCyan
        try
        {
            if ($appArgs.Count -gt 0) { Start-Process -FilePath $app.Path -ArgumentList $appArgs | Out-Null }
            else { Start-Process -FilePath $app.Path | Out-Null }
        }
        catch
        {
            Write-Host ("  {0} failed to launch: {1}" -f $app.Name, $_.Exception.Message) -ForegroundColor Red
        }
        Start-Sleep -Milliseconds 700
    }
}
