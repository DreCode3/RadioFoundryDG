<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# GD-88 codec map: 12 table references missing

The `gd88-2210` codec map lists 69 table references, and the stock code holds 81. The 12 it leaves out have no effect
today, because HR_C7000 boards copy the codec tables to their stock modem SRAM address and never rewrite `table_refs`
([codec-placement.md](../docs/spec/codec-placement.md), "Tables: unchanged"). The map must be fixed before any
HR_C7000 board moves its table window.

Status: not raised upstream yet. Raise it as an issue (draft below) after the Discussion has its answers, and before the
pull request series, so the maintainers can re-run their own analysis.

## Where it came from

The spec-writing team for the CS120D port (Covalue D5, also HR_C7000) found it on December 2, 2026. Their codec maps
for three CS120D builds list 81 table references. Asked to compare, they checked the GD-88 stock file the `gd88-2210`
map names (SHA-256 `6b907bd067fc50893427f73159b3815cde37e407a738ab652df8fefef344e238`):

- Once table and self-reference words are zeroed, plus two words that point at unrelated application RAM (`+0x07B4`,
  `+0x07F8`), the GD-88 code window is byte-identical to the three CS120D windows (`0x131E4` bytes each).
- The GD-88 code holds addresses into its own table window at all 12 offsets below, each pointing at the same offset
  from the table base as in the CS120D maps.

Their report gives offsets and hashes only, no codec bytes. It is static analysis, not an execution test.

## The 12 offsets

Code offsets in `gd88-2210`'s code window. Each is a literal word (`"kind": "word"`).

| Code offset | Code offset | Code offset | Code offset |
|---|---|---|---|
| `0x1898` | `0x1E84` | `0x2860` | `0xAD74` |
| `0x189C` | `0x1FD0` | `0xA8E4` | `0x11364` |
| `0x1B8C` | `0x1FD4` | `0xAD60` | `0x131E0` |

The CS120D maps give each target's offset from the table base, so the GD-88 targets follow from `gd88-2210`'s table
run address (`0x18001204`). Those maps are in the team's report, outside this repository.

## What else may be affected

Checked from the map files alone (December 2, 2026). None of the nine GD-88 maps lists any of the 12 offsets.

| Maps | Code length | Likely affected |
|---|---|---|
| `gd88-2210`, `gd88b-2210` | 78,308 bytes | `gd88-2210` confirmed. `gd88b-2210` has the same length and the same 69 offsets, so probably |
| `gd88-2303`, `-2405`, `-2406`, `-2501`; `gd88b-2303`, `-2401`, `-2501` | 76,576 bytes | Unknown: a different codec build, so these offsets may not apply |

The maps came in with upstream commit `3c79cf1e5` ("GD-88: port to both SoCs") on `feature/gd88_bringup`. `main` has
no GD-88 maps yet.

## Issue draft

**Title:** Codec maps: `gd88-2210` misses 12 table references

> The `gd88-2210` codec map lists 69 `table_refs`. A static check of the stock file it names finds table addresses at
> 12 more code offsets: `0x1898`, `0x189C`, `0x1B8C`, `0x1E84`, `0x1FD0`, `0x1FD4`, `0x2860`, `0xA8E4`, `0xAD60`,
> `0xAD74`, `0x11364` and `0x131E0`. Each points into the map's table window.
>
> Nothing breaks today, because HR_C7000 boards keep the codec tables at their stock address. A window move would leave
> these 12 words pointing at the old tables.
>
> `gd88b-2210` has the same code length and the same 69 offsets, so it probably has the same gap. The 76,576-byte
> builds (2303 and later) are a different codec build and weren't checked.
>
> Could the map's authors re-run their table-literal scan on these builds? The same codec appears in another HR_C7000
> radio's firmware with all 81 sites, if a cross-check helps.
