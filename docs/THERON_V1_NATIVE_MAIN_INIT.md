# Theron native main initialization

The native main initialization owner in `src/theron/theron_v1_native_scene_main_init.c`
advances bounded portions of the original regional code. It reads the
authenticated Track 02 source and checks instruction bytes, mapped banks,
return frames and relevant RAM before handling each supported path.

The US paths include the packed record decoder, pointer construction and
visibility scan. The mapper transition after the source call at $46AD is
qualified against the source bank value. The JP paths use separate regional
owners for the row and plane operations. Unsupported states stop rather
than advancing through an unverified path.

## Verification

Run the following tests with the authentic regional media and the runtime
environment configured for the Theron tests.

- `theron_v1_native_scene_main_init`
- `theron_v1_native_game_timed_jp` and `theron_v1_native_game_timed_us`
- `theron_v1_native_scene_jp_blookup` and `theron_v1_native_scene_jp_row_timed`

The focused tests use source bytes from the authenticated media and
constructed register and stack values to exercise individual branches.
Those values are not captured gameplay states. Strict regional replay and
movement verification remain separate. The bounded owners do not establish
complete native gameplay.
