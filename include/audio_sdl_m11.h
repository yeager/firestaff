#ifndef FIRESTAFF_AUDIO_SDL_M11_H
#define FIRESTAFF_AUDIO_SDL_M11_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    M11_AUDIO_BACKEND_NONE = 0,
    M11_AUDIO_BACKEND_SDL3 = 1
} M11_AudioBackend;

typedef enum {
    M11_AUDIO_MARKER_NONE = 0,
    M11_AUDIO_MARKER_FOOTSTEP,
    M11_AUDIO_MARKER_DOOR,
    M11_AUDIO_MARKER_COMBAT,
    M11_AUDIO_MARKER_CREATURE,
    M11_AUDIO_MARKER_SPELL,
    M11_AUDIO_MARKER_COUNT
} M11_AudioMarker;

#define M11_AUDIO_SAMPLE_RATE 22050
#define M11_AUDIO_CSB_AMIGA_ANIM_DEVICE_PERIOD 650
#define M11_AUDIO_SOURCE_SND3_SAMPLE_RATE 6000
#define M11_AUDIO_SOURCE_SND8_SAMPLE_RATE 11126
#define M11_AUDIO_DM1_PC34_SWSH_SAMPLE_RATE 6000
#define M11_AUDIO_DM1_PC34_SWSH_SAMPLE_BYTES 4232
#define M11_AUDIO_DM2_FMTOWNS_TITLE_SAMPLE_RATE 5500
#define M11_AUDIO_DM2_FMTOWNS_TITLE_SAMPLE_BYTES 12862
#define M11_AUDIO_DM2_FMTOWNS_TITLE_SAMPLE_FNV1A 0x0b829ae7u
#define M11_AUDIO_MAX_SOUND_MS 300
#define M11_AUDIO_MAX_SAMPLES ((M11_AUDIO_SAMPLE_RATE * M11_AUDIO_MAX_SOUND_MS) / 1000)
#define M11_AUDIO_ORIGINAL_SOUND_COUNT 35
#define M11_AUDIO_SOURCE_MUSIC_GAME_WON 2

/* Translate the engine's PC34 event numbering to the original Atari bank.
 * Returns -1 for effects absent from the Atari edition. */
int M11_Audio_Dm1AtariSoundIndex(int pc34Index);

typedef struct {
    float* samples;
    int sampleCount;
    int capacity;
} M11_SoundBuffer;

typedef struct {
    int initialized;
    M11_AudioBackend backend;
    int masterVolume;
    int sfxVolume;
    int musicVolume;
    int uiVolume;
    int playedMarkerCount;
    int queuedSampleCount;
    M11_AudioMarker lastMarker;
    int lastSoundIndex;
    int lastMusicTrackId;
    int originalSnd3Available;
    int originalSnd3LoadedCount;
    int soundPackAvailable;
    int soundPackLoadedCount;
    int originalSongAvailable;
    char originalSongDatPath[512];
    int originalSongPartCount;
    int originalSongSequenceWordCount;
    int originalSongPlayablePartCount;
    int originalSongLoopTargetPart; /* Legacy terminal payload: sequence index. */
    int originalSongLoopStartSample;
    /* Optional launcher WAV override; authentic SONG.DAT remains fallback. */
    M11_SoundBuffer titleMusicOverride;
    int titleMusicOverrideActive;
    int titleMusicCursor;
    int titleMusicLoopActive;
    int titleMusicQueuedCount;
    int titleMusicPlayRequestCount;
    int titleMusicEnabled;
    /* Explicit GS transport: native stereo DOC voices, no mono SFX fallback. */
    void* iigsStream;
    void* iigsMixer;
    int hostResumeIigsStream;
    void* sdlStream;
    void* dm1AmigaStereoStream[2];
    unsigned char dm1AmigaStereoLeftVolume[2];
    unsigned char dm1AmigaStereoRightVolume[2];
    /* ANIM SO/SD cues have their own stream. Gameplay uses two Paula pairs. */
    void* csbAmigaEndaStereoStream;
    void* csbAmigaRuntimeStereoStream[2];
    unsigned char csbAmigaRuntimeLeftVolume[2];
    unsigned char csbAmigaRuntimeRightVolume[2];
    /* Independent native SONG.DAT transport; never contains SFX PCM. */
    void* musicStream;
    void* movieStream; /* DM2 Mac mixed film PCM, isolated from SFX. */
    void* cddaStream;
    uint8_t* cddaLoopPcm;
    size_t cddaLoopPcmSize;
    size_t cddaLoopCursor;
    uint64_t cddaLoopRefillCount;
    int   cddaPlaying;
    int   cddaPaused;
    /* Source device gain remains independent of the user's music volume. */
    int   cddaSourceVolume;
    int   hostPaused;
    int   hostResumeSdlStream;
    int   hostResumeDm1AmigaStereoStream[2];
    int   hostResumeCsbAmigaEndaStereoStream;
    int   hostResumeCsbAmigaRuntimeStereoStream[2];
    int   hostResumeMusicStream;
    int   hostResumeMovieStream;
    int   hostResumeCddaStream;
    M11_SoundBuffer sounds[M11_AUDIO_MARKER_COUNT];
    M11_SoundBuffer originalSounds[M11_AUDIO_ORIGINAL_SOUND_COUNT];
    M11_SoundBuffer titleMusic;
    M11_SoundBuffer dm1AtariSwshProgram;
    M11_SoundBuffer dm1Pc34SwshPcm;
    M11_SoundBuffer csbSwshPcm;
    M11_SoundBuffer csbAtariStPsg;
    M11_SoundBuffer csbPc34RuntimePcm;
    M11_SoundBuffer csbAmigaRuntimePcm;
    M11_SoundBuffer csbFmtownsRuntimePcm;
    M11_SoundBuffer csbFmtownsAnmPcm;
    M11_SoundBuffer dm2FmtownsTitlePcm;
    M11_SoundBuffer dm2MacSndPcm;
    M11_SoundBuffer dm2MacMoviePcm;
    int dm1AtariSwshProgramAccepted;
    int dm1AtariSwshRegisterWriteCount;
    int dm1AtariSwshWaitVblankCount;
    int dm1AtariSwshQueuedCount;
    int dm1Pc34SwshPcmAccepted;
    int dm1Pc34SwshPcmByteCount;
    int dm1Pc34SwshPcmSampleRateHz;
    unsigned int dm1Pc34SwshPcmHash;
    int dm1Pc34SwshPcmQueuedCount;
    int csbSwshSourceAccepted;
    int csbSwshSourceByteCount;
    int csbSwshSourcePeriod;
    unsigned int csbSwshSourceHash;
    int csbSwshQueuedCount;
    int csbAtariStSoundAccepted;
    int csbAtariStSoundQueuedCount;
    int csbAtariStSoundPeriod;
    int csbAtariStSoundSourceVolume;
    unsigned int csbAtariStSoundHash;
    int csbPc34RuntimeSoundAccepted;
    int csbPc34RuntimeSoundByteCount;
    int csbPc34RuntimeSoundTimerDivisor;
    int csbPc34RuntimeSoundSourceVolume;
    unsigned int csbPc34RuntimeSoundHash;
    int csbPc34RuntimeSoundQueuedCount;
    int csbAmigaRuntimeSoundAccepted;
    int csbAmigaRuntimeSoundByteCount;
    int csbAmigaRuntimeSoundPeriod;
    int csbAmigaRuntimeSoundSourceVolume;
    int csbAmigaRuntimeSoundMixerVolume;
    unsigned int csbAmigaRuntimeSoundHash;
    int csbAmigaRuntimeSoundQueuedCount;
    int csbAmigaEndaSoundAccepted;
    int csbAmigaEndaSoundByteCount;
    int csbAmigaEndaSoundLeftVolume;
    int csbAmigaEndaSoundRightVolume;
    int csbAmigaEndaSoundDevicePeriod;
    unsigned int csbAmigaEndaSoundHash;
    int csbAmigaEndaSoundQueuedCount;
    int csbFmtownsRuntimeSoundAccepted;
    int csbFmtownsRuntimeSoundByteCount;
    int csbFmtownsRuntimeSoundSourceVolume;
    int csbFmtownsRuntimeSoundMixerVolume;
    unsigned int csbFmtownsRuntimeSoundHash;
    int csbFmtownsRuntimeSoundQueuedCount;
    int csbFmtownsAnmSoundAccepted;
    int csbFmtownsAnmSoundByteCount;
    int csbFmtownsAnmSoundSampleRateHz;
    int csbFmtownsAnmSoundSourceVolume;
    unsigned int csbFmtownsAnmSoundHash;
    int csbFmtownsAnmSoundPlayCount;
    int csbFmtownsAnmSoundQueuedCount;
    int dm2FmtownsTitleSoundAccepted;
    int dm2FmtownsTitleSoundByteCount;
    unsigned int dm2FmtownsTitleSoundHash;
    int dm2FmtownsTitleSoundPlayCount;
    int dm2FmtownsTitleSoundQueuedCount;
    int dm2MacSndAccepted;
    int dm2MacSndByteCount;
    int dm2MacSndRateHz;
    int dm2MacSndResourceId;
    unsigned int dm2MacSndHash;
    int dm2MacSndPlayCount;
    int dm2MacSndQueuedCount;
} M11_AudioState;

int M11_Audio_EmitDm1AtariSound(M11_AudioState* state,
                               const char* graphicsPath, int pc34Index,
                               int sourceVolume);
int M11_Audio_EmitDm1AtariSoundResident(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index,
    int sourceVolume);
int M11_Audio_EmitDm1FmtownsSound(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index,
    int sourceVolume);
int M11_Audio_EmitDm1AmigaSound(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index);
int M11_Audio_EmitDm1AmigaSoundStereo(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index,
    unsigned char leftVolume, unsigned char rightVolume);
int M11_Audio_PlayDm1Amiga36Sound(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int soundIndex,
    unsigned char leftVolume, unsigned char rightVolume);

int M11_Audio_Init(M11_AudioState* state);
/* Like Init, requires an empty/shut-down state. Authenticates and owns the
 * native sources; device failure leaves the native core usable, without
 * procedural or another platform's audio. Caller serializes lifecycle calls. */
int M11_Audio_InitDm1Iigs(M11_AudioState* state,
    const unsigned char* program, size_t programSize,
    const unsigned char* graphics, size_t graphicsSize);
int M11_Audio_PlayDm1IigsSound(M11_AudioState* state, unsigned soundIndex,
    unsigned char left, unsigned char right, unsigned masterLevel);
struct DM1_V1_IigsDocSnapshot;
int M11_Audio_GetDm1IigsSnapshot(M11_AudioState* state,
    struct DM1_V1_IigsDocSnapshot* out);

/* Empty selects SDL's system default.  The name is matched against the live
 * SDL playback-device list at each game start, so disconnected devices fail
 * safely back to the system default instead of inventing an output. */
void M11_Audio_SetPreferredPlaybackDeviceName(const char* name);
void M11_Audio_Shutdown(M11_AudioState* state);
int M11_Audio_IsAvailable(const M11_AudioState* state);
int M11_Audio_SetVolumes(M11_AudioState* state,
                         int masterVolume,
                         int sfxVolume,
                         int musicVolume,
                         int uiVolume);
int M11_Audio_GetVolumes(const M11_AudioState* state,
                         int* outMaster,
                         int* outSfx,
                         int* outMusic,
                         int* outUi);
int M11_Audio_EmitMarker(M11_AudioState* state, M11_AudioMarker marker);
M11_AudioMarker M11_Audio_FallbackMarkerForSoundIndex(int soundIndex);
int M11_Audio_EmitSoundIndex(M11_AudioState* state,
                             int soundIndex,
                             M11_AudioMarker fallbackMarker);
/* Source-owned DM1 SND3 events never substitute a generated marker. Missing
 * or unplayable source material is silent and returns 0. */
int M11_Audio_EmitSourceSoundIndex(M11_AudioState* state, int soundIndex);
/* Admitted resident I34E bank; IBMIO F8120 Sound Blaster attenuation,
 * quantized before SDL resampling. Does not emulate other PC devices. */
int M11_Audio_PlayDm1Pc34SoundBlaster(M11_AudioState* state,
    const unsigned char* bank, size_t bankBytes, int soundIndex, int sourceVolume);
/* ANIM END F8302/F8120: immutable TD unsigned or SD signed PCM,
 * requested5000 -> PIT divisor238, source volume3. Rational host resampling
 * preserves that divisor instead of truncating to an integer source Hz.
 * These never use SND3, WAV overrides, CSB receipts or marker fallback. */
int M11_Audio_RenderDm1Pc34EndPcm(const unsigned char* source, size_t count,
    int signedPcm, unsigned divisor, unsigned volume,
    float* samples, size_t capacity, size_t* outCount);
int M11_Audio_PlayDm1Pc34EndPcm(M11_AudioState* state,
    const unsigned char* source, size_t count, int signedPcm,
    unsigned divisor, unsigned volume, int* outQueued);
void M11_Audio_StopDm1Pc34EndPcm(M11_AudioState* state);
/* Flush the host SFX stream and report when queued samples have played. */
int M11_Audio_SfxDrained(M11_AudioState* state);
/* Atari ST SWSH.C V0901005: emulate the immutable original PSG program. */
int M11_Audio_PlayDm1AtariSwshDosoundProgram(M11_AudioState* state,
                                             const unsigned char* program,
                                             int programBytes,
                                             unsigned int vblankMs);
/* DM1 PC34 SWSH.C passes the exact unsigned 8-bit I34E sample at 6000 Hz.
 * This transport accepts only that authenticated extracted sample. */
int M11_Audio_PlayDm1Pc34SwshPcm(M11_AudioState* state,
                                 const unsigned char* source,
                                 int sourceBytes,
                                 unsigned int sourceRateHz,
                                 unsigned int sourceHash);
/* CSB PC34 SWSHSND.C F0908 owns a raw signed 8-bit DMA sample.  This
 * accepts only the authenticated 9078-byte source buffer and never falls
 * back to a marker, SND3 effect, or generated waveform. */
int M11_Audio_PlayCsbSwshPcm(M11_AudioState* state,
                             const unsigned char* source,
                             int sourceBytes,
                             int sourcePeriod,
                             unsigned int sourceHash);
/* ANIM.C opcode 12 calls Atari ST F0060 with a SND1 packed amplitude stream.
 * The renderer consumes only that source stream and the original Timer-A
 * period; there is no marker or generated replacement on failure. */
int M11_Audio_PlayCsbAtariStPsg(M11_AudioState* state,
                                const unsigned char* source,
                                int sourceBytes,
                                int sourcePeriod,
                                unsigned int sourceHash);
int M11_Audio_PlayCsbAtariStPsgAtSourceVolume(
    M11_AudioState* state,
    const unsigned char* source,
    int sourceBytes,
    int sourcePeriod,
    unsigned int sourceHash,
    int sourceVolume);
/* ReDMCSB PC3.4 IO.C F0060 passes signed 8-bit GRAPHICS.DAT samples to the
 * IBMIO driver. The original driver uses a PIT timer divisor, so this helper
 * preserves the source bytes and divisor during host resampling. It rejects
 * invalid source material and has no marker/SND3/procedural fallback. */
int M11_Audio_PlayCsbPc34RuntimePcm(M11_AudioState* state,
                                    const unsigned char* source,
                                    int sourceBytes,
                                    int timerDivisor,
                                    unsigned int sourceHash);
/* PC3.4 SOUND.C has already resolved sourceVolume in its 1..3 distance
 * domain. The host applies it before the user SFX gain without altering the
 * authenticated PCM bytes or PIT cadence. */
int M11_Audio_PlayCsbPc34RuntimePcmAtSourceVolume(
    M11_AudioState* state,
    const unsigned char* source,
    int sourceBytes,
    int timerDivisor,
    unsigned int sourceHash,
    int sourceVolume);
/* ReDMCSB SOUND.C F0709 uses Amiga audio.device period 72800 / SOUND_DATA
 * period. The host preserves signed source bytes and that cadence, with no
 * PC PIT, SND3, marker, or procedural substitute. */
int M11_Audio_PlayCsbAmigaRuntimePcmAtSourceVolume(
    M11_AudioState* state,
    const unsigned char* source,
    int sourceBytes,
    int sourcePeriod,
    unsigned int sourceHash,
    int sourceVolume);
/* F0709 takes a Paula SOUND_VOLUME pair (0..64 per channel), rather than
 * SOUND.C F0064's 1..3 distance domain.  ENTRANCE.C uses the immutable
 * {64,64} G3077_s_EntranceSoundVolume on A31/A35; preserve that source
 * value in the receipt while using the same authenticated PCM transport. */
int M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaVolume(
    M11_AudioState* state,
    const unsigned char* source,
    int sourceBytes,
    int sourcePeriod,
    unsigned int sourceHash,
    int paulaVolume);
int M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
    const unsigned char* source, size_t sourceBytes, int sourcePeriod,
    unsigned char leftVolume, unsigned char rightVolume,
    float* interleavedStereo, size_t frameCapacity, size_t* outFrames);
int M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaStereoVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int sourcePeriod, unsigned int sourceHash,
    unsigned char leftVolume, unsigned char rightVolume);
/* ReDMCSB ANIM.C F1223 uses signed 8-bit SD samples, scales each raw SO
 * volume as (volume+1)>>2, and always submits device period 650. */
int M11_Audio_RenderCsbAmigaEndaPcm(
    const int8_t* source, size_t sourceBytes,
    unsigned char leftVolume, unsigned char rightVolume,
    float* interleavedStereo, size_t frameCapacity, size_t* outFrames);
int M11_Audio_PlayCsbAmigaEndaPcm(
    M11_AudioState* state, const int8_t* source, size_t sourceBytes,
    unsigned char leftVolume, unsigned char rightVolume,
    unsigned int sourceHash);
/* F0908/F0909 SWSH assigns G0744 directly to audio.device ioa_Period.
 * Unlike SOUND.C F0709, this source value is already a Paula device period. */
int M11_Audio_PlayAmigaDmaPcmAtPaulaVolume(
    M11_AudioState* state,
    const unsigned char* source,
    int sourceBytes,
    int devicePeriod,
    unsigned int sourceHash,
    int paulaVolume);
int M11_Audio_PlayAmigaDmaPalPcmAtPaulaVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int devicePeriod, unsigned int sourceHash, int paulaVolume);
/* F31 TOWNSIO.C F0709/F0060 plays signed GRAPHICS.DAT samples at 5500 Hz
 * with the distance volume already resolved by SOUND.C. */
int M11_Audio_PlayCsbFmtownsRuntimePcm(
    M11_AudioState* state,
    const int8_t* source,
    int sourceBytes,
    int sourceVolume,
    unsigned int sourceHash);
/* F31 ANIM.C F2275 SD/SO selects a BE-length-prefixed source record. The
 * caller passes only the source bytes selected by SO; F31 F0060 owns its
 * fixed 5500 Hz cadence and volume 100. No fallback sound is emitted. */
int M11_Audio_PlayCsbFmtownsAnmPcm(M11_AudioState* state,
                                   const int8_t* source,
                                   int sourceBytes,
                                   int sourceRateHz,
                                   int sourceVolume,
                                   unsigned int sourceHash);
/* HME-242 TWANIM TITLE's SD record owns exactly one signed 8-bit sample.
 * SKWIN 0759:0EF0 calls the native player with that buffer, argument 0xff
 * and 5,500 Hz for every SO record. This transport accepts only the retail
 * buffer fingerprint and rate; SO's unused payload bytes never become a
 * guessed stereo or volume interpretation. */
int M11_Audio_PlayDm2FmtownsTitlePcm(M11_AudioState* state,
                                     const int8_t* source,
                                     int sourceBytes,
                                     int sourceRateHz,
                                     unsigned int sourceHash);
/* Classic Macintosh Sound Manager format-1 `snd ` transport. The caller
 * passes the exact sampled bytes exposed by dm2_v1_mac_sound; only bounded
 * signed 8-bit resampling to the host stream is performed. */
int M11_Audio_PlayDm2MacSndPcm(M11_AudioState* state,
                               const int8_t* source,
                               int sourceBytes,
                               int sourceRateHz,
                               int resourceId,
                               unsigned int sourceHash);
/* Stop only Mac film PCM on cancel/replacement, retaining unrelated SFX. */
int M11_Audio_StopDm2MacMovie(M11_AudioState* state);
/* Flush finite conversion tail; no output device means no drain to await. */
int M11_Audio_Dm2MacMovieDrained(M11_AudioState* state);
int M11_Audio_PlayDm2MacMoviePcm(M11_AudioState* state,
                                 const int16_t* source,
                                 int sourceSamples,
                                 int sourceRateHz);
int M11_Audio_RequestSourceMusicTrack(M11_AudioState* state, int musicTrackId);
int M11_Audio_SetTitleMusicEnabled(M11_AudioState* state, int enabled);
int M11_Audio_TitleMusicEnabled(const M11_AudioState* state);
#define M11_AUDIO_TITLE_QUEUE_SAMPLES 22050
int M11_Audio_PlayTitleMusic(M11_AudioState* state);
/* Host-thread refill only; at most one second of source PCM is queued.
 * Host pause freezes both the queue and the next-source cursor. */
int M11_Audio_PumpTitleMusic(M11_AudioState* state);
int M11_Audio_OriginalSnd3Available(const M11_AudioState* state);
int M11_Audio_OriginalSongAvailable(const M11_AudioState* state);
int M11_Audio_SoundPackAvailable(const M11_AudioState* state);
int M11_Audio_ApplySoundPackDir(M11_AudioState* state, const char* directory);
/* Rebind DM1's source SND3 bank to the exact GRAPHICS.DAT path admitted by
 * the startup asset receipt. This avoids using an unrelated default file
 * when the launcher selected a different verified installation. */
int M11_Audio_BindOriginalSnd3Path(M11_AudioState* state,
                                   const char* graphicsDatPath);
/* Rebind DM1's PC34 SONG.DAT to the exact source path admitted alongside
 * GRAPHICS.DAT. A failed or incompatible replacement clears the earlier
 * default song, so a selected installation cannot inherit music from another
 * installation. */
int M11_Audio_BindOriginalSongPath(M11_AudioState* state,
                                   const char* songDatPath);
/* Load a bounded WAV selector-score override. Failure clears any older
 * override so the authentic SONG.DAT score remains active. NULL also clears. */
int M11_Audio_SetTitleMusicOverrideWav(M11_AudioState* state,
                                       const char* wavPath);

/* CDDA playback: accept Red Book 16-bit signed big-endian stereo 44100Hz
 * PCM and convert it for the dedicated little-endian SDL stream. Returns 1
 * on success, 0 if unavailable. */
int M11_Audio_ConvertRedBookPcmToS16Le(const uint8_t *source,
                                       uint8_t *destination,
                                       size_t byte_count);
/* Independent source-device gain (0–100), combined with user music volume. */
int M11_Audio_SetCddaSourceVolume(M11_AudioState* state, int volume);
int M11_Audio_PlayCdda(M11_AudioState* state,
                       const uint8_t *pcm_data, size_t pcm_size,
                       int loop);
/* Preserve the queued original CDDA stream across the FM Towns F0740/F0738
 * pause/continue boundary. These never create replacement PCM. */
/* Idempotent host suspension. Preserve queued samples and independently
 * paused streams. Returns 0 on invalid state or an SDL transition failure;
 * successful partial transitions remain tracked so a retry is safe. */
int M11_Audio_SetHostPaused(M11_AudioState* state, int paused);
int M11_Audio_PauseCdda(M11_AudioState* state);
int M11_Audio_ResumeCdda(M11_AudioState* state);
int M11_Audio_StopCdda(M11_AudioState* state);
/* 1 until a started track has been handed to the device to its end. */
int M11_Audio_CddaSounding(const M11_AudioState* state);

/* Nexus SAL SFX: mix any active Nexus voices into the SDL3 audio stream.
 * Call once per frame from the Nexus game loop.
 * nexus_audio is a Nexus_SoundEngine* (opaque here to avoid header deps). */
int M11_Audio_MixNexusSfx(M11_AudioState* state, void *nexus_audio);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_AUDIO_SDL_M11_H */
