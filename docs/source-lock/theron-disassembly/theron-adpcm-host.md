# Theron ADPCM host mixing

The existing ADPCM device produces one signed 12-bit predictor per
nibble clock. The nominal sample rate is 32000 / (16 - rate), as
documented in [the device notes](theron-adpcm-device.md). The
[ares PC Engine CD implementation](https://github.com/ares-emulator/ares/blob/43af5c298b70815aa23b165f344c38a8f37b7d97/ares/pce/pcd/adpcm.cpp)
uses a 32000 Hz stream and a divider. The host adapter uses an integer
phase accumulator and sample hold at the caller's host rate. It scales
the 12-bit value by 16 and saturating-adds it to each S16 stereo channel.
These are host mixing choices. Analog filtering and hardware gain are
not modeled.

The caller begins the adapter after each successful device play, resets
it on stop or replacement, and owns the device and SDL stream lifetimes.
The SDL queue helper accepts only matching native S16 stereo input and
at most 256 frames per call. It does not open a device, start playback,
or generate data when the decoder is idle. Queue failure can consume
decoder frames, reported through the output count. The caller owns
scheduling against emulated time and any other audio sources. This
adapter does not implement CD transfers or game command dispatch.
