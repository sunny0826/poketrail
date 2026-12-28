[中文](usage.md) | **English**

# Usage guide

## Startup

A Bulbasaur animation and the PokeTrail title appear for at least 1.2 seconds on boot. The save then determines whether you see date setup, starter selection, Home, or a pending encounter page. Unavailable storage leads to the error screen. Release any side buttons or touch held during startup before operating the next page. Switching test modes or waking the screen does not replay the splash.

## Language settings

Open the menu, then choose **设置 (Settings) → 语言 / Language → English**. The active language has a selection mark. A successful save applies the change immediately and keeps it after restart. Back returns to the previous page; selecting the active language does not save again.

The date setup screen also offers the same entry, so you can switch before setting the clock or choosing a starter. The storage error screen also offers it. Use the side buttons and both-button confirmation, or tap a row.

If saving fails, the previous language stays visible until you retry successfully. A pending save must be retried before another language change. A failure after writing may already have stored the new language; restart follows the valid save on disk. When a save cannot be loaded and no save is pending, you can change the language for browsing the Pokédex. **Session only** means it will not persist. This does not format storage or replace the original files. Once storage recovers, the loaded save's language takes over.

Language belongs to the current save. Test snapshots inherit it; changes inside test mode do not affect the official save. Blank test saves default to Chinese, and RAM-only changes last only for the current session. Saves from schema1–7 upgrade to the current schema11 with Chinese selected; schema8–10 keep their saved language. Accounts and history are preserved under the existing migration rules.

## Exploration and capture

Once storage is available, choose "Set date and time" on the date screen, set the date, time, and UTC offset, and save before choosing Bulbasaur, Charmander, or Squirtle as your partner. While the time is unknown, only the date screen is shown and all gameplay is paused: step events are not submitted, and the menu, Pokédex, battle, and practice are unavailable. A successful sync enters Home or starter selection automatically. The starter gift and free browsing of the Pokédex do not create first capture cards.

Exploration has five regions: Kanto, Johto, Hoenn, Sinnoh, and Unova. All of them are open from the start, and a new save begins in Kanto. Each region only has ordinary Pokémon within its own generation's Pokédex numbers:

| Region | Pokédex numbers | Ordinary encounters |
| --- | --- | --- |
| Kanto | #001–151 | 73 species |
| Johto | #152–251 | 51 species |
| Hoenn | #252–386 | 63 species |
| Sinnoh | #387–493 | 38 species |
| Unova | #494–649 | 69 species |

Each encounter draws a random target between **1 and 5000 steps**; reaching it saves an encounter and gives a short vibration. There are at most **2 encounters per day**. While an encounter is active no new encounter is created or queued, and exploration progress pauses while an encounter is active, the daily limit is reached, or the time is unknown (total steps, today's steps, and carried-partner training still advance when the time is known). Ordinary exploration uses an explicit common pool. Legendary Pokémon, Mythical Pokémon, the Dratini family, and Larvitar are reserved for future separate events. They currently have no acquisition entry point. Regions only restrict encounters. Evolution can cross generations; for example, Golbat from Kanto can evolve into Crobat from Johto. The three starters are still from Kanto.

Only one current encounter exists at a time; there is no follow-up queue. Home shows "Encounters 1" in the top right (tap it to jump straight to the encounter), and the menu banner shows "Resume encounter 1" or "Resume catch" for a waiting encounter or throw. Confirming a result returns to Walking and does not refill automatically. When the daily limit is reached, the menu banner shows "Daily limit reached (2/2)". See [Encounter rules and daily limit](usage-encounters.en.md) for eligibility, region and partner changes, and ball indicators.

Your partner has 3 health segments; the opponent has 5. Starting or resuming battle counts down 3, 2, 1 with buttons disabled. A cue appears 700 ms before each beat: red around the opponent means right-button attack; blue around your partner means left-button dodge. The outer ring meeting the inner ring marks the beat; the inner ring turns gold in the perfect window. A single grey dot on the bottom track previews the next beat neutrally (none on the last beat); bottom text shows countdowns, results, frenzy, and pause status. Attacks and dodges have no fixed order and never repeat three times in a row. On feints, the cue switches sides 350 ms before the beat; press for the side it jumps to. Rare Pokémon feint more often. Windows are ±180 ms (normal) / ±70 ms (perfect), tightening to ±140 / ±55 ms with faster 1.1 s beats (down from 1.5 s) and a blinking cue once the opponent falls below half health (frenzy). Judged beats vibrate 40 / 20 / 10 ms for perfect or special / normal / miss, skipped if walking occurred in the last 2 seconds. Each perfect fills 1 energy pip; at 3 pips, press both buttons (within 80 ms) on an attack beat for a 3-damage special move, whereas mistiming or using it on a dodge clears energy and costs 1 health. Wrong, double (without full energy), or missed presses count as misses; battles last at most 16 beats. Menu capture practice uses a random opponent, full battle, two throws, and real odds without consuming balls or adding records or achievements.

After a victory, each encounter allows at most two Poké Balls, and a successful capture ends the encounter immediately. For common Pokémon, the normal / nice / perfect capture rates are 85% / 92% / 98%. For rare Pokémon, they are 70% / 80% / 90%. Missing the window gives a 0% chance. Even a perfect throw can fail.

After a victory you go straight to the throwing page: hold the right button or touch and hold, then release as the outer ring around the Pokémon closes onto the inner ring (about 1.5 seconds after holding). This upper ring is the only release cue; the ball below has no charge ring. Waiting does not start the window and does not spend an attempt. The encounter must finish (a capture, or both balls used) before you can confirm the result and return home; there is no mid-encounter abandon or keep-walking option. If an old save has no usable Poké Balls, the throwing page shows "End encounter · Explore" as its only exit.

## Partners and evolution

You can own at most one Pokémon of each species and carry one partner at a time. Only the carried partner earns training steps. "Partner" in the menu shows the current partner, total walked and available training steps, and the cost of each evolution target. Unavailable targets are greyed out; selecting one shows the reason. Final forms show "Already in final form".

Choose "Switch partner" to open "My partners", pick a Pokémon in Pokédex order, then carry it from its details; backing out to the list restores focus on that species (or its evolved form). Returning through the list reopens Carried partner; "Back to menu" or tapping the top returns to the "Partner" tile.

Pure level-based evolutions cost the catalog level difference × 500 steps, counting from level 1 for a base form. Special conditions such as friendship, day/night, items, and trades are adapted to a cost of 10000 steps. Each branch has its own cost, shown in partner details.

When evolution becomes available, an "Evolve" button appears below the partner name on the home page. Tap it to confirm; for branching evolutions, choose a target in partner details first. You can also start from "Partner" in the menu. Evolution always requires confirmation.

| Evolution chain | Cost at each stage |
| --- | --- |
| Bulbasaur → Ivysaur → Venusaur | 7500, then 8000 |
| Charmander → Charmeleon → Charizard | 7500, then 10000 |
| Squirtle → Wartortle → Blastoise | 7500, then 10000 |
| Magikarp → Gyarados | 9500 |
| Pikachu → Raichu | 10000 |
| Chikorita → Bayleef → Meganium | 7500, then 8000 |
| Cyndaquil → Quilava → Typhlosion | 6500, then 11000 |
| Totodile → Croconaw → Feraligatr | 8500, then 6000 |
| Togepi → Togetic | 10000 |
| Tyrogue → Hitmontop / Hitmonlee / Hitmonchan | 10000 for the selected branch |
| Eevee → Vaporeon / Jolteon / Flareon / Espeon / Umbreon / Leafeon / Glaceon | 10000 for the selected branch |

Evolution replaces the original form; the Pokédex keeps its "Previously obtained" record. Remaining training steps stay in the source species' account; the target uses its own. The source form no longer appears in new encounters, so its remaining balance usually cannot be recovered through a new capture; an encounter already stored in the save can still be completed, and capturing there restores ownership and reuses the original balance. Eevee's seven branches and Tyrogue's three are listed above. Each save allows one branch per source species, selected in partner details without RTC day/night or Attack and Defense conditions.

Nincada can evolve into Ninjask or Shedinja. The Shedinja branch costs 10000 training steps and replaces Nincada. It does not grant an additional Ninjask, and it uses the same account rules as other evolutions.

If you already own the target, the entire operation is rejected. Both Pokémon and all step balances stay unchanged. Evolution does not deduct total steps, exploration steps, or balls, and does not add capture counts or first capture cards. Changing partners and evolving are limited to ordinary exploration or an encounter waiting for battle. If a save retry or clock sync confirmation is pending, or a battle or throw is in progress, finish the current flow first.

After confirmation and a successful save, an evolution animation plays for about 5 seconds. The original form gathers light, the two silhouettes alternate, and the new form appears. The new partner's details then open. After releasing the confirmation buttons, press either side button or tap to skip to the new form. Act again to open its details. Skipping does not undo evolution. If saving fails, an error appears first; the animation plays only after a successful retry of the same evolution. Restarting during the animation keeps the saved new partner, without replaying the animation or deducting training steps again.

"Preview evolution" at the bottom of a Pokédex entry plays its evolution animation, with a choice of branches where available. It requires no ownership or training steps and works with new saves or storage errors. Partners, training balances, and capture records stay unchanged. Finishing or skipping returns to the original entry. Final forms have no preview option.

## Page controls

Home shows the carried partner, region scene, and today's steps. A trusted date with incomplete records shows "Today (partial)"; an abnormal date shows "Today --"; when the time is unknown the device stays on the date screen instead of opening Home. The Home exploration progress bar shows a paused state while an encounter is active, the daily limit is reached, or the time is unknown, without misleading progress. Open "Settings → Date and time", correct the time, and choose "Save and sync". Successful sync resumes daily statistics and returns to Home or starter selection.

Press either side button or tap an empty area on the home page to open the menu. That action does not also navigate or confirm. Release all buttons and lift your finger before the next action. On Home, tap the top-left region pill to open Region directly (backing out returns Home, whereas opening Region from the menu returns to the menu), tap "Evolve" when available, or tap "Encounters N" in the top right to open the waiting encounter directly. Select "Back to exploring" at the bottom of the menu, or tap the top of the screen, to return home.

The menu fits on one screen. When an encounter is waiting or ready to throw, the banner at the top shows "Resume encounter 1" or "Resume catch", is selected when the menu opens, and can be confirmed or tapped. While you explore, it shows the steps left until the next encounter with a progress bar; when the daily limit is reached it shows "Daily limit reached (2/2)" without a countdown or progress bar; it suggests another region when this one is complete. It cannot be selected in those non-waiting states. Below are six tiles: Region, Partner, Pokédex, Records, Practice and Settings. A gold dot on the Partner tile means an evolution is ready. Returning from a page puts the focus back on the tile you came from.

"Records" shows your best daily steps at the top and four tiles: First captures (with the captured species count), Recent captures, Daily steps and Milestones. "Settings" contains Date and time and Language, with a reminder when the date is not set.

In ordinary menus, releasing the left button moves up, and releasing the right button moves down. Tile menus move left to right, then top to bottom, and skip the banner when it cannot be selected. Holding both buttons with any overlap confirms; you can press them one after the other. After confirmation, release both buttons before continuing. Visible touch buttons show pressed feedback and activate when you lift your finger; sliding off the target or past the drag tolerance cancels both. Multi-page menus support left/right swipes and the bottom page buttons; partner lists past one page and record details also support hold-to-repeat on a single side button. Tap the top to go back one level.

| Page | Controls |
| --- | --- |
| Battle / capture practice | Left button to dodge, right button to attack; touching the left/right half of the screen does the same |
| Pause | Tap the top (the pause symbol under the title) or hold both buttons for 800 ms to pause after the current beat ends; resuming counts down 3, 2, 1 first |
| Throw page | Hold the right button or touch and hold to charge, release to throw; the top edge never starts a throw |
| Practice throw | Same as the throw page; tap the top to end practice. Two throws per encounter, no Poké Balls consumed, and success does not add a Pokédex entry |
| Carried partner | View training steps and evolution costs, switch partners or choose an evolution target; cancelling confirmation returns here |
| Partner details | Choose a carried partner or evolution target; evolution requires another confirmation |
| Evolution animation | Press either side button or tap to skip to the new form; act again to open its details |
| Records | Page left/right; First captures opens on your latest catch or last viewed entry, and tapping `#NNN` cycles the five generations; tap bottom or top to return |
| Clock sync | Select a field and confirm to edit; left decreases, right increases (hold to repeat), both buttons finish editing; save at the end |
| Pokédex | Left button / swipe right for previous, right button / swipe left for next; tap the bottom type pill to cycle the five generations; tap top-left arrow or top to return |
| Pokédex interaction | Tap the partner in the center for a small hop, a heart, and a short vibration; the animation continues |
| Pokédex evolution preview | Tap "Preview evolution" at the bottom; press either side button or tap to skip to the new form; act again to return to the Pokédex |
| Short press of the power key | Triggers on press: while awake, enters power saving (except during the active flows below); while asleep, wakes the screen only, without triggering a page action |

The Pokédex wraps through 1–649 and pre-decompresses adjacent sprites while idle. Holding one side button repeats smoothly with no extra release step; holding both does not switch entries. Short drags, vertical swipes, and long-press releases do not count as taps.

After 30 seconds of inactivity, the device automatically enters power saving. You can also briefly press the power key. While the screen is off, the device continues counting steps, reading the clock, and saving. Encounters still trigger a vibration. When no vibration is active, saving is idle, and no USB host is connected, the main controller briefly enters light sleep until the next sample, both with the screen off and during ordinary awake idle periods. With a USB host connected, the controller does not enter light sleep; the screen can still turn off while the serial connection remains active. Only a short press of the power key wakes the screen. Touches, swipes, and side buttons neither light the screen nor trigger page actions while it is off. The wake action only lights the screen; release all buttons and lift your finger before continuing. Steps are not counted while the device is fully shut down. Double-pressing the power key triggers hardware shutdown through the M5PM1; see the [hardware notes](../README.en.md#hardware).

Active battles, practice, throw timelines, and evolution animations (including Pokédex previews) keep the screen on. A short press of the power key does not turn it off during these flows. The screen can turn off while paused, waiting to throw, or editing clock sync fields. The state and draft values are retained when you wake it. See [device observations and pending checks (Chinese only)](verification.md#设备观察与待验事项) for the verification scope.

Holding the power key for about 2 seconds and releasing it after the internal green LED lights still enters hardware download mode. This is an inherent device behavior; see the [M5Stack download mode instructions](https://docs.m5stack.com/en/arduino/stopwatch/program).

The battery level is estimated from voltage and may read high while charging. It turns red at 20% or below, and shows "--" when unavailable.

## Dates and saves

Midnight switches the daily statistics and daily encounter count while total steps, remaining exploration steps, partners, and permanent achievements are retained. The capture log stores first capture cards for 649 species, the 32 most recent captures, and capture counts for each species. Daily summaries retain the 14 most recent dates with records. Daily milestones are 1000 / 3000 / 5000 steps; lifetime milestones are 10000 / 50000 / 100000 steps.

The RTC stores UTC, and historical records retain the offset used at the time. Recalibrating within the same day does not clear progress. Moving the date backward or detecting an abnormal time puts the date into an unknown state, which returns to the date screen and pauses all gameplay. Choose "Set date and time" to open the clock page; it shows a draft warning and uses the last trusted date as a reference. To correct a mistakenly set future date, select "Fix date" during clock sync. Clock sync first saves a transaction awaiting confirmation, then writes to and reads back the RTC, and finally saves the confirmation. If a restart finds an unfinished transaction, you must confirm again.

The LittleFS dual-slot save normally saves ordinary step progress about every 30 seconds during safe phases. If step events have continued within the last 2 seconds, saving is deferred until the step events stop or 120 seconds have passed since the last periodic save. Encounters, victories, throws, and achievements are committed separately. If saving fails, the same result is frozen for retry. Retrying does not reroll the result, and rewards are not shown before the commit succeeds. Sudden power loss can lose unsaved steps. Active timelines and storage faults can still delay saving, so 120 seconds is not a data-loss limit for all situations.

If mounting fails, the device shows "Storage not initialized". It does not automatically format storage or overwrite old saves, and you can still browse the Pokédex. Corrupt saves, newer versions, and I/O errors each have separate messages, and the files are preserved. If one save slot is corrupt, the other valid slot can be recovered.

Upgrading preserves existing accounts, capture history, total steps, and the exploration balance. Newly added species receive no historical training steps; training from schema1 starts at 0. From schema7, old routes become generation-based regions. In-flight encounters can continue, and historical capture locations are retained. New encounters have unlimited Poké Balls; in-flight encounters that retain older throwing rules still use the saved inventory. The [Save migration contract (Chinese only)](design/save-migration.md) specifies encounter closures, refunds, inventory rules, and each version transition.

## Desktop simulation and E2E verification

After completing the [development setup (Chinese only)](development.md#环境与首次构建) and installing SDL2, start the desktop simulator:

```bash
rtk proxy mise run simulate
```

Use the arrow keys for the side buttons, Enter to confirm, and the mouse for touch and swipes. W toggles simulated walking; P turns the display off or wakes it. Closing the window saves to a separate desktop save directory. See the [simulator guide (Chinese only)](simulator.md) for all controls.

Maintenance follows the [verification requirements (Chinese only)](verification.md#每次任务的-e2e-验收要求): add coverage for new features, run checks for affected behavior, and run the full suite only when its criteria apply or it is explicitly requested. Targeted results cannot replace a required full run. Documentation-only changes need content, link, and formatting checks. The requirements also specify commands, isolated saves, evidence directories, and failure reporting. Host tests cannot verify physical step counting, screen appearance, or recovery from device power loss.

## On-device test mode

Test mode helps developers and maintainers reproduce problems and is outside ordinary gameplay. For the separate test save, hidden entry point, console controls, storage, restarting, and exiting, see [On-device test mode (Chinese only)](usage-test-mode.md). Test data is not written back to the regular save slots. The normal save before entering test mode can still update the regular save. Loading the regular save when exiting does not commit a startup record.

## Terminology

| Chinese term | English term used here |
| --- | --- |
| 遭遇 | encounter |
| 捕捉 | capture |
| 培养步 | training steps |
| 精灵球 | Poké Ball |
| 携带者 | carried partner |
| 伙伴 | partner |
| 图鉴 | Pokédex |
| 存档槽位 | save slot |
| 地区 | region |
| 路线 | route (Forest, Coast, and Cave before schema7) |
| 遭遇池 | encounter pool |
| 节奏对战 | rhythm battle |
| 蓄力投球 | charged throw |
| 校时 | clock sync |
| 首次捕捉 | first capture |
| 里程碑 | milestone |
| 培养账户 | training account |
| 规则版本 | ruleVersion |
| 存档版本 | schema version |
| 省电 | power saving / screen-off |
| 双槽存档 | dual-slot save |
