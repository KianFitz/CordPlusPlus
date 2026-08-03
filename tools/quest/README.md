# CordQuest

A summons loop for CordPlusPlus. Every so often it interrupts you, offers **one
small piece of the project**, walks you to a dedicated "forge" virtual desktop,
times you, and pays you in XP when you come back.

The point is not the XP. The point is that deciding *what* to work on is the
expensive part of starting, and this removes it: you get handed a 5-15 minute
task and a button that says yes.

```
.\quest.ps1 board      # what's on the board + your card
.\quest.ps1 setup      # one-time: light the forge desktop
.\quest.ps1 start      # arm the summons loop
```

## Setup, once

1. Press **Win+Ctrl+D** to create a second virtual desktop. It must be to the
   **right** of your normal one. (If you'd rather have it on the left, set
   `ForgeDirection` to `Left` in `config.json`.)
2. Come back to your normal desktop and run:

   ```powershell
   .\quest.ps1 setup
   ```

   That hops to the forge and launches Visual Studio (on the solution), Git
   Extensions (browsing this repo), VS Code, and a Windows Terminal running
   `claude`. All four are auto-detected; override any path in
   `tools/quest/config.json`.
3. Come back with **Win+Ctrl+Left**, then arm the loop:

   ```powershell
   .\quest.ps1 start
   ```

Leave that console running wherever you actually spend your day. It sleeps,
then summons.

## What a summons looks like

A card slides into the bottom-right corner: the quest, its rarity, the time
box, and **the exact XP you'd earn including every multiplier currently live**.
Three buttons: `ENTER THE FORGE`, `SNOOZE 5m`, `NOT NOW`.

Accepting switches you to the forge desktop and drops a small always-on-top HUD
at the top of the screen with the quest title and a running clock. When you're
done you hit `QUEST COMPLETE`; the reward card shows what you earned and why,
and you get switched back.

## When it stays quiet

The loop holds the summons — waits out another interval rather than
interrupting — in two cases:

- **You're away.** No keyboard or mouse input for more than `IdleSkipMinutes`
  (default 12). No point summoning an empty chair.
- **You're already in it.** The *focused* window belongs to a process named in
  `SkipWhenForeground` (default `devenv`, i.e. Visual Studio). This checks the
  active window via `GetForegroundWindow`, so having VS parked open in the
  background never blocks a summons — only actually working in it does. And
  because the foreground window is by definition on the desktop you're looking
  at, this is inherently scoped to your current virtual desktop.

  Add more if you want the same protection elsewhere — `Code`,
  `WindowsTerminal`, `GitExtensions`. Process names, no `.exe` needed (though
  it's tolerated). An empty list disables the check.

`.\quest.ps1 now` ignores both guards — an explicit summons is always honoured.

## How the numbers work

| Rarity | Base XP | Time box |
|---|---|---|
| Common | 15 | 5 min |
| Uncommon | 30 | 10 min |
| Rare | 55 | 15 min |
| Epic | 95 | 25 min |
| Legendary | 160 | 40 min |

Multipliers stack:

- **Combo** `x1.25` per consecutive quest this session, capped at `x2`. Resets
  after 25 quiet minutes (`ComboWindowMin`) or if you abandon one.
- **Streak** `x1.1` per consecutive day, capped at `x1.5`.
- **Daily bounty** `x2` on one randomly chosen quest per day. It's starred on
  the board and heavily weighted in the summons roll.
- **Swift Strike** `+25%` flat for finishing inside the time box.

Levels need `100 + 60*(level-1)` XP each, and carry a rank from *Uninitialized*
through *Coroutine Wrangler* to *Rule of Zero*. Ten trophies are hidden in
`.\quest.ps1 trophies`.

The summons roll is weighted toward Common and Uncommon when your combo is
cold, so the first yes of a session is always cheap. Rare, Epic and Legendary
get progressively more likely as the combo climbs — the board escalates with
you rather than against you.

## Commands

| Command | What it does |
|---|---|
| `start` | Run the summons loop. `-Every 20` overrides the interval. |
| `now` | Summon immediately, no waiting. |
| `board` | Quest board + player card. `-All` includes cleared quests. |
| `done <id>` | Complete a quest from the console instead of the HUD. |
| `add "title"` | Add a quest. `-Rarity Rare -Minutes 15 -Detail "..." -Repeatable` |
| `forge` / `back` | Just switch desktops. |
| `setup` | Switch to the forge and launch the four apps. |
| `trophies` | Trophy case. |
| `log` | Recent completions. |
| `config` | Show config values and detected app paths. Missing keys are backfilled with defaults on read, so upgrading never leaves a setting null. |
| `reset` | Wipe progress (keeps the quest board). |

## Keeping the board stocked

`quests.json` ships seeded with the real loose ends in the WebSocket work.
When it empties, the loop stops and tells you. Refill it either by hand or with
`add`:

```powershell
.\quest.ps1 add "Write the Send() masking test" -Rarity Rare -Minutes 15 -Detail "Round-trip one masked frame against the decoder."
```

Mark a quest `-Repeatable` if it's a chore you'll do again — `suite-green`,
`review-ws` and `commit-wip` already are, so the board never runs completely
dry.

Good quests are ones you could genuinely finish inside the time box. If you
keep abandoning a quest, that's a signal it was really three quests; split it.

## Files

```
tools/quest/
  quest.ps1        CLI entry point
  quests.json      the board (committed)
  state.json       your progress (gitignored)
  config.json      intervals + app paths (gitignored)
  lib/Core.ps1     state, XP math, quest selection
  lib/Desktop.ps1  virtual desktop switching + idle detection
  lib/Ui.ps1       summons card, HUD, reward card
  lib/Board.ps1    console rendering
```

Desktop switching synthesises the real `Win+Ctrl+Arrow` chord via `keybd_event`,
so there's no external module to install and nothing to keep in sync with
Windows' undocumented virtual desktop COM interfaces.

All `.ps1` sources are deliberately pure ASCII — Windows PowerShell 5.1
mis-decodes BOM-less UTF-8 script files, so every box-drawing glyph is built
from a `[char]` code at runtime instead of being typed literally.
