# Design

The owner's specs: what each part of jian is, how it should feel, and why.
Agents propose changes to these docs and edit them only when asked. How things
work, measured facts and rejected options live in `docs/wiki/`.

Status: drafts, written 2026-11-24 from a conversation with the owner, to be
rewritten in the owner's voice. Lines marked **Open** are undecided.

## Words

The vocabulary is Photon's, on screen, in the config and in these docs.

- **Workspace**: one monitor.
- **Shelf**: a bar along one edge of a workspace.
- **Item**: anything on a shelf.
- **Plug-in**: a library that adds a type of item.
- **Group**: an item that holds items, in a column or a row.
- **Drawer**: a group shown as one button, whose items fly out.
- **Separator**: an item that takes up unused space.

## Docs

- [shelves.md](shelves.md): workspaces, shelves, collapsed mode
- [items.md](items.md): items, plug-ins, groups, drawers, windows
- [settings.md](settings.md): the settings window
- [palette.md](palette.md): colors, and where else they go
- [plugins/](plugins/): one doc per built-in plug-in

## Order of work

A proposal.

1. Small changes that need nothing below: sound's icon size, clock's insert
   menu.
2. The plug-in interface and SDK, with every built-in moved behind it and
   nothing changed on screen.
3. The config as TOML, keyed by item instead of type, importing
   `config.ini` once.
4. The settings tree in place of the Layout page and edit mode: header
   strip, New Item, Cancel and Done.
5. Separator; tasks stop taking the spare room.
6. The Font group, in clock, media and tasks.
7. Groups, titlebars, collapsing.
8. Drawers and flyouts.
9. Workspaces, several shelves, horizontal shelves.
10. Closing a shelf, auto-show, standard increments.
11. Collapsed mode.
