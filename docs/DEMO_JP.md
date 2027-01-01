# The Japanese demo (PAPX-90096)

"Tomba! The Wild Adventures (Demo)". Looked at on 2027-01-01; runs in the port (docs/PORT.md 0.11.1). Not decompiled. Names below are our translations.

| | |
|---|---|
| Image | 107415840 bytes, 45670 sectors, sha1 `3b709ff6f73eddf0b722422b8d906bc05c863339` |
| Volume date | 1999-08-13; the programs are of 1999-08-11 (USA disc: 1999-12-24) |
| `MAIN.EXE` | sha1 `3bf5521e1aaaee93811ba19a7ccfeed1d7b04e6d`, text 0x80010000, 0xA8000 B, entry 0x800853C8 |
| Boot | `LOGO.EXE` (plays `LOGO.STR`), then `MAIN.EXE` |
| Overlays | A00, DEMO, GAME, OPN, SOP (START is 4 bytes): one area, the first |
| Movie | `TAIKEN.STR`, 5125 frames: a trailer, with the release planned for 28 October 1999 at 5800 yen |
| Music / voices | no `BGM.XA` / `VOICE.XA`; one `PUREPURE.XA` of 9.4 MB |

## Against the USA version

- Code of MAIN: of the 1749 USA functions 924 are there unchanged, 225 were placed although changed, 600 were not found by `tools/port_vermap.py` (changed too much, or absent).
- Data: of the 26 files of A00, 10 are byte for byte in the USA `TOMBA2.DAT`; the others changed, some slightly, some almost whole (not looked at one by one).
- A game lasts ten minutes, then "Game Over! ... To Be Continued..." and the title. There is no saving.

MAIN holds the names of the whole game, not only of the demo's area: 146 items and 134 events. They are in the order of the final tables, which tells what
some leftovers of the final game were:

- **Event 63**, "(Open)" in the USA version, was **"The Small Temple"**, next to the Nishiki Bird's events.
- **Item 85**, "(not use1)", was the **"Temple Password"** ("needed to enter the temple"). Event and item belong together: a cut errand.
- **Item 13**, "(empty)", was a **fourth pair of pants**. The demo has green, purple ("a little faster"), white ("fast") and red ("very fast"), each with its colours
  in `f_RedrawPants` (0x80063284; palettes at 0x8009E7D8); the final game has green, blue and red. The purple ones in the trailer are item 11, the later Fast Pants.
- **Item 84**, the Nishiki bird's wings, was the "Nishiki bird's gondola".
- **Item 55**, the Golden Sun, was the "Fragment in Three" ("collect three and...?"); the Golden Moon and Star were added later. Item 52, the Carpenter Book, was the "Book of Crystal".
- **Three errands changed** where the final game has the Tiny Mouse's Berry Nuts, the Annoying Mushroom and the Berry Nuts Harvest: "Collect the Heavy Stones",
  "The Broken Pulley" and "Collect Many". "The Mermaid's Song" stands where the Closed Clamshell is.
- **The Water Temple was not written yet**: its main events and the last ones are placeholders ("Main 1" to "Main 13", without 8, which is "The Last Evil Pig!?").
- **Not in the demo's tables** (items 146-167 of the final game): the Small Mud Clump, the bells, the Mermaid's Harp and its parts, the proofs of friendship, the Crystal, the Miner's Ring, the flower,
  the 100-Year Amulet, the Golden Moon and Star. Nor the last events: Nishiki Bird Servants, Precious Ring, Yan, 100-Year-Old Man, the Crystal Panel.
- The option to check a memory card of the first game for the largest AP is already there, in text at least.

## Known before

The Cutting Room Floor describes the demo (purple pants in the trailer, seven coins in the trolley game, the ten minutes, another voice for Tomba; read through a search
result, the page itself is blocked from the container). The Tomba wiki's 42 events and 31 "dummy" ones do not fit this disc: it has 134 named events, 12 of them placeholders, and
"dummy" is what its list of places is filled with. The wiki probably means the USA demo. Whether the points above were published before is not known.
