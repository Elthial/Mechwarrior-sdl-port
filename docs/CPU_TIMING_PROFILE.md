# Game speed and sound synchronisation

`MechWarrior.ini` selects the host CPU-work budget. The approved default is:

```ini
cpu_cycles_per_ms=2500
```

Lower values slow CPU-bound game work; higher values accelerate it. This is a
measured reference-workload budget, not a promise of exact DOS instruction
timing. Do not infer campaign days, weapon reload intervals or BattleMech speed
directly from this setting.

The host timing code paces the preserved game loop. It does not replace the
BattleMech movement rules or give enemy Mechs a separate speed multiplier.
Audio retains its own hardware-rate scheduling. A slower weapon sound is not
fixed by changing weapon damage, ammunition or movement arithmetic.

The former large queued-audio delay and later long-run clock drift were addressed.
Actual-device listening and broader mission testing still matter: a synthetic
queue test cannot certify walking sounds or weapon-effect synchronisation.

For timing reports, record the configuration, mission and chassis, and compare
player movement, enemy movement, gait and weapon effects together. Preserve
the approved default while investigating unrelated gameplay faults.

## Lance cockpit timing

With a lancemate present, the host counts terrain sight lines and height
samples, surface patch tests, vertex cache requests on both geometry paths,
EGA polygon fills, video traffic and terrain radar redraws. Two scenes with
similar video traffic can require very different amounts of CPU work.

The four-unit costs in `SDLBackend_Time.c` estimate instructions per operation.
They come from replaying the 1989 DOS loop and comparing scenarios 30 and 6
at 2500 cycles/ms. For example, the first ordinary tick used 178 terrain
samples in the attack and 942 in the defence. The original instruction
counts were 516,030 and 897,900. The estimates are 516,859 and 898,233.

With two or three friendly units the same estimate ran up to 15% slow in
the measured missions. These deployments share a separate estimate for
the complete tick. It counts world surface queries, view projections and
wide polygon facing tests, including work discarded before drawing. The
host selects the estimate by counting occupied friendly slots at cockpit
entry each iteration. Roster gaps and enemy count do not select a profile.

Controls, cockpit entry and page presentation share one iteration start.
Waiting at those points lets the speaker timer advance between a weapon
shot and a footstep. Time already spent counts toward the final deadline.
Solo play retains the original port calibration
of 24,080 cycles plus 263,005 cycles per 14,154 video bytes. All profiles
charge EGA bus time separately.

This is an estimate for live play. Different deployments, views, CPU
budgets and host load can change timing. The game needs no DOS executables,
recordings or timing tables from a particular battle.

## Orders, inspection and loss

With a lancemate present, the CPU estimate follows the screen selected
after movement and AI. The orders editor can select another screen while
drawing. The host accounts for loading the map, reusing or redrawing it,
inspecting a 'Mech and reloading the cockpit separately. A full cockpit
page copy after the swap incurs EGA bus time without a second drawing cost.

The original loop still waits for the orders timer and runs the loss
sequence. Each cockpit flash fills the viewport and redraws its struts
before waiting 24 timer interrupts. Other screens change the border.
At 2500 cycles/ms the measured DOS sequences took about 2.20 and 2.03
seconds respectively. CPU pacing leaves the PIT frequency unchanged.
