# Native CD-DA command and sector owner

The bounded owner accepts the track-addressed D8/D9/DA commands needed by the
source-locked Theron CD_PLAY path. It owns immutable PCM for JP tracks 13 and
17, verifies the original JP CUE and Track 02 identity, and compares every
Track 02 user sector against the live authenticated drive. The WAV corpus
identities are 66282bfef04330e0a273e2f4ff15ec01 and
57c003822ea247a7ca7b1e614585c8de, respectively, measured on the retained
JP PCM files paired with the original CUE. They are corpus identities.

The model follows Ares commit 43af5c298b70815aa23b165f344c38a8f37b7d97,
ares/pce/pcd/{pcd.cpp,drive.cpp,scsi.cpp,cdda.cpp}. Its seek latency is
the reference model's estimate, not a physical measurement. The PCD clock
drives sector and sample boundaries. The native timed fader is applied to
stereo CD-DA at the mixer timestamp. D9 modes loop, IRQ and once follow that
model, including its unverified end-IRQ behavior. Other address formats,
unbound tracks, US audio, and DD subchannel remain unsupported.

Bind with theron_v1_native_cdda_bind after initializing the CD drive and
ADPCM DMA and before advancing the shared clock. Close the owner after
stopping clock and mixer activity, before destroying either device. Binding
does not establish the gameplay event that calls CD_PLAY.
