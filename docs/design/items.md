> This item type is a plugin. A shelf plug-in adds functionality to your shelf.

# Overview

---

Every type of item comes from a plug-in: a Qt library dropped into a plug-in
directory, which brings its own settings. The built-ins are plug-ins too
(`clock.so`, `tasks.so`, …), so that the program's own items prove the interface
is enough, as Photon's did. Groups and drawers belong to the program, since they
hold the others.

A plug-in is found in `<prefix>/lib/muon/plugins` or
`~/.local/lib/muon/plugins`, or anywhere through Browse… on the New Item page.
People share plug-ins as source, built against the muon SDK that muon installs.
A plug-in built for another version of muon or Qt is refused; its items keep
their place and settings and show as unavailable, as does an item whose plug-in
cannot run here (World View without fvwm, the tray without stalonetray).

Each plug-in tells the program:

- its type's name, icon (pixel art, 16 and 32 pixels; a plain plug if it has
  none) and description, one sentence;
- which shelves it fits, side or horizontal;
- whether there can be only one (the tray);
- why it cannot run here, if it cannot.

Its settings page is made of titled groups, laid out by the settings window. It
keeps its settings through the program, which writes them to the config.

The program shares with plug-ins: the palette, the painters (bevels, rules,
buttons), fonts and the Font group, and the services it runs once for everyone:
the window list, PulseAudio and MPRIS. Two items that need the same service
share it.

## Instances

There can be any number of items of one type, e.g. two clocks for two time zones
(planned), several separators. Each has its own name and its own settings.

# Shared Elements

## Padding
Face above and below an item's content, in pixels. 
- Default = 0. 
- Shelf only, not popped-out windows.
- On every item's page but Separator, in its own section `Layout`.

## Name and titlebar

Every item has a name, its type's by default. An item can show a titlebar with
it, as the Python shelf's group headers did: a cell holding a + or −, then the
name on a lighter face, an etched line under both. A click on the titlebar
collapses the item to the titlebar alone, and opens it again.

- Titlebar and Collapsed in the Layout section under Padding, on every item's page but Separator.
- Titlebar on by default for groups, off for other items.
- Collapsed unavailable while Titlebar is off; turning Titlebar off opens the item.

## Groups

> A group holds items in a column or a row.

A group holds items in a column or in a row, and can hold groups. Moving a group
moves everything in it, into a window too.

- Direction follows the shelf: column on side shelves, row on horizontal ones.
- Between a group's items: the shelf's spacing, a rule above 0.

## Drawers

> A drawer keeps items out of the way until they are wanted.

A drawer is a group shown as one button. A click flies its items out beside the
shelf, on the desktop's side, over the windows. It stays open while used, and
closes on a click elsewhere, a second click on its button, Esc, or another
drawer opening. A pin keeps it open.

## Windows

Any item can leave the shelf for a window of its own and come back to its place.
The window manager's title carries the item's name, so the titlebar is hidden
there. The window opens where it was last.

## Menu

Right-clicking an item gives Settings…, which opens the settings window at that
item, Pop out or Dock, and Remove, then the plug-in's own entries: the sound
output, the media player.
