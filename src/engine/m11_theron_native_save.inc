static void m11_theron_native_save(M11_TheronNativeOwner *o,bool closing)
{
    if (!o || !o->backup_ready || !o->backup) return;
    uint8_t committed[THERON_NATIVE_BRAM_BYTES];
    if (!theron_v1_native_frontend_committed_bram(o->session,committed,sizeof committed))
        return;
    uint64_t now=SDL_GetTicksNS();
    /* A later interrupted guest transaction must not displace a
     * complete image that is still waiting for the debounce. */
    if (memcmp(o->observed_backup,committed,THERON_NATIVE_BRAM_BYTES) &&
        theron_v1_native_bram_game_valid(committed)) {
        memcpy(o->observed_backup,committed,THERON_NATIVE_BRAM_BYTES);
        o->backup_changed_ns=now;
    }
    const uint8_t *ready=o->observed_backup;
    if (!memcmp(o->saved_backup,ready,THERON_NATIVE_BRAM_BYTES) ||
        (!closing && (now-o->backup_changed_ns<UINT64_C(1000000000) ||
         (o->backup_attempt_ns && now-o->backup_attempt_ns<UINT64_C(1000000000))))) return;
    o->backup_attempt_ns=now;
    uint8_t disk[THERON_NATIVE_BRAM_BYTES];
    bool exists=false;
    if (!theron_v1_native_bram_load(o->save_path,disk,&exists) ||
        exists!=o->backup_exists || (exists && memcmp(disk,o->saved_backup,sizeof disk)) ||
        !theron_v1_native_bram_store(o->save_path,ready)) {
        fprintf(stderr,"Theron: could not safely save backup RAM\n");
        return;
    }
    memcpy(o->saved_backup,ready,THERON_NATIVE_BRAM_BYTES);
    o->backup_exists=true;
}
