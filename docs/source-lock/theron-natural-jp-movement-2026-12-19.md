# Original Japanese movement capture

A private, isolated Mednafen 1.32.1 session reached the Japanese dungeon using
original Track 02 and System Card 3. No guest memory or input ordinals were
changed. The screenshots are kept outside the repository with the private
capture. This establishes reference gameplay and movement, not native entry.

The Track 02 ISO MD5 is `62a39bbf43415c9739c41c2481080a49` and its SHA-256
is `9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.
The CUE SHA-256 is `0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77`.
The Mednafen executable SHA-256 is
`5c38a2b9eb9f6103463308c78c57d632b44f8b2745cbd8db8b5df6d772941c6d`.
The System Card SHA-256 is
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.

The isolated Xvfb session used PCE Fast with Run on Return, Button I on Z,
Button II on X, and the directional pad on the arrow keys. After a five-second
startup wait, hold Return for four seconds, wait three seconds, hold Z for
four seconds, wait two seconds, hold Z for four seconds, and wait two seconds.
Press Z sixteen times for one second each with one-second gaps. After a
one-second wait, the dungeon appears. The capture then pressed the emulator's
F5 command for 0.5 seconds and waited two seconds. No state file was observed.
For each movement, hold X for 0.2 seconds,
hold the arrow for 0.5 seconds, release the arrow, wait 0.2 seconds, release X,
and wait one second. The capture used Right, Up, Left and Down in that order.

The screenshot SHA-256 values are

- Initial dungeon `ff932c1fbbc6985c845a7b3ca206f46b52d0de4b35df61d0c97f495ba7f6586d`
- After turning right `7b14c5a60fd004f8faffe7ef5a54958175b70d2e48d15a29f7293cc6dcb497f3`
- After moving backward `f8b23b5387b88265c84f1c41ba0a4217e52c39111f52381942e9fd3e19c1a98f`

The isolated 2048-byte backup RAM image retained SHA-256
`de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa`.
It contains no progressed save. The [original manual](https://mocagh.org/ftl/theronsquest-manual.pdf)
describes automatic saves on stage completion. The emulator save-state
command does not establish a game-produced backup save.
