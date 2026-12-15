# Style

Visual rules for Vox Mortis. This is the start of the note, not a finished system. Add a rule when a new surface needs one. Do not invent a color or a corner for a single screen.

The page is a cogitator: crimson bar, dark panels, bone type, brass on the things a hand presses. Share Tech Mono is the only face.

## Color

Tokens live on `:root` in [app/src/index.css](../src/index.css).

| Token | Use |
| --- | --- |
| `--bg` | Page |
| `--panel` | Buttons, the spirit box, the terminal frame |
| `--ink` | Body type |
| `--muted` | Secondary labels |
| `--line` | Borders |
| `--crimson` | The system bar |
| `--brass` | Button corners, headings, the held pad |
| `--hold-ink` | Type on a held pad button |
| `--awake` | Spirit text and border when the board answers |
| `--silent` | Spirit text and border when it does not, and the readout corner |

`--silent` on a readout corner is a mark, not an alarm. It does not mean the terminal failed.

## Corners

Two cuts. They are not interchangeable.

Buttons take the top-left cut, with a brass slash. That is every `.control`: ENGAGE, REBIND, the canticle slots, and the motive pad. The slash stays brass when the pad is held. The button fill turns brass and the type turns `--hold-ink`. The slash sits in the cut, on the page, so it does not flip to the dark ink.

Readouts take the bottom-right cut, with a rose slash (`--silent`). That is the spirit box and the awakening terminal. They are not buttons. A new panel that only displays gets this cut. A new control that can be pressed gets the brass one.

The spirit line stops short of the readout cut so it does not run into the slash. Button labels stay clear of the top-left cut the same way: the cut is a corner, not a bite out of the word.

Slot selects, while rebinding, stay square. They are not either of these cuts. A brass edge on the right is enough until that surface earns a rule.
