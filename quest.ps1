# Convenience shim so CordQuest sits next to test.ps1 at the repo root.
# All arguments are forwarded verbatim to tools/quest/quest.ps1.
& (Join-Path $PSScriptRoot 'tools\quest\quest.ps1') @args
