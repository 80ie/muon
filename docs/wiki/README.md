# Wiki

Agents' notes on how muon works: what the code cannot show. Measured facts
about X, fvwm and the programs muon drives, the numbers behind the palette,
and options tried and rejected, with why. The owner's specs are in
`docs/design/`; this wiki serves them and never overrides them.

Keep a page short. Write down what was verified and how, in one or two
sentences; leave out what reading the code would tell. When code changes a
fact recorded here, change the page in the same commit. Distilled on
2026-11-24 from the spec that drove the C++ rewrite
(`git show 9cacf31:docs/spec.md`), which has the full detail.

- [x11.md](x11.md): the X connection, the window model, thumbnails
- [foreign-windows.md](foreign-windows.md): embedding other programs' windows; the pager and the tray
- [fvwm.md](fvwm.md): what fvwm does with muon
- [wayland.md](wayland.md): what compositors offer a shelf, labwc first
- [drawing.md](drawing.md): the visual rules
- [palette.md](palette.md): ramp, generation and exports in numbers
- [audio.md](audio.md): PulseAudio through `pactl`, the analyzer plan
- [mpris.md](mpris.md): players, position, cover art
- [config.md](config.md): files and their history
- [plugins.md](plugins.md): research for the plug-in interface
- [testing.md](testing.md): renders, goldens, `fvwm-rig`
- [packaging.md](packaging.md): the RPM and what it runs on
- [photon.md](photon.md): how QNX Photon's shelf works, read from its files
- [photon-look.md](photon-look.md): Photon's look pixel by pixel, the default theme's target
- [icons.md](icons.md): Photon's icons as files, the sorted tree and the rule that sorted it
- [decisions.md](decisions.md): rejected options
