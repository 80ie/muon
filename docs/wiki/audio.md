# Audio

## Sound through `pactl`

No library: `pactl subscribe` runs as a subprocess. After each burst of
events about a sink or the server, `pactl -f json info` and `pactl -f json
list sinks` give the default sink and every sink's volume.
`set-sink-volume`, `set-sink-mute` and `set-default-sink` change them.
Choosing an output sets the default sink, which `@DEFAULT_SINK@` follows, so
nothing goes to fvwm (the old `InfoStoreAdd media_output` is gone).

A subscription that ends, as when pipewire-pulse restarts, starts again after
two seconds, doubling to about a minute while the server stays away; nothing
signals its return.

An output's icon and name are the user's, by sink name: a line-out or SPDIF
port names the jack, not what is plugged into it. Icons are theme names or
absolute paths, chosen with KDE's `KIconDialog` (no portal offers an icon
chooser).

## Analyzer, not built

A Boom-style spectrum (Strawberry): bars under gravity, peak caps that hang
then drop. A strip of the sound item, not media.

- Capture: `parec -d @DEFAULT_MONITOR@ --format=s16le --rate=44100
  --channels=1 --latency-msec=20` under `QProcess`, with the same restart as
  `pactl subscribe`. The monitor follows the default sink. A libpipewire
  stream would cut latency and could follow one player, at the cost of a
  dependency.
- Spectrum: 512 to 1024 samples, Hann window, log-spaced bands in dB. A
  radix-2 FFT is about thirty lines; no fftw.
- Paint: 25 to 30 fps, only while playing and visible.
- Known: the monitor carries every sound on the sink; it is taken before
  hardware volume, so bars don't shrink with volume; 20 to 40 ms latency; an
  open capture keeps the sink from suspending, so open on MPRIS `Playing`,
  close on pause.
