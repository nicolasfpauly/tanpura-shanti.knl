# Shanti

Six voices of plucked strings and vocals. OP-1 original · Hundekraft 3.3.2

[Open the Shanti page and kolam generator](index.html). If viewing the source on GitHub, download the repository to open the interactive page locally.

## Shanti 0.8.0-beta2 · Orbite

[Download shanti.knl](https://raw.githubusercontent.com/nicolasfpauly/tanpura-shanti.knl/codex/initial-backup/shanti.knl) · [Source, tests and build instructions](native-shanti-0.8.0-beta2/README.md) · [Previous release](https://github.com/nicolasfpauly/tanpura-shanti.knl/releases/tag/v0.7.2-rc1)

Turn green for harmonics. Push red past 95% and tilt the OP-1 to steer the trail.

**Updating in Kennel** • Back up your sounds first. If Kennel reports a name conflict, remove the previous `shanti.knl` plugin, refresh the inventory, then install the new file. Keep your presets. The engine ID remains `shanti`, though the timbre has changed.

The engine and filename are now **shanti**. The
[28-preset ZIP](https://github.com/nicolasfpauly/tanpura-shanti.knl/releases/download/v0.7.2-rc1/Shanti-presets-28.zip) contains the supplied
sounds converted to that engine name. Existing Shanti presets already work;
no reinstall is needed. Seven of the latest eight presets use the Hundekraft
reverb (Kali); `corde nue` is dry. This archive does not include personal edits
made on the instrument.

Listen to the earlier 0.7.2-rc1 dry native DSP: [blue 0/50/99 — strings](native-shanti-rc4/audio/01-cordes-bleu-0-50-99.mp3),
[blue 0/50/99 — MM](native-shanti-rc4/audio/02-mm-bleu-0-50-99.mp3),
[six-note chord sweep](native-shanti-rc4/audio/03-accord-bleu-aller-retour.mp3).
These are offline renders with explicit envelopes, not OP-1 recordings.

## Playing Shanti

| Encoder | Sound | Screen |
| --- | --- | --- |
| Blue | Soft / round through rich jawari and vocal presence | Harmony counter, rice and kolam density |
| Green | Resonator body, beating and slow drift | Interlacing pattern |
| White | A, AU and closed-mouth M | Kolam stencil and frame |
| Red | Plucked strings through vocal blend | Om, lamp and Orbite at 95–100% |

Turn normally for roughly three Harmony points per detent, or hold **Shift**
for one. Faster turns use the firmware’s accelerated deltas. For a vocal sweep,
raise Red, centre White and modulate the white synth parameter with a slow
bipolar LFO. The 25–75% white range reaches all three phonemes. Tilt steers the trails.

[Earlier builds and experiments](https://github.com/nicolasfpauly/tanpura-shanti.knl/tree/archive/pre-dev3)
are archived on their own branch. See the [licence](LICENSE), [notice](NOTICE)
and [Kolam Maker licence](LICENSE-KOLAM-MAKER).
