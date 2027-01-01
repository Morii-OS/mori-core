# Mori's text faces, and why they are these ones

## The design

Mori's interface is drawn to the shape of Apple's SF Pro: a humanist sans at 9 pt,
four UI weights - Regular 400, Medium 500, Semibold 600, Bold 700 - ordinary interface
text at Semibold, and Bold reserved for the words that have to stand out from it.
Semibold is what a session starts on: at the sizes Mori uses, 400 goes thin against a
light panel, and a step up from it still has somewhere to go.

## The licence, and what it rules out

SF Pro is distributed by Apple under the Apple Font License, which permits use of the
fonts **on Apple's own platforms** and forbids redistributing them. A Debian-based
desktop is not one of Apple's platforms, and a Mori image is a redistribution.

So **Mori does not ship SF Pro, link against it, download it, or point a package at
it.** No Mori repository, archive or installer contains an SF Pro file, and none of the
code below assumes one exists.

## What ships instead

The desktop's default sans-serif face is **Inter**, by Rasmus Andersson, under the SIL
Open Font License 1.1 - a licence that allows exactly what Mori does with it, including
packaging and modification. Inter is not a clone of SF Pro; it was drawn to the same
intent (a screen-first humanist sans with SF-like proportions and a wide weight range),
and it carries the four weights the design needs, which is why the weight setting below
is a number rather than a family-specific name.

- Debian package: `fonts-inter` (Recommends of the desktop metapackage).
- System-wide default: `56-cutefish-sans.conf`, which prepends Mori's preferred faces to
  `sans-serif` for the login screen and for programs outside a session.
- Per-session default: `Appearance/Font` in the appearance service, resolved from the same
  preference order the moment it is first read - see the next section.
- Fixed pitch: `Appearance/FixedFont`, Noto Mono, under the same OFL.

Nothing here is a hard dependency on the file being present. If Inter is not installed,
fontconfig's own `sans-serif` default answers instead and the desktop draws its text in
whatever the distribution maps that to; the appearance service never writes a family it
cannot find, and Settings lists only families fontconfig actually knows.

## The preference order, and SF Pro when it is there

SF Pro is the face the interface is drawn to, so **Mori asks for it first**. It is named and
never shipped: the Apple Font License permits the fonts on Apple's own platforms and forbids
redistributing them, and a Debian desktop is neither a redistribution-friendly archive nor
one of Apple's platforms.

The order lives in one place, `appearance/uifont.h`:

```
SF Pro, SF Pro Text, Inter, Noto Sans, DejaVu Sans
```

The first name fontconfig has faces for is the family Mori uses, and it is used everywhere
the same way:

- the family a session starts with (`ThemeManager::systemFont`, and the value written into
  the service's file when nobody has chosen one),
- the family written into `~/.config/fontconfig/conf.d/99-cutefish.conf` when the stored one
  has gone missing (`fontconfigwriter.cpp`),
- the families `56-cutefish-sans.conf` offers to `sans-serif` for the login screen and for
  programs started outside a session.

So a machine whose owner has licensed and installed SF Pro draws in SF Pro from the login
screen onward without anyone opening Settings, and a machine that has not - which is every
Mori system out of the box, because Mori ships no SF Pro file and points at no download -
draws in Inter. **There is nothing to install to get Mori working**; SF Pro is an addition,
not a requirement.

A person who has installed SF Pro and wants the interface in it without waiting for a new
configuration can also pick it in **Settings ▸ Appearance ▸ Fonts**: the family list is
whatever fontconfig reports, so a locally installed face appears in it and works. Mori stores
the name and asks fontconfig for it - it does not fetch, bundle or require the font, and a
system without it simply shows the next family in fontconfig's order.

## The weights

`Appearance/FontWeight` holds one of 400, 500, 600 or 700. It is a number, not a name,
because both SF Pro and Inter answer to those four and a choice then survives the family
changing underneath it. A value outside them - written by another program, or from an
older file - is fitted to the nearest, with ties going to the lighter one, so the session
only ever reports a weight it can apply. See `fontweight.h`, which owns the table.

The number reaches the rest of the desktop in two places:

- **Mori's own applications** through the toolkit: `Theme::fontWeight` is the default
  weight a `Label` draws at unless the widget names one itself, so a change lands in
  every window on the next frame without rebuilding them.
- **GTK and other toolkits** through the font description written by
  `gtksettings.cpp`, which spells the weight Pango's way - `Inter Medium 10`,
  `Inter Semi Bold 10`, `Inter Bold 10` - and leaves Regular out, as a description
  does.

fontconfig is deliberately *not* told to force a weight: a system-wide weight assignment
would flatten the difference between body text and bold text everywhere, including in
documents the user is reading. The weight is what the interface asks for, not what every
font on the machine becomes.
