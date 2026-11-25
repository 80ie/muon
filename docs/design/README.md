# Design

The owner's specs: what each part of jian is, how it should feel, and why.
Agents propose changes to these docs and edit them only when asked. How things
work, measured facts and rejected options live in `docs/wiki/`.

Status: drafts, written 2026-11-24 from a conversation with the owner, to be
rewritten in the owner's voice. Lines marked **Open** are undecided.

## Words

- **Shelf set**: container for shelves and settings, like palette and monitor. The initial set is named "Workspace".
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
