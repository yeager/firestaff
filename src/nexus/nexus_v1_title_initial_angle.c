#include "nexus_v1_title_initial_angle.h"
#include "nexus_v1_title_scene_initial.h"
#include <stdlib.h>
#include <string.h>

static uint16_t angle_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t angle_long(const uint8_t *p)
{
    return ((uint32_t)angle_word(p) << 16) | angle_word(p + 2);
}

static int angle_dm_verified(const uint8_t *dm, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dm || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x8d82bb551f4c5b67);
}

int nexus_v1_title_outer_loader_copy(const uint8_t *dm, size_t dm_size,
    uint8_t *low_ram, size_t low_size, uint32_t mode)
{
    uint32_t length;
    uintptr_t source = (uintptr_t)dm, dest = (uintptr_t)low_ram;
    if (!low_ram || low_size != 0x100000u || !angle_dm_verified(dm, dm_size) ||
        (source <= dest ? dest - source < dm_size : source - dest < low_size) ||
        angle_long(dm + 0xf460) != 0x00204000u ||
        angle_long(dm + 0xf464) != 0x0020c000u ||
        angle_long(dm + 0xf468) != 0x06041f6cu) return 0;
    if (mode != 2) return 1;
    /* 0601F406..0601F416 passes the source length plus its header to
     * 06041F6C. The addition wraps as a 32-bit SH-2 longword. */
    length = angle_long(low_ram + 0x4000) + UINT32_C(4);
    if (length > low_size - 0x4000u || length > low_size - 0xc000u) return 0;
    memmove(low_ram + 0xc000, low_ram + 0x4000, length);
    return 1;
}

static int angle_separate(const void *a, size_t an, const void *b, size_t bn)
{
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return a && b && (x <= y ? y - x >= an : x - y >= bn);
}

static int angle_load_low_program(const uint8_t *source, size_t source_size,
    size_t expected_size, uint64_t expected_hash, uint8_t *low_ram, size_t low_size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (source_size != expected_size || low_size != 0x100000u ||
        !angle_separate(source, source_size, low_ram, low_size)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != expected_hash) return 0;
    /* Preserve the header and do not import captured runtime writes. */
    memcpy(low_ram + 0x10, source, source_size);
    return 1;
}

int nexus_v1_title_low_load_slev00(const uint8_t *slev, size_t slev_size,
    uint8_t *low_ram, size_t low_size)
{
    return angle_load_low_program(slev, slev_size, 2388u,
        UINT64_C(0x76a9996ed7caf260), low_ram, low_size);
}

int nexus_v1_title_low_load_swtchr(const uint8_t *source, size_t source_size,
    uint8_t *low_ram, size_t low_size)
{
    return angle_load_low_program(source, source_size, 38640u,
        UINT64_C(0xdb4e26f74a83c107), low_ram, low_size);
}

static void angle_put_long(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

int nexus_v1_title_swtchr_entry(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, uint8_t device_byte, Nexus_V1_SwtchrInvoke invoke,
    void *context, Nexus_V1_SwtchrCall *next)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *stage;
    uint32_t result = 0;
    Nexus_V1_SwtchrCall call = { 0x00203504u, 1, 0x002005c0u, 0x002012c8u };
    if (!invoke || !next || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107) ||
        memcmp(low_ram + 0x10, source, source_size) != 0) return 0;
    stage = malloc(low_size);
    if (!stage) return 0;
    memcpy(stage, low_ram, low_size);
    /* 00200196 reads the signed device byte at 22020004. */
    angle_put_long(stage + 0x9620,
        device_byte >= 65 && device_byte <= 90 ? 0x22020000u : 0u);
    angle_put_long(stage + 0x12c8, 1);
    angle_put_long(stage + 0x12d0, 0x002012d4u);
    angle_put_long(stage + 0x12cc, 0x100u);
    if (!invoke(context, &call, stage, &result)) goto fail;
    if (result == 0 || result >= UINT32_C(0x80000000)) {
        call = (Nexus_V1_SwtchrCall){ angle_long(high_ram + 0x26c), 0, 0, 0 };
        if (!call.target || !invoke(context, &call, stage, &result)) goto fail;
    }
    /* The mode header store at 00200040 follows the descriptor call. */
    *next = (Nexus_V1_SwtchrCall){ 0x00200064u,
        mode ? 0x002005b0u : 0x002005b8u, 0x06010000u, 0 };
    memcpy(low_ram, stage, low_size);
    free(stage);
    return 1;
fail:
    free(stage);
    return 0;
}

int nexus_v1_title_swtchr_resume(uint32_t mode, uint32_t descriptor,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrInvoke invoke, void *context, Nexus_V1_SwtchrCall *next)
{
    uint8_t *stage;
    uint32_t value, ignored = 0;
    if (!invoke || !next || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(high_ram, high_size, low_ram, low_size) || (descriptor & 3))
        return 0;
    if (!((descriptor >= 0x00200000u && descriptor <= 0x002ffffcu) ||
          (descriptor >= 0x06000000u && descriptor <= 0x060ffffcu))) return 0;
    stage = malloc(low_size);
    if (!stage) return 0;
    memcpy(stage, low_ram, low_size);
    if (mode) angle_put_long(stage, mode - 1);
    value = descriptor < 0x00300000u ?
        angle_long(stage + descriptor - 0x00200000u) :
        angle_long(high_ram + descriptor - 0x06000000u);
    if (value) {
        Nexus_V1_SwtchrCall error = { angle_long(high_ram + 0x26c), 0, 0, 0 };
        if (!error.target || !invoke(context, &error, stage, &ignored)) {
            free(stage);
            return 0;
        }
    }
    *next = (Nexus_V1_SwtchrCall){ 0x06010000u, value ? 0u : descriptor, 0, 0 };
    memcpy(low_ram, stage, low_size);
    free(stage);
    return 1;
}

int nexus_v1_title_swtchr_irq_check(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint16_t status_word, Nexus_V1_SwtchrInvoke invoke, void *context,
    uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t value = status_word;
    if (!result || !invoke || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107) ||
        memcmp(low_ram + 0x1e6, source + 0x1d6, 0x18) ||
        memcmp(low_ram + 0x32ea, source + 0x32da, 8)) return 0;
    if (status_word & 0x20u) {
        uint8_t *stage = malloc(low_size);
        Nexus_V1_SwtchrCall call = { angle_long(high_ram + 0x26c), 0, 0, 0 };
        if (!stage || !call.target) {
            free(stage);
            return 0;
        }
        memcpy(stage, low_ram, low_size);
        if (!invoke(context, &call, stage, &value)) {
            free(stage);
            return 0;
        }
        memcpy(low_ram, stage, low_size);
        free(stage);
    }
    *result = value;
    return 1;
}

int nexus_v1_title_swtchr_descriptor_begin(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t descriptor, uint32_t owner, uint16_t status_word,
    Nexus_V1_SwtchrInvoke invoke, void *context, Nexus_V1_SwtchrCall *next)
{
    uint8_t *stage;
    uint32_t ignored;
    if (!next || !source || source_size != 38640u || low_size != 0x100000u ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        memcmp(low_ram + 0x64, source + 0x54, 0x18)) return 0;
    stage = malloc(low_size);
    if (!stage) return 0;
    memcpy(stage, low_ram, low_size);
    if (!nexus_v1_title_swtchr_irq_check(source, source_size, high_ram, high_size,
            stage, low_size, status_word, invoke, context, &ignored)) {
        free(stage);
        return 0;
    }
    /* 0020007A..0020008A initializes the descriptor owner and status. */
    angle_put_long(stage + 0x32dc, 0);
    angle_put_long(stage + 0x32d8, owner);
    angle_put_long(stage + 0x32d4, 0);
    memcpy(low_ram, stage, low_size);
    free(stage);
    *next = (Nexus_V1_SwtchrCall){ 0x002036bcu, descriptor, 0, 0 };
    return 1;
}

static int angle_mapped_long(const uint8_t *high, const uint8_t *low,
    uint32_t address, uint32_t *value)
{
    if (address & 3) return 0;
    if (address >= 0x00200000u && address <= 0x002ffffcu)
        *value = angle_long(low + address - 0x00200000u);
    else if (address >= 0x06000000u && address <= 0x060ffffcu)
        *value = angle_long(high + address - 0x06000000u);
    else return 0;
    return 1;
}

int nexus_v1_title_swtchr_descriptor_resolve(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrCall *next)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t table, entry, type, callback, context;
    if (!next || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x36bc, source + 0x36ac, 0x20)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    table = angle_long(low_ram + 0x961c);
    if (table > UINT32_MAX - 0xa0u) return 0;
    entry = table + 0x98u;
    if (!angle_mapped_long(high_ram, low_ram, entry + 8, &callback) ||
        !angle_mapped_long(high_ram, low_ram, entry, &type)) return 0;
    if (!callback || type != 1) {
        *next = (Nexus_V1_SwtchrCall){ 0x00204660u, UINT32_C(0xfffffff8), 0, 0 };
        return 1;
    }
    if (!angle_mapped_long(high_ram, low_ram, entry + 4, &context)) return 0;
    *next = (Nexus_V1_SwtchrCall){ 0x00205076u, callback, argument, context };
    return 1;
}

int nexus_v1_title_swtchr_descriptor_resume(const uint8_t *source, size_t source_size,
    uint32_t service_result, Nexus_V1_SwtchrCall *next)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!next || !source || source_size != 38640u) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    *next = (Nexus_V1_SwtchrCall){ 0x00204660u,
        service_result >= UINT32_C(0x80000000) ? UINT32_C(0xfffffff7) : 0u, 0, 0 };
    return 1;
}

static int angle_mapped_put(uint8_t *high, uint8_t *low, uint32_t address, uint32_t value)
{
    if (address & 3) return 0;
    if (address >= 0x00200000u && address <= 0x002ffffcu)
        angle_put_long(low + address - 0x00200000u, value);
    else if (address >= 0x06000000u && address <= 0x060ffffcu)
        angle_put_long(high + address - 0x06000000u, value);
    else return 0;
    return 1;
}

int nexus_v1_title_swtchr_status(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t requested, Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t status = requested, state, table, callback, argument, ignored = 0;
    uint8_t *high, *low;
    Nexus_V1_SwtchrCall call;
    if (!result || !invoke || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x4660, source + 0x4650, 0x30)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    state = angle_long(low + 0x963c);
    if (state == UINT32_C(0xfffffff0)) status = UINT32_C(0xffffffe7);
    else if (state == UINT32_C(0xfffffff2)) status = UINT32_C(0xfffffffe);
    else if (state == UINT32_C(0xfffffff3)) status = UINT32_C(0xffffffe9);
    table = angle_long(low + 0x961c);
    if (table > UINT32_MAX - 0xc0u || !angle_mapped_put(high, low, table + 0xc0u, status))
        goto fail;
    if (status) {
        if (!angle_mapped_long(high, low, table + 0xb8u, &callback)) goto fail;
        if (callback) {
            if (!angle_mapped_long(high, low, table + 0xbcu, &argument)) goto fail;
            call = (Nexus_V1_SwtchrCall){ callback, argument, status, 0 };
            if (!invoke(context, &call, low, &ignored)) goto fail;
        }
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = status;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_descriptor_finish(uint32_t service_result,
    uint32_t status_result, Nexus_V1_SwtchrCall *next)
{
    uint32_t value;
    if (!next) return 0;
    /* 0020370A tail-calls on service failure. On success 0020371A
     * returns a negative status or restores the service result. */
    value = service_result >= UINT32_C(0x80000000) ||
        status_result >= UINT32_C(0x80000000) ? status_result : service_result;
    *next = (Nexus_V1_SwtchrCall){ 0x0020385au, value, 0, 0 };
    return 1;
}

int nexus_v1_title_swtchr_record_prepare(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrCall *next)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t base, entry, callback, limit, count, record, occupied, type, i = 0;
    Nexus_V1_SwtchrCall call = { 0x00204660u, UINT32_C(0xfffffff6), 0, 0 };
    if (!next || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x385a, source + 0x384a, 0x90)) return 0;
    for (size_t n = 0; n < source_size; ++n) {
        hash ^= source[n];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    base = angle_long(low_ram + 0x961c);
    if (base > UINT32_MAX - 0xc60u ||
        !angle_mapped_long(high_ram, low_ram, base + 0xa0u, &callback)) return 0;
    if (callback) {
        if (!angle_mapped_long(high_ram, low_ram, base + 0xa4u, &limit)) return 0;
        if (argument >= UINT32_C(0x80000000) ||
            (argument ^ UINT32_C(0x80000000)) >= (limit ^ UINT32_C(0x80000000))) {
            *next = call;
            return 1;
        }
    }
    if (!angle_mapped_long(high_ram, low_ram, base, &count)) return 0;
    record = base + 0xc60u;
    while ((i ^ UINT32_C(0x80000000)) < (count ^ UINT32_C(0x80000000))) {
        if (!angle_mapped_long(high_ram, low_ram, record, &occupied)) return 0;
        if (!occupied) break;
        ++i;
        if (record > UINT32_MAX - 0xa8u) return 0;
        record += 0xa8u;
    }
    if (i == count) {
        call.r4 = UINT32_C(0xffffffed);
        *next = call;
        return 1;
    }
    /* A free record is claimed before the offset helper is called. */
    entry = base + 0x98u;
    if (!angle_mapped_long(high_ram, low_ram, entry + 8, &callback) ||
        !angle_mapped_long(high_ram, low_ram, entry, &type) ||
        !angle_mapped_put(high_ram, low_ram, record, 1)) return 0;
    call = (Nexus_V1_SwtchrCall){ 0x00204774u, record,
        callback ? callback + argument * (type ? 24u : 12u) : 0u, argument };
    *next = call;
    return 1;
}

static int angle_record_valid(uint32_t address)
{
    return !(address & 3) && ((address >= 0x00200000u && address <= 0x002fffc4u) ||
        (address >= 0x06000000u && address <= 0x060fffc4u));
}

int nexus_v1_title_swtchr_record_init(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t record, uint32_t offset, uint32_t argument, Nexus_V1_SwtchrCall *next)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    static const unsigned offsets[] = { 0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 52, 56 };
    static const uint32_t values[] = { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 3 };
    _Static_assert(sizeof(offsets) / sizeof(offsets[0]) ==
        sizeof(values) / sizeof(values[0]), "Record field counts must match");
    if (!next || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_record_valid(record) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x58ec, source + 0x58dc, 0xa2)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i)
        if (!angle_mapped_put(high_ram, low_ram, record + offsets[i], values[i])) return 0;
    *next = (Nexus_V1_SwtchrCall){ 0x0020621au, record + 12u, offset, argument };
    return 1;
}

int nexus_v1_title_swtchr_record_finish(uint8_t *high_ram, size_t high_size,
    uint8_t *low_ram, size_t low_size, uint32_t record, uint32_t service_result,
    uint32_t *result)
{
    if (!result || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_record_valid(record) || !angle_separate(high_ram, high_size, low_ram, low_size))
        return 0;
    if (service_result) {
        if (!angle_mapped_put(high_ram, low_ram, record + 4, 0) ||
            !angle_mapped_put(high_ram, low_ram, record + 8, 0)) return 0;
    }
    *result = service_result ? record : 0;
    return 1;
}

int nexus_v1_title_swtchr_record_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrRamInvoke invoke, void *context,
    Nexus_V1_SwtchrCall *next, uint32_t *record_result)
{
    uint8_t *high, *low;
    Nexus_V1_SwtchrCall call;
    uint32_t record = 0, service_result = 0;
    if (!invoke || !next || !record_result || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!nexus_v1_title_swtchr_record_prepare(source, source_size, high, high_size,
            low, low_size, argument, &call)) goto fail;
    if (call.target == 0x00204774u) {
        uint32_t address = call.r4;
        if (!nexus_v1_title_swtchr_record_init(source, source_size, high, high_size,
                low, low_size, address, call.r5, call.r6, &call) ||
            !invoke(context, &call, high, low, &service_result) ||
            !nexus_v1_title_swtchr_record_finish(high, high_size, low, low_size,
                address, service_result, &record)) goto fail;
        call = (Nexus_V1_SwtchrCall){ 0x00204660u, record ? 0u : UINT32_C(0xfffffff6), 0, 0 };
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *next = call;
    *record_result = record;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

static uint8_t *angle_mapped_bytes(uint8_t *high, uint8_t *low, uint32_t address, size_t size)
{
    if (size > 0x100000u) return NULL;
    if (address >= 0x00200000u && address - 0x00200000u <= 0x100000u - size)
        return low + address - 0x00200000u;
    if (address >= 0x06000000u && address - 0x06000000u <= 0x100000u - size)
        return high + address - 0x06000000u;
    return NULL;
}

int nexus_v1_title_swtchr_service_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t destination, uint32_t descriptor, uint32_t id,
    Nexus_V1_SwtchrRamInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *dest, *src;
    uint32_t response = 0, base, format, pages, remaining;
    Nexus_V1_SwtchrCall call;
    if (!invoke || !result || !descriptor || (descriptor & 3) ||
        source_size != 38640u || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_record_valid(destination) || (destination & 3) ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x621a, source + 0x620a, 0xe0)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    dest = angle_mapped_bytes(high, low, destination, 96);
    if (!dest) goto fail;
    src = angle_mapped_bytes(high, low, descriptor, 12);
    if (!src) goto fail;
    base = angle_long(src + 4);
    if (src[11] & 0x80) {
        uint32_t dividend = base + 0x7ffu;
        int64_t signed_dividend = dividend < UINT32_C(0x80000000) ?
            (int64_t)dividend : (int64_t)dividend - INT64_C(0x100000000);
        base = (uint32_t)(signed_dividend / 2048) * 2048u;
    }
    angle_put_long(dest, id);
    /* The source may alias the destination, so preserve the source order. */
    angle_put_long(dest + 4, angle_long(src));
    angle_put_long(dest + 8, base);
    for (unsigned i = 0; i < 4; ++i) dest[12 + i] = src[8 + i];
    {
        unsigned flags = src[11];
        format = (flags & 0x40) ? 0x930u :
            (flags & 0x10) ? ((flags & 8) ? 0u : 0x914u) : 0x800u;
    }
    angle_put_long(dest + 16, format);
    pages = (base + 0x7ffu) >> 11;
    angle_put_long(dest + 20, pages);
    remaining = 0;
    if (format) {
        uint32_t dividend = base + 0x7ffu;
        int64_t signed_dividend = dividend < UINT32_C(0x80000000) ?
            (int64_t)dividend : (int64_t)dividend - INT64_C(0x100000000);
        int64_t quotient = signed_dividend / 2048;
        remaining = (uint32_t)((2048 - quotient) / 2048);
    }
    angle_put_long(dest + 24, remaining);
    call = (Nexus_V1_SwtchrCall){ 0x002069e0u, destination, 0, 0 };
    if (!invoke(context, &call, high, low, &response)) goto fail;
    if (response) {
        for (unsigned i = 76; i <= 88; i += 4) angle_put_long(dest + i, 0);
        angle_put_long(dest + 92, UINT32_C(0x7fffffff));
        response = 1;
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = response;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

typedef struct {
    const uint8_t *source;
    size_t size;
    Nexus_V1_SwtchrRamInvoke invoke;
    void *context;
} AngleSwtchrServiceBridge;

static int angle_swtchr_service_bridge(void *context, const Nexus_V1_SwtchrCall *call,
    uint8_t *high, uint8_t *low, uint32_t *result)
{
    AngleSwtchrServiceBridge *bridge = context;
    if (!bridge || call->target != 0x0020621au) return 0;
    return nexus_v1_title_swtchr_service_execute(bridge->source, bridge->size,
        high, 0x100000u, low, 0x100000u, call->r4, call->r5, call->r6,
        bridge->invoke, bridge->context, result);
}

int nexus_v1_title_swtchr_record_execute_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrRamInvoke invoke, void *context,
    Nexus_V1_SwtchrCall *next, uint32_t *record_result)
{
    AngleSwtchrServiceBridge bridge = { source, source_size, invoke, context };
    if (!invoke) return 0;
    return nexus_v1_title_swtchr_record_execute(source, source_size, high_ram, high_size,
        low_ram, low_size, argument, angle_swtchr_service_bridge, &bridge, next, record_result);
}

int nexus_v1_title_swtchr_object_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t destination, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *dest, *pool;
    uint8_t packet[6] = { 0 };
    uint32_t pool_address, response = 0;
    unsigned first, second;
    Nexus_V1_SwtchrCall call;
    if (!invoke || !result || (destination & 3) || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x69e0, source + 0x69d0, 0xdc)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    dest = angle_mapped_bytes(high, low, destination, 96);
    if (!dest) goto fail;
    angle_put_long(dest + 28, 0);
    angle_put_long(dest + 52, 1);
    packet[0] = dest[14];
    memcpy(dest + 44, packet, sizeof(packet));
    angle_put_long(dest + 56, UINT32_MAX);
    for (unsigned i = 60; i <= 72; i += 4) angle_put_long(dest + i, 0);
    pool_address = angle_long(low + 0x9640);
    pool = angle_mapped_bytes(high, low, pool_address, 48);
    if (!pool) goto fail;
    for (first = 0; first < 24 && pool[first]; ++first) {}
    if (first == 24) goto done;
    pool[first] = 1;
    angle_put_long(dest + 32, first);
    for (second = 0; second < 24 && pool[24 + second]; ++second) {}
    if (second == 24) {
        call = (Nexus_V1_SwtchrCall){ 0x0020720au, first, 0, 0 };
        if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
        response = 0;
        goto done;
    }
    pool[24 + second] = 1;
    angle_put_long(dest + 40, second);
    /* R6 points to the six bytes saved on the source stack. */
    call = (Nexus_V1_SwtchrCall){ 0x00207320u, first, 1, 0 };
    if (!invoke(context, &call, packet, high, low, &response)) goto fail;
    if (response) { response = 0; goto done; }
    call = (Nexus_V1_SwtchrCall){ 0x00207866u, second, first, 255 };
    if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    if (response) { response = 0; goto done; }
    call = (Nexus_V1_SwtchrCall){ 0x00207c06u, 0, 0, 0 };
    if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    if (response) { response = 0; goto done; }
    call = (Nexus_V1_SwtchrCall){ 0x00206bccu, destination + 28, 0, 0 };
    if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    response = response == 0;
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = response;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

typedef struct {
    Nexus_V1_SwtchrObjectInvoke invoke;
    void *context;
    const uint8_t *source;
    size_t source_size;
    uint8_t *high;
    int native_open;
    uint32_t probe_word;
    unsigned probe_budget;
} AngleSwtchrStartBridge;

static int angle_swtchr_start_low(void *context, const Nexus_V1_SwtchrCall *call,
    uint8_t *low, uint32_t *result)
{
    AngleSwtchrStartBridge *bridge = context;
    if (bridge->native_open && bridge->probe_budget && call->target == 0x00203504u)
        return nexus_v1_title_swtchr_open_with_probe(bridge->source, bridge->source_size,
            bridge->high, 0x100000u, low, 0x100000u, call->r4, call->r5, call->r6,
            bridge->probe_word, bridge->probe_budget, bridge->invoke, bridge->context, result);
    if (bridge->native_open && call->target == 0x00203504u)
        return nexus_v1_title_swtchr_open_native(bridge->source, bridge->source_size,
            bridge->high, 0x100000u, low, 0x100000u, call->r4, call->r5, call->r6,
            bridge->invoke, bridge->context, result);
    return bridge->invoke(bridge->context, call, NULL, NULL, low, result);
}

static int angle_swtchr_start_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, uint8_t device_byte, uint16_t status_word, uint16_t status_after_descriptor,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next, int native_open,
    uint32_t probe_word, unsigned probe_budget)
{
    uint8_t *high, *low;
    uint32_t service = 0, status = 0, record = 0;
    Nexus_V1_SwtchrCall call, resolved;
    AngleSwtchrStartBridge bridge;
    if (!invoke || !next || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(next, sizeof(*next), source, source_size) ||
        !angle_separate(next, sizeof(*next), high_ram, high_size) ||
        !angle_separate(next, sizeof(*next), low_ram, low_size)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    bridge = (AngleSwtchrStartBridge){ invoke, context, source, source_size, high, native_open,
        probe_word, probe_budget };
    if (!nexus_v1_title_swtchr_entry(source, source_size, high, high_size, low, low_size,
            mode, device_byte, angle_swtchr_start_low, &bridge, &call) ||
        call.target != 0x00200064u ||
        !nexus_v1_title_swtchr_descriptor_begin(source, source_size, high, high_size,
            low, low_size, call.r4, call.r5, status_word,
            angle_swtchr_start_low, &bridge, &resolved) ||
        resolved.target != 0x002036bcu ||
        !nexus_v1_title_swtchr_descriptor_resolve(source, source_size, high, high_size,
            low, low_size, resolved.r4, &call)) goto fail;
    if (call.target == 0x00205076u) {
        if (!invoke(context, &call, NULL, high, low, &service) ||
            !nexus_v1_title_swtchr_descriptor_resume(source, source_size, service, &call))
            goto fail;
    } else if (call.target == 0x00204660u) {
        service = call.r4;
    } else goto fail;
    if (call.target != 0x00204660u ||
        !nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            call.r4, angle_swtchr_start_low, &bridge, &status) ||
        !nexus_v1_title_swtchr_descriptor_finish(service, status, &call) ||
        call.target != 0x0020385au) goto fail;
    if (!nexus_v1_title_swtchr_irq_check(source, source_size, high, high_size, low,
            low_size, status_after_descriptor, angle_swtchr_start_low, &bridge, &status)) goto fail;
    if (status) {
        /* 002000A2 stores the failure before returning to the entry routine. */
        angle_put_long(low + 0x32d4, UINT32_C(0xfffffffe));
        if (!nexus_v1_title_swtchr_resume(mode, 0x002032d4u, high, high_size, low,
                low_size, angle_swtchr_start_low, &bridge, &resolved)) goto fail;
        goto publish;
    }
    if (!nexus_v1_title_swtchr_record_execute_objects(source, source_size, high, high_size,
            low, low_size, call.r4, invoke, context, &call, &record) ||
        call.target != 0x00204660u ||
        !nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            call.r4, angle_swtchr_start_low, &bridge, &status)) goto fail;
    /* 0020009C replaces R14 with the interrupt result, which is zero
     * here. The record returned by 0020385A is discarded. */
    if (!nexus_v1_title_swtchr_null_initialize(source, source_size, high, high_size,
            low, low_size, angle_swtchr_start_low, &bridge, &status)) goto fail;
    /* 002000BA checks the interrupt again. Its input register is unused. */
    resolved = (Nexus_V1_SwtchrCall){ 0x002001e6u, 0, 0, 0 };
publish:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *next = resolved;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_start_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, uint8_t device_byte, uint16_t status_word, uint16_t status_after_descriptor,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next)
{
    return angle_swtchr_start_execute(source, source_size, high_ram, high_size, low_ram, low_size,
        mode, device_byte, status_word, status_after_descriptor, invoke, context, next, 0, 0, 0);
}

int nexus_v1_title_swtchr_null_initialize(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result)
{
    uint8_t *high, *low;
    uint32_t ignored, value;
    if (!result || !invoke || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x3aa6, source + 0x3a96, 0x20)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    /* 00203AB6 reports -11, then 00203AF2 clears the status. */
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            UINT32_C(0xfffffff5), invoke, context, &ignored) ||
        !nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            0, invoke, context, &value)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_start_finish(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint16_t status_word, Nexus_V1_SwtchrInvoke invoke,
    void *context, uint32_t *return_address)
{
    uint8_t *high, *low, staged_frame[8];
    uint32_t count, index, value, irq;
    if (!invoke || !return_address || high_size != 0x100000u || low_size != 0x100000u ||
        source_size != 38640u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(frame, 8, high_ram, high_size) ||
        !angle_separate(frame, 8, low_ram, low_size) ||
        !angle_separate(frame, 8, source, source_size) ||
        !angle_separate(return_address, sizeof(*return_address), frame, 8) ||
        !angle_separate(return_address, sizeof(*return_address), high_ram, high_size) ||
        !angle_separate(return_address, sizeof(*return_address), low_ram, low_size) ||
        !angle_separate(return_address, sizeof(*return_address), source, source_size) ||
        memcmp(low_ram + 0xbe, source + 0xae, 0x24)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    memcpy(staged_frame, frame, 8);
    count = angle_long(staged_frame);
    index = angle_long(staged_frame + 4) - 1u;
    if (index) {
        index <<= 10;
        /* 00203C34 with a null record tail-calls the status service. */
        if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low,
                low_size, UINT32_C(0xfffffff5), invoke, context, &value)) goto fail;
        if (value != index) goto error;
        angle_put_long(low + 0x32dc, index + UINT32_C(0x06010000));
    }
    if (count) {
        if (!nexus_v1_title_swtchr_irq_check(source, source_size, high, high_size, low,
                low_size, status_word, invoke, context, &irq) ||
            !nexus_v1_title_swtchr_status(source, source_size, high, high_size, low,
                low_size, UINT32_C(0xfffffff5), invoke, context, &value)) goto fail;
        if ((value ^ UINT32_C(0x80000000)) < (count ^ UINT32_C(0x80000000))) goto error;
        /* Bound the source and destination bus spans before the byte loop. */
        if (count > low_size - 0x2ad4u || count > high_size - 0x10000u) goto fail;
        angle_put_long(low + 0x32dc, angle_long(low + 0x32dc) + count);
        memcpy(high + 0x10000, low + 0x2ad4, count);
        angle_put_long(staged_frame, UINT32_MAX);
    }
    goto finish;
error:
    if (!nexus_v1_title_swtchr_irq_check(source, source_size, high, high_size, low,
            low_size, status_word, invoke, context, &irq)) goto fail;
    angle_put_long(low + 0x32d4, UINT32_C(0xfffffffd));
finish:
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low,
            low_size, 0, invoke, context, &value)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    memcpy(frame, staged_frame, 8);
    *return_address = 0x002032d4u;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

static int angle_swtchr_start_boot(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next, int native_open,
    uint32_t probe_word, unsigned probe_budget)
{
    uint8_t *high, *low, staged_frame[8];
    uint32_t address, irq;
    Nexus_V1_SwtchrCall call;
    AngleSwtchrStartBridge bridge = { .invoke = invoke, .context = context };
    if (!invoke || !next || !status || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(frame, 8, high_ram, high_size) || !angle_separate(frame, 8, low_ram, low_size) ||
        !angle_separate(frame, 8, source, source_size) ||
        !angle_separate(status, 4 * sizeof(*status), high_ram, high_size) ||
        !angle_separate(status, 4 * sizeof(*status), low_ram, low_size) ||
        !angle_separate(status, 4 * sizeof(*status), frame, 8) ||
        !angle_separate(next, sizeof(*next), frame, 8) ||
        !angle_separate(next, sizeof(*next), status, 4 * sizeof(*status)) ||
        !angle_separate(next, sizeof(*next), source, source_size) ||
        !angle_separate(next, sizeof(*next), high_ram, high_size) ||
        !angle_separate(next, sizeof(*next), low_ram, low_size)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    memcpy(staged_frame, frame, 8);
    if (!angle_swtchr_start_execute(source, source_size, high, high_size, low,
            low_size, mode, device_byte, status[0], status[1], invoke, context, &call,
            native_open, probe_word, probe_budget)) goto fail;
    if (call.target == 0x002001e6u) {
        if (!nexus_v1_title_swtchr_irq_check(source, source_size, high, high_size, low,
                low_size, status[2], angle_swtchr_start_low, &bridge, &irq) ||
            !nexus_v1_title_swtchr_start_finish(source, source_size, high, high_size, low,
                low_size, staged_frame, status[3], angle_swtchr_start_low, &bridge, &address) ||
            !nexus_v1_title_swtchr_resume(mode, address, high, high_size, low, low_size,
                angle_swtchr_start_low, &bridge, &call)) goto fail;
    } else if (call.target != 0x06010000u) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    memcpy(frame, staged_frame, 8);
    *next = call;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_start_boot(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next)
{
    return angle_swtchr_start_boot(source, source_size, high_ram, high_size, low_ram, low_size,
        frame, mode, device_byte, status, invoke, context, next, 0, 0, 0);
}

int nexus_v1_title_swtchr_start_boot_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next)
{
    return angle_swtchr_start_boot(source, source_size, high_ram, high_size, low_ram, low_size,
        frame, mode, device_byte, status, invoke, context, next, 1, 0, 0);
}

int nexus_v1_title_swtchr_start_boot_with_probe(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    uint32_t probe_stack_word, unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, Nexus_V1_SwtchrCall *next)
{
    if (!call_budget) return 0;
    return angle_swtchr_start_boot(source, source_size, high_ram, high_size, low_ram, low_size,
        frame, mode, device_byte, status, invoke, context, next, 1, probe_stack_word, call_budget);
}

int nexus_v1_title_swtchr_work_initialize(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size, uint32_t count)
{
    static const uint32_t zero_offsets[] = { 0x94, 0xb4, 0xa8, 0xb0, 0xac, 0xb8, 0xc4 };
    static const uint32_t callbacks[] = { 0x002063a2, 0x00206508, 0x002065fe, 0x002065f2 };
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low;
    uint32_t base, ignored, records = count < UINT32_C(0x80000000) ? count : 0;
    if (source_size != 38640u || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x4480, source + 0x4470, 0xbc)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    base = angle_long(low_ram + 0x961c);
    if (base > UINT32_MAX - 0xc60u || records > (0x100000u - 0xc60u) / 0xa8u ||
        !angle_mapped_long(high_ram, low_ram, base, &ignored)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!angle_mapped_put(high, low, base, count)) goto fail;
    /* 00204480 installs the four source callbacks. */
    for (unsigned i = 0; i < 4; ++i)
        if (!angle_mapped_put(high, low, base + 4u + i * 4u, callbacks[i])) goto fail;
    for (size_t i = 0; i < sizeof(zero_offsets) / sizeof(zero_offsets[0]); ++i)
        if (!angle_mapped_put(high, low, base + zero_offsets[i], 0)) goto fail;
    for (uint32_t i = 0; i < records; ++i)
        if (!angle_mapped_put(high, low, base + 0xc60u + i * 0xa8u, 0)) goto fail;
    for (unsigned i = 0; i < 5; ++i)
        if (!angle_mapped_put(high, low, base + 0x438u + i * 4u, 0) ||
            !angle_mapped_put(high, low, base + 0x44cu + i * 4u, 0)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_work_clear(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result)
{
    uint8_t *high, *low;
    uint32_t base, callback, status = 0, value;
    if (!invoke || !result || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x3678, source + 0x3668, 0x44)) return 0;
    base = angle_long(low_ram + 0x961c);
    if (base > UINT32_MAX - 0xa4u ||
        !angle_mapped_long(high_ram, low_ram, base + 0xa0u, &callback)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (callback) status = UINT32_C(0xfffffff9);
    else if (!angle_mapped_put(high, low, base + 0x9cu, 0) ||
             !angle_mapped_put(high, low, base + 0xa0u, 0) ||
             !angle_mapped_put(high, low, base + 0xa4u, 0)) goto fail;
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            status, invoke, context, &value)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_device_enable(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_SwtchrRamInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low;
    uint32_t base, flags, response = 0, value;
    Nexus_V1_SwtchrCall call;
    if (!invoke || !result || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x6190, source + 0x6180, 0x8a)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    base = angle_long(low_ram + 0x961c);
    if (base > UINT32_MAX - 0xccu) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!angle_mapped_long(high, low, base + 0xc4u, &flags) ||
        !angle_mapped_put(high, low, base + 0xc4u, flags & ~UINT32_C(1))) goto fail;
    call = (Nexus_V1_SwtchrCall){ 0x00206f68u, base + 0xccu, mode, 0 };
    if (!invoke(context, &call, high, low, &response)) goto fail;
    if (!response) {
        base = angle_long(low + 0x961c);
        if (base > UINT32_MAX - 0xc4u || !angle_mapped_long(high, low, base + 0xc4u, &flags) ||
            !angle_mapped_put(high, low, base + 0xc4u, flags | 1u)) goto fail;
    }
    switch (response) {
    case UINT32_C(0xfffffff0): value = UINT32_C(0xffffffe7); break;
    case UINT32_C(0xfffffff1): value = UINT32_C(0xfffffffd); break;
    case UINT32_C(0xfffffff2): value = UINT32_C(0xfffffffe); break;
    case UINT32_C(0xfffffff3): value = UINT32_C(0xffffffe9); break;
    case 0: value = 0; break;
    default: value = UINT32_MAX; break;
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

typedef struct {
    Nexus_V1_SwtchrObjectInvoke invoke;
    void *context;
} AngleSwtchrOpenBridge;

static int angle_swtchr_open_ram(void *context, const Nexus_V1_SwtchrCall *call,
    uint8_t *high, uint8_t *low, uint32_t *result)
{
    AngleSwtchrOpenBridge *bridge = context;
    return bridge->invoke(bridge->context, call, NULL, high, low, result);
}

static int angle_swtchr_open_low(void *context, const Nexus_V1_SwtchrCall *call,
    uint8_t *low, uint32_t *result)
{
    AngleSwtchrOpenBridge *bridge = context;
    return bridge->invoke(bridge->context, call, NULL, NULL, low, result);
}

static int angle_swtchr_open(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, uint32_t *result, int native_setup, uint32_t probe_word, unsigned probe_budget)
{
    uint8_t *high, *low;
    uint32_t type, length, pointer, response = 0, value = 0, flags;
    uint64_t hash = UINT64_C(1469598103934665603);
    Nexus_V1_SwtchrCall call;
    AngleSwtchrOpenBridge bridge = { invoke, context };
    if (!invoke || !result || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x3504, source + 0x34f4, 0xc8)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    angle_put_long(low + 0x9624, 0);
    if (!count || count > 24u) {
        value = UINT32_C(0xfffffffb);
        goto publish;
    }
    if (table & 3u) {
        value = UINT32_C(0xffffffeb);
        goto publish;
    }
    if (control) {
        if (control > UINT32_MAX - 8u || !angle_mapped_long(high, low, control, &type) ||
            !angle_mapped_long(high, low, control + 4u, &length) ||
            !angle_mapped_long(high, low, control + 8u, &pointer)) goto fail;
        if ((type && type != 1u) || length < 2u || length >= UINT32_C(0x80000000) || !pointer) {
            value = UINT32_C(0xfffffffc);
            goto publish;
        }
    }
    call = (Nexus_V1_SwtchrCall){ angle_long(high + 0x344), UINT32_C(0xfffff7ff), 0, 0 };
    if (!call.target || !invoke(context, &call, NULL, high, low, &response)) goto fail;
    angle_put_long(low + 0x961c, table);
    if (!nexus_v1_title_swtchr_work_initialize(source, source_size, high, high_size, low,
            low_size, count) ||
        !nexus_v1_title_swtchr_device_enable(source, source_size, high, high_size, low,
            low_size, control ? 0u : 1u, angle_swtchr_open_ram, &bridge, &response)) goto fail;
    if (response) goto status_return;
    table = angle_long(low + 0x961c);
    if (table > UINT32_MAX - 0xc4u || !angle_mapped_long(high, low, table + 0xc4u, &flags)) goto fail;
    if (!(flags & 1u)) {
        response = UINT32_C(0xfffffffe);
        goto status_return;
    }
    /* 0020359A delegates the device setup to 002043E0. */
    call = (Nexus_V1_SwtchrCall){ 0x002043e0u, control, 0, 0 };
    if (probe_budget) {
        if (!nexus_v1_title_swtchr_device_setup_native(source, source_size, high, high_size,
                low, low_size, control, probe_word, probe_budget, invoke, context, &response)) goto fail;
    } else if (native_setup) {
        if (!nexus_v1_title_swtchr_device_setup(source, source_size, high, high_size, low,
                low_size, control, invoke, context, &response)) goto fail;
    } else if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    if (response >= UINT32_C(0x80000000)) goto status_return;
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            0, angle_swtchr_open_low, &bridge, &value)) goto fail;
    if (value < UINT32_C(0x80000000)) value = response;
    goto publish;
status_return:
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            response, angle_swtchr_open_low, &bridge, &value)) goto fail;
publish:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_open(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, uint32_t *result)
{
    return angle_swtchr_open(source, source_size, high_ram, high_size, low_ram, low_size,
        count, table, control, invoke, context, result, 0, 0, 0);
}

int nexus_v1_title_swtchr_open_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, uint32_t *result)
{
    return angle_swtchr_open(source, source_size, high_ram, high_size, low_ram, low_size,
        count, table, control, invoke, context, result, 1, 0, 0);
}

int nexus_v1_title_swtchr_open_with_probe(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, uint32_t probe_stack_word,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    if (!call_budget) return 0;
    return angle_swtchr_open(source, source_size, high_ram, high_size, low_ram, low_size,
        count, table, control, invoke, context, result, 1, probe_stack_word, call_budget);
}

int nexus_v1_title_swtchr_work_bind(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result)
{
    uint8_t *high, *low;
    uint32_t base, first, second, pointer, count, scanned = 0, value;
    if (!control || !invoke || !result || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x3678, source + 0x3668, 0x44) ||
        memcmp(low_ram + 0x453c, source + 0x452c, 0x98) ||
        memcmp(low_ram + 0x50e8, source + 0x50d8, 0x24) ||
        memcmp(low_ram + 0x34e, source + 0x33e, 0x0c) ||
        angle_long(low_ram + 0x368) != 0x0020034eu) return 0;
    base = angle_long(low_ram + 0x961c);
    if (base > UINT32_MAX - 0xa4u || control > UINT32_MAX - 8u) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    /* 0020034E copies the control fields in descending address order. */
    if (!angle_mapped_long(high, low, control + 8u, &pointer) ||
        !angle_mapped_long(high, low, control + 4u, &second) ||
        !angle_mapped_put(high, low, base + 0xa0u, pointer) ||
        !angle_mapped_long(high, low, control, &first) ||
        !angle_mapped_put(high, low, base + 0x9cu, second) ||
        !angle_mapped_put(high, low, base + 0x98u, first) ||
        !angle_mapped_long(high, low, control + 4u, &count) ||
        !angle_mapped_long(high, low, control, &first) ||
        !angle_mapped_long(high, low, control + 8u, &pointer)) goto fail;
    /* 0020453C tests bit zero of byte 11 in each source record. */
    if (count < UINT32_C(0x80000000)) {
        uint32_t stride = first ? 24u : 12u;
        while (scanned < count) {
            uint64_t address = (uint64_t)pointer + (uint64_t)scanned * stride + 11u;
            uint8_t *byte;
            if (address > UINT32_MAX || !(byte = angle_mapped_bytes(high, low, (uint32_t)address, 1)))
                goto fail;
            if (*byte & 1u) break;
            ++scanned;
        }
        value = scanned + 1u;
    } else value = 0;
    if (!angle_mapped_put(high, low, base + 0xa4u, value) ||
        !nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            0, invoke, context, &value)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_device_mark(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size, uint32_t marker)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t address;
    if (source_size != 38640u || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7bfe, source + 0x7bee, 8)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if (address > UINT32_MAX - 60u) return 0;
    return angle_mapped_put(high_ram, low_ram, address + 60u, marker);
}

int nexus_v1_title_swtchr_device_close(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    uint8_t *high, *low;
    uint32_t response = 1;
    const Nexus_V1_SwtchrCall call = { 0x00207a5cu, 0, 0, 0 };
    if (!invoke || !result || !call_budget || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        source_size != 38640u || memcmp(low_ram + 0x7c06, source + 0x7bf6, 0x1c)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!nexus_v1_title_swtchr_device_mark(source, source_size, high, high_size,
            low, low_size, 0x30000u)) goto fail;
    for (unsigned i = 0; i < call_budget && response == 1; ++i)
        if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    if (response == 1 || !nexus_v1_title_swtchr_device_mark(source, source_size, high,
            high_size, low, low_size, 0)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = response;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_device_probe(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, uint32_t stack_word, unsigned call_budget,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    uint8_t *high, *low, packet[8];
    uint32_t response = 0, service, value = 0;
    Nexus_V1_SwtchrCall call = { 0x002077e6u, argument, 23, 0 };
    if (!invoke || !result || !call_budget || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        source_size != 38640u || memcmp(low_ram + 0x5112, source + 0x5102, 0x68)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    angle_put_long(packet, stack_word);
    angle_put_long(packet + 4, argument);
    if (!nexus_v1_title_swtchr_device_mark(source, source_size, high, high_size,
            low, low_size, 0x30000u)) goto fail;
    for (unsigned i = 0; i < call_budget; ++i) {
        call = (Nexus_V1_SwtchrCall){ 0x002077e6u, argument, 23, 0 };
        if (!invoke(context, &call, packet, high, low, &response)) goto fail;
        if (response == UINT32_C(0xfffffffb)) { value = UINT32_C(0xfffffff9); goto done; }
        call = (Nexus_V1_SwtchrCall){ 0x00207a5cu, response, 0, 0 };
        if (!invoke(context, &call, NULL, high, low, &service)) goto fail;
        if (service == UINT32_C(0xfffffff4)) { value = UINT32_C(0xffffffea); goto done; }
        if (service == UINT32_C(0xfffffff0)) { value = UINT32_C(0xffffffe7); goto done; }
        if (service) continue;
        if (!nexus_v1_title_swtchr_device_close(source, source_size, high, high_size,
                low, low_size, call_budget, invoke, context, &service)) goto fail;
        value = service == UINT32_C(0xfffffff0) ? UINT32_C(0xffffffe7) :
            service ? UINT32_MAX : stack_word;
        goto done;
    }
    goto fail;
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

static int angle_swtchr_setup_probe(const uint8_t *source, size_t source_size,
    uint8_t *high, uint8_t *low, uint32_t stack_word, unsigned budget,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    const Nexus_V1_SwtchrCall call = { 0x0020510eu, UINT32_MAX, 0, 0 };
    if (budget)
        return nexus_v1_title_swtchr_device_probe(source, source_size, high, 0x100000u,
            low, 0x100000u, UINT32_MAX, stack_word, budget, invoke, context, result);
    return invoke(context, &call, NULL, high, low, result);
}

static int angle_swtchr_device_setup(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, uint32_t stack_word, unsigned budget,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low;
    uint32_t base, response = 0, ignored, value = 0;
    Nexus_V1_SwtchrCall call;
    AngleSwtchrOpenBridge bridge = { invoke, context };
    if (!invoke || !result || source_size != 38640u || high_size != 0x100000u ||
        low_size != 0x100000u || !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x43e0, source + 0x43d0, 0x9c)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (high[0xccc] == 1) {
        if (control) {
            call = (Nexus_V1_SwtchrCall){ 0x00206f40u, 1, 0, 0 };
            if (!invoke(context, &call, NULL, high, low, &ignored)) goto fail;
        }
        if (!angle_swtchr_setup_probe(source, source_size, high, low, stack_word, budget,
                invoke, context, &response)) goto fail;
        if (response >= UINT32_C(0x80000000)) goto error;
        base = angle_long(low + 0x961c);
        if (base > UINT32_MAX - 0xa4u || !angle_mapped_put(high, low, base + 0x9cu, 0) ||
            !angle_mapped_put(high, low, base + 0xa0u, 0) ||
            !angle_mapped_put(high, low, base + 0xa4u, 0) ||
            !nexus_v1_title_swtchr_work_clear(source, source_size, high, high_size, low,
                low_size, angle_swtchr_open_low, &bridge, &ignored)) goto fail;
        if (control) {
            call = (Nexus_V1_SwtchrCall){ 0x00206f40u, 0, 0, 0 };
            if (!invoke(context, &call, NULL, high, low, &ignored)) goto fail;
        }
        call = (Nexus_V1_SwtchrCall){ 0x002035ecu,
            ((uint32_t)high[0xcce] << 8) | high[0xccf], control, 0 };
        if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    } else {
        if (control) {
            call = (Nexus_V1_SwtchrCall){ 0x00204914u, control, 0, 0 };
            if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
        } else if (!angle_swtchr_setup_probe(source, source_size, high, low, stack_word, budget,
                       invoke, context, &response)) goto fail;
        if (control && (response == 0 || response >= UINT32_C(0x80000000))) {
            if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low,
                    low_size, response, angle_swtchr_open_low, &bridge, &value)) goto fail;
            goto publish;
        }
        if (!control && response >= UINT32_C(0x80000000)) goto error;
    }
    if (control) {
        if (!nexus_v1_title_swtchr_work_bind(source, source_size, high, high_size, low,
                low_size, control, angle_swtchr_open_low, &bridge, &ignored)) goto fail;
    } else if (!nexus_v1_title_swtchr_work_clear(source, source_size, high, high_size, low,
                   low_size, angle_swtchr_open_low, &bridge, &ignored)) goto fail;
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            0, angle_swtchr_open_low, &bridge, &ignored)) goto fail;
    value = response;
    goto publish;
error:
    if (!nexus_v1_title_swtchr_status(source, source_size, high, high_size, low, low_size,
            UINT32_C(0xfffffff9), angle_swtchr_open_low, &bridge, &value)) goto fail;
publish:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = value;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_device_setup(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    return angle_swtchr_device_setup(source, source_size, high_ram, high_size, low_ram,
        low_size, control, 0, 0, invoke, context, result);
}

int nexus_v1_title_swtchr_device_setup_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, uint32_t probe_stack_word, unsigned call_budget,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    if (!call_budget) return 0;
    return angle_swtchr_device_setup(source, source_size, high_ram, high_size, low_ram,
        low_size, control, probe_stack_word, call_budget, invoke, context, result);
}

int nexus_v1_title_swtchr_slot_dispatch(const uint8_t *source, size_t source_size,
    const uint8_t *low_ram, size_t low_size, uint32_t index, uint32_t *target)
{
    static const uint32_t handlers[] = {
        0x00207c26u, 0x00207da0u, 0x00207e02u, 0x00207f56u,
        0x00207fe4u, 0x002080f8u, 0x002083f4u, 0x0020821cu
    };
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!target || index >= 8 || source_size != 38640u || low_size != 0x100000u ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7ba0, source + 0x7b90, 0x60)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    *target = handlers[index];
    return 1;
}

int nexus_v1_title_swtchr_slot_ready(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    uint32_t index, uint32_t *result)
{
    static const unsigned offsets[] = { 88, 0x304, 0x30c, 0x328, 0x338, 0x348, 0x1e0, 0x360 };
    uint64_t hash = UINT64_C(1469598103934665603);
    const uint8_t *slot;
    uint32_t address;
    if (!result || source_size != 38640u || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7b28, source + 0x7b18, 0x78)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    if (index >= 8) { *result = 0; return 1; }
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) ||
        !(slot = angle_mapped_bytes((uint8_t *)high_ram, (uint8_t *)low_ram, address, offsets[index] + 4)))
        return 0;
    *result = angle_long(slot + offsets[index]) == 0;
    return 1;
}

typedef struct {
    Nexus_V1_SwtchrTickInvoke invoke;
    void *context;
} AngleSwtchrTickBridge;

static int angle_swtchr_tick_prepare_bridge(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint8_t *high, uint8_t *low, uint32_t *result)
{
    const AngleSwtchrTickBridge *bridge = context;
    return bridge && bridge->invoke(bridge->context, call, packet, NULL, high, low, result);
}

int nexus_v1_title_swtchr_tick_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *timer;
    uint32_t address, value, response, count = 0, total = 0, status;
    Nexus_V1_SwtchrCall call;
    AngleSwtchrTickBridge bridge = { invoke, context };
    if (!invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7a5c, source + 0x7a4c, 0xcc) ||
        memcmp(low_ram + 0x7af0, source + 0x7ae0, 12)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !(timer = angle_mapped_bytes(high_ram, low_ram, address, 84))) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    timer = angle_mapped_bytes(high, low, address, 84);
    value = angle_long(timer + 60);
    if (value) {
        --value;
        if (!value || value >= UINT32_C(0x80000000)) {
            if (!nexus_v1_title_swtchr_tick_expire_native(source, source_size,
                high, high_size, low, low_size, &status)) goto fail;
            goto done;
        }
        angle_put_long(timer + 60, value);
    }
    if (!nexus_v1_title_swtchr_prepare_execute(source, source_size, high, high_size,
        low, low_size, address + 64, angle_swtchr_tick_prepare_bridge, &bridge, &response)) goto fail;
    if (angle_long(low + 0x963c)) { status = 2; goto done; }
    call = (Nexus_V1_SwtchrCall){ 0x00208572u, 0x400, 0, 0 };
    if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
    if (response == 1) {
        call = (Nexus_V1_SwtchrCall){ 0x002032f2u, UINT32_MAX - 1024u, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        address = angle_long(low + 0x9640);
        timer = angle_mapped_bytes(high, low, address, 84);
        if (!timer) goto fail;
        value = angle_long(timer + 76);
        if (value) {
            call = (Nexus_V1_SwtchrCall){ value, angle_long(timer + 80), 0, 0 };
            if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        }
    }
    for (unsigned index = 0; index < 8; ++index) {
        call = (Nexus_V1_SwtchrCall){ 0x00207b28u, index, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) continue;
        call = (Nexus_V1_SwtchrCall){ 0x00207ba0u, index, 0, 0 };
        if (!invoke(context, &call, NULL, &count, high, low, &response)) goto fail;
        if (response >= UINT32_C(0x80000000)) { status = response; goto done; }
        if (count < UINT32_C(0x80000000) && count > 30) { status = 1; goto done; }
        total += response;
    }
    status = total && total < UINT32_C(0x80000000) ? 1 : 0;
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = status;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_command_execute(const uint8_t *source, size_t source_size,
    uint8_t *low_ram, size_t low_size, uint32_t target, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7, uint8_t *high_ram, size_t high_size,
    Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t packet[8] = { 0 };
    Nexus_V1_SwtchrCall call = { 0x00208fccu, 64, 0, 0 };
    uint8_t *high, *low;
    uint32_t response;
    if (!invoke || !result || source_size != 38640u || low_size != 0x100000u ||
        high_size != 0x100000u || (target != 0x00208a28u && target != 0x00208aaau &&
         target != 0x00208e70u && target != 0x00208e98u) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x8a18, source + 0x8a08, 0x1ac) ||
        memcmp(low_ram + 0x8e70, source + 0x8e60, 0x50)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    if (target == 0x00208a28u) {
        packet[0] = 70;
        packet[1] = (uint8_t)r5;
        packet[2] = (uint8_t)r6;
        packet[3] = (uint8_t)r7;
        packet[4] = (uint8_t)r4;
    } else if (target == 0x00208aaau) {
        packet[0] = 72;
        packet[1] = (uint8_t)r4;
        packet[4] = (uint8_t)r5;
    } else {
        call.r4 = 0x200;
        packet[0] = target == 0x00208e70u ? 112 : 113;
        packet[4] = (uint8_t)r4;
        packet[5] = (uint8_t)(r5 >> 16);
        packet[6] = (uint8_t)(r5 >> 8);
        packet[7] = (uint8_t)r5;
    }
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!invoke(context, &call, packet, NULL, high, low, &response)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = response;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_query_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t values[3], Nexus_V1_SwtchrTickInvoke invoke,
    void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low;
    uint8_t packet[8] = { 0x72, 0, 0, 0, 0, 0, 0, 0 };
    uint32_t words[2] = { 0, 0 }, response;
    Nexus_V1_SwtchrCall call = { 0x00203392u, 0, 0, 1 };
    if (!values || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x8ec0, source + 0x8eb0, 0x50) ||
        memcmp(low_ram + 0x8fc8, source + 0x8fb8, 0x78)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!invoke(context, &call, packet, words, high, low, &response)) goto fail;
    values[0] = words[1] & 0xffffffu;
    values[1] = words[0] & 65535u;
    values[2] = words[1] >> 24;
    *result = response;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_seven(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot, *out;
    uint32_t state, counter, response = 0, scratch[3] = { 0, 0, 0 };
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x821c, source + 0x820c, 0x1d8) ||
        memcmp(low_ram + 0x8e70, source + 0x8e60, 0x110)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    if ((angle_long(low_ram + 0x9640) & 3) ||
        !angle_mapped_bytes(high_ram, low_ram, angle_long(low_ram + 0x9640), 0x36c)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
    state = angle_long(slot + 0x360);
    if (state == 1 || state == 2 || state == 4) {
process_query:
        if (state != 1) {
            call = (Nexus_V1_SwtchrCall){ 0x00208572u, 0x200, 0, 0 };
            if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
            if (!response) goto done;
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
            if (!slot) goto fail;
            if (state == 4) angle_put_long(slot + 0x360, 0);
        }
        call = (Nexus_V1_SwtchrCall){ 0x00208ec0u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, scratch, high, low, &response)) goto fail;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
        if (!slot) goto fail;
        if (state == 4) {
            if (response) goto command_error;
            {
                out = angle_mapped_bytes(high, low, angle_long(slot + 0x368), 4);
                if (!out) goto fail;
                angle_put_long(out, scratch[1] & 255u);
            }
            goto done;
        }
        if (response) goto command_error;
        if (state == 1) ++counter;
        {
            uint32_t value = (uint32_t)(int32_t)(int16_t)((slot[0x364] << 8) | slot[0x365]);
            int in_range = (int32_t)value >= (int32_t)scratch[0] &&
                (int32_t)value < (int32_t)(scratch[0] + scratch[1]);
            if (state == 1 && (value == 0 || value == 1 || in_range)) {
                angle_put_long(slot + 0x360, 3);
            } else if (state == 2) {
                if ((int32_t)value >= (int32_t)scratch[0] ||
                    (int32_t)(scratch[0] + scratch[1]) > (int32_t)value)
                    angle_put_long(slot + 0x360, 3);
            } else {
                uint8_t packet[8] = { 0x71, 0, 0, 0, 23,
                    (uint8_t)(value >> 16), (uint8_t)(value >> 8), (uint8_t)value };
                call = (Nexus_V1_SwtchrCall){ 0x00208fccu, 0x200, 0, 0 };
                if (!invoke(context, &call, packet, NULL, high, low, &response)) goto fail;
                slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
                if (!slot) goto fail;
                if (response) goto command_error;
                ++counter;
                slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
                if (!slot) goto fail;
                angle_put_long(slot + 0x360, 2);
                state = 2;
                goto process_query;
            }
        }
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
    if (!slot) goto fail;
    if (angle_long(slot + 0x360) == 3) {
        call = (Nexus_V1_SwtchrCall){ 0x0020763eu, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        response = angle_long(low + 0x963c);
        if (response) { *result = response; goto publish; }
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
        if (!slot) goto fail;
        {
            uint8_t packet[8] = { 0x70, 0, 0, 0, slot[0x367],
                slot[0x364] & 0x80 ? 255 : 0, slot[0x364], slot[0x365] };
            call = (Nexus_V1_SwtchrCall){ 0x00208fccu, 0x200, 0, 0 };
            if (!invoke(context, &call, packet, NULL, high, low, &response)) goto fail;
        }
        if (response) { *result = 1; goto publish; }
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
        if (!slot) goto fail;
        angle_put_long(slot + 0x360, 4);
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
    if (!slot) goto fail;
    if (angle_long(slot + 0x360) == 4) {
        call = (Nexus_V1_SwtchrCall){ 0x00208572u, 0x200, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) {
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
            if (!slot) goto fail;
            angle_put_long(slot + 0x360, 0);
            call = (Nexus_V1_SwtchrCall){ 0x00208ec0u, 0, 0, 0 };
            if (!invoke(context, &call, NULL, scratch, high, low, &response)) goto fail;
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
            if (!slot) goto fail;
            if (response) goto command_error;
            {
                out = angle_mapped_bytes(high, low, angle_long(slot + 0x368), 4);
                if (!out) goto fail;
                angle_put_long(out, scratch[1] & 255u);
            }
        }
    }
    goto done;
command_error:
    angle_put_long(slot + 0x360, 0);
    out = angle_mapped_bytes(high, low, angle_long(slot + 0x368), 4);
    if (!out) goto fail;
    angle_put_long(out, UINT32_MAX);
    *result = UINT32_MAX - 10u;
    goto publish;
done:
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x36c);
    if (!slot) goto fail;
    *result = angle_long(slot + 0x360);
publish:
    *count = counter;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_six(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot, *record;
    uint32_t address, index = 0, remaining, total, counter, response;
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x83f4, source + 0x83e4, 0x1e0) ||
        memcmp(low_ram + 0x8a18, source + 0x8a08, 0xb4)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !angle_mapped_bytes(high_ram, low_ram, address, 0x1e0)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, address, 0x1e0);
    total = angle_long(slot + 0x1dc);
    if (total >= UINT32_C(0x80000000)) total = 0;
    if (total > 255) goto fail;
    while (index < total) {
        uint32_t first, second, third;
        uint8_t packet[5];
        address = angle_long(low + 0x9640);
        slot = angle_mapped_bytes(high, low, address, 0x1e4 + (index + 1) * 12);
        if (!slot) goto fail;
        record = slot + 0x1e4 + index * 12;
        first = angle_long(record);
        second = angle_long(record + 4);
        third = angle_long(record + 8);
        packet[0] = 70;
        packet[1] = (uint8_t)((second == UINT32_MAX - 1 ? 0 : 1) | (third == UINT32_MAX - 1 ? 0 : 2));
        packet[2] = second == UINT32_MAX - 1 ? 255 : (uint8_t)second;
        packet[3] = third == UINT32_MAX - 1 ? 255 : (uint8_t)third;
        packet[4] = (uint8_t)first;
        call = (Nexus_V1_SwtchrCall){ 0x00208fccu, 64, 0, 0 };
        if (!invoke(context, &call, packet, NULL, high, low, &response)) goto fail;
        if (response) break;
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        ++index;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x1e0);
        if (!slot) goto fail;
        total = angle_long(slot + 0x1dc);
        if (total >= UINT32_C(0x80000000)) total = 0;
        if (total > 255) goto fail;
    }
    remaining = 0;
    while (index < total) {
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x1e4 + (index + 1) * 12);
        if (!slot) goto fail;
        for (unsigned word = 0; word < 3; ++word)
            angle_put_long(slot + 0x1e4 + remaining * 12 + word * 4,
                angle_long(slot + 0x1e4 + index * 12 + word * 4));
        ++index;
        ++remaining;
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x1e4);
    if (!slot) goto fail;
    angle_put_long(slot + 0x1dc, remaining);
    call = (Nexus_V1_SwtchrCall){ 0x00208572u, 64, 0, 0 };
    if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x1e4);
    if (!slot) goto fail;
    if (response && !angle_long(slot + 0x1dc)) angle_put_long(slot + 0x1e0, 0);
    *result = angle_long(slot + 0x1dc);
    *count = counter;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_five(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot;
    uint32_t address, state, counter, response, early = 0;
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x80f8, source + 0x80e8, 0x12e) ||
        memcmp(low_ram + 0x81cc, source + 0x81bc, 0x18)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !angle_mapped_bytes(high_ram, low_ram, address, 0x360)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, address, 0x360);
    state = angle_long(slot + 0x348);
    if (state == 1) {
        call = (Nexus_V1_SwtchrCall){ 0x002089e4u, angle_long(slot + 0x34c), address + 0x35c, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
        if (!slot) goto fail;
        call = (Nexus_V1_SwtchrCall){ 0x002089bau, angle_long(slot + 0x34c), 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) { early = 1; goto done; }
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
        if (!slot) goto fail;
        angle_put_long(slot + 0x348, 2);
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
    if (!slot) goto fail;
    if (angle_long(slot + 0x348) == 2) {
        call = (Nexus_V1_SwtchrCall){ 0x00208df6u, angle_long(slot + 0x350),
            angle_long(slot + 0x354), angle_long(slot + 0x358) };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) { early = 1; goto done; }
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
        if (!slot) goto fail;
        angle_put_long(slot + 0x348, 3);
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
    if (!slot) goto fail;
    if (angle_long(slot + 0x348) == 3) {
        call = (Nexus_V1_SwtchrCall){ 0x00208572u, 0x100, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) {
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
            if (!slot) goto fail;
            angle_put_long(slot + 0x348, 4);
        }
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
    if (!slot) goto fail;
    if (angle_long(slot + 0x348) == 4) {
        call = (Nexus_V1_SwtchrCall){ 0x002089bau, angle_long(slot + 0x34c), angle_long(slot + 0x35c), 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) { early = 1; goto done; }
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
        if (!slot) goto fail;
        angle_put_long(slot + 0x348, 5);
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
    if (!slot) goto fail;
    if (angle_long(slot + 0x348) == 5) {
        call = (Nexus_V1_SwtchrCall){ 0x00208572u, 0x40, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) {
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
            if (!slot) goto fail;
            angle_put_long(slot + 0x348, 0);
        }
    }
done:
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x360);
    if (!slot) goto fail;
    *result = angle_long(slot + 0x348);
    /* Early source returns report one without changing the state. */
    if (early) *result = 1;
    *count = counter;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_four(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot;
    uint32_t address, state, counter, response, outcome = 1;
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7fe4, source + 0x7fd4, 0x5e) ||
        memcmp(low_ram + 0x80dc, source + 0x80cc, 0x1c)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !angle_mapped_bytes(high_ram, low_ram, address, 0x348)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, address, 0x348);
    state = angle_long(slot + 0x338);
    if (state == 1) {
        uint32_t a = angle_long(slot + 0x340), b = angle_long(slot + 0x344);
        if (!a && b == UINT32_MAX) {
            call = (Nexus_V1_SwtchrCall){ 0x00208aaau, 0, angle_long(slot + 0x33c), 0 };
            if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
            if (response) goto done;
            call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
            if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
            ++counter;
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x348);
            if (!slot) goto fail;
            angle_put_long(slot + 0x338, 4);
        } else if (b) {
            angle_put_long(slot + 0x338, 2);
        } else {
            outcome = 0;
            goto finish_error;
        }
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x348);
    if (!slot) goto fail;
    state = angle_long(slot + 0x338);
    if (state == 2) {
        call = (Nexus_V1_SwtchrCall){ 0x00208d3cu, angle_long(slot + 0x33c),
            angle_long(slot + 0x340), angle_long(slot + 0x344) };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        if (!response) {
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x348);
            if (!slot) goto fail;
            angle_put_long(slot + 0x338, 3);
            call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
            if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        }
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x348);
    if (!slot) goto fail;
    state = angle_long(slot + 0x338);
    if (state == 3 || state == 4) {
        call = (Nexus_V1_SwtchrCall){ 0x00208572u, state == 3 ? 0x80u : 0x40u, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) outcome = 0;
    }
    if (!outcome) {
finish_error:
        call = (Nexus_V1_SwtchrCall){ 0x002032f2u, UINT32_MAX - 8u, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x348);
        if (!slot) goto fail;
        angle_put_long(slot + 0x338, 0);
    }
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *count = counter;
    *result = outcome;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_three(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot;
    uint32_t address, state, counter, response;
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7f56, source + 0x7f46, 0x72) ||
        memcmp(low_ram + 0x7fcc, source + 0x7fbc, 0x18)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !angle_mapped_bytes(high_ram, low_ram, address, 0x338)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, address, 0x338);
    state = angle_long(slot + 0x328);
    if (state == 1) {
        call = (Nexus_V1_SwtchrCall){ 0x00208d0eu, angle_long(slot + 0x32c),
            angle_long(slot + 0x330), angle_long(slot + 0x334) };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) { state = 1; goto done; }
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x338);
        if (!slot) goto fail;
        angle_put_long(slot + 0x328, 2);
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x338);
    if (!slot) goto fail;
    if (angle_long(slot + 0x328) == 2) {
        call = (Nexus_V1_SwtchrCall){ 0x00204f70u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (!response) {
            slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x338);
            if (!slot) goto fail;
            angle_put_long(slot + 0x328, 0);
            state = 0;
            goto done;
        }
    }
    state = 1;
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *count = counter;
    *result = state;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_two(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot, *out;
    uint32_t address, state, counter, scratch[2] = { 0, 0 }, response;
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7e02, source + 0x7df2, 0x154) ||
        memcmp(low_ram + 0x7fc8, source + 0x7fb8, 12)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !angle_mapped_bytes(high_ram, low_ram, address, 0x328)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, address, 0x328);
    state = angle_long(slot + 0x30c);
    if (state == 1) {
        call = (Nexus_V1_SwtchrCall){ 0x00208b2eu, angle_long(slot + 0x310), 0, 0 };
        if (!invoke(context, &call, NULL, scratch, high, low, &response)) goto fail;
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x328);
        if (!slot) goto fail;
        uint32_t remaining = scratch[0] - angle_long(slot + 0x314);
        uint32_t limit = angle_long(slot + 0x318);
        if ((int32_t)remaining > (int32_t)limit) remaining = limit;
        out = angle_mapped_bytes(high, low, angle_long(slot + 0x320), 4);
        if (!out) goto fail;
        angle_put_long(out, remaining);
        uint32_t output = angle_long(slot + 0x324);
        if (!output) {
            angle_put_long(slot + 0x30c, 0);
            state = 0;
            goto done;
        } else if ((int32_t)remaining <= 0) {
            out = angle_mapped_bytes(high, low, output, 4);
            if (!out) goto fail;
            angle_put_long(slot + 0x30c, 0);
            angle_put_long(out, 0);
            state = 0;
            goto done;
        } else {
            angle_put_long(slot + 0x30c, 2);
        }
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x328);
    if (!slot) goto fail;
    state = angle_long(slot + 0x30c);
    if (state == 2 && angle_long(slot + 52) == UINT32_MAX) {
        angle_put_long(slot + 52, angle_long(slot + 0x310));
        out = angle_mapped_bytes(high, low, angle_long(slot + 0x320), 4);
        if (!out) goto fail;
        call = (Nexus_V1_SwtchrCall){ 0x00208b72u, angle_long(slot + 0x310),
            angle_long(slot + 0x314), angle_long(out) };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        if (response) { state = 2; goto done; }
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x328);
        if (!slot) goto fail;
        angle_put_long(slot + 0x30c, 3);
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x328);
    if (!slot) goto fail;
    state = angle_long(slot + 0x30c);
    if (state == 3) {
        call = (Nexus_V1_SwtchrCall){ 0x00208ba0u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, &scratch[1], high, low, &response)) goto fail;
        if (response) { state = 1; goto done; }
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x328);
        if (!slot) goto fail;
        angle_put_long(slot + 0x30c, 0);
        out = angle_mapped_bytes(high, low, angle_long(slot + 0x324), 4);
        if (!out) goto fail;
        angle_put_long(out, scratch[1] << 1);
        angle_put_long(slot + 52, UINT32_MAX);
        state = 0;
    } else if (state != 2) {
        state = 1;
    }
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *count = counter;
    *result = state;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_slot_one(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *slot;
    uint32_t address, state, counter, response;
    Nexus_V1_SwtchrCall call;
    if (!count || !invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7da0, source + 0x7d90, 0x64) ||
        memcmp(low_ram + 0x7ea6, source + 0x7e96, 0x1a)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !angle_mapped_bytes(high_ram, low_ram, address, 0x30c)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    counter = *count;
    slot = angle_mapped_bytes(high, low, address, 0x30c);
    state = angle_long(slot + 0x304);
    if (state == 1) {
        call = (Nexus_V1_SwtchrCall){ 0x00208808u, angle_long(slot + 0x308), 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        ++counter;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x30c);
        if (!slot) goto fail;
        if (!response) angle_put_long(slot + 0x304, 2);
        call = (Nexus_V1_SwtchrCall){ 0x00208610u, 0, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
    }
    slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x30c);
    if (!slot) goto fail;
    if (angle_long(slot + 0x304) == 2) {
        call = (Nexus_V1_SwtchrCall){ 0x00208572u, 64, 0, 0 };
        if (!invoke(context, &call, NULL, NULL, high, low, &response)) goto fail;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 0x30c);
        if (!slot) goto fail;
        if (response) angle_put_long(slot + 0x304, 0);
    }
    *result = angle_long(slot + 0x304);
    *count = counter;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

typedef struct {
    const uint8_t *source;
    size_t size;
    Nexus_V1_SwtchrTickInvoke invoke;
    void *context;
} AngleSwtchrNativeTickBridge;

static int angle_swtchr_native_tick_bridge(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint32_t *count, uint8_t *high, uint8_t *low, uint32_t *result)
{
    const AngleSwtchrNativeTickBridge *bridge = context;
    uint32_t status;
    if (!bridge) return 0;
    if (call->target == 0x00207b28u)
        return nexus_v1_title_swtchr_slot_ready(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, call->r4, result);
    if (call->target == 0x00207ba0u) {
        uint32_t target;
        if (!count || !nexus_v1_title_swtchr_slot_dispatch(bridge->source, bridge->size,
            low, 0x100000u, call->r4, &target)) return 0;
        const Nexus_V1_SwtchrCall handler = { target, 0, 0, 0 };
        return angle_swtchr_native_tick_bridge(context, &handler, NULL, count, high, low, result);
    }
    if (call->target == 0x00208808u) {
        const uint8_t packet_bytes[8] = { 0x30, 0, 0, 0, (uint8_t)call->r4, 0, 0, 0 };
        const Nexus_V1_SwtchrCall send = { 0x00208fccu, 64, 0, 0 };
        return bridge->invoke(bridge->context, &send, packet_bytes, NULL, high, low, result);
    }
    if (call->target == 0x00208610u) {
        const Nexus_V1_SwtchrCall read = { 0x00204d12u, 0, 0, 0 };
        uint8_t *slot;
        uint32_t byte;
        if (!bridge->invoke(bridge->context, &read, NULL, NULL, high, low, &byte)) return 0;
        slot = angle_mapped_bytes(high, low, angle_long(low + 0x9640), 65);
        if (!slot) return 0;
        slot[64] = (uint8_t)byte;
        *result = 0;
        return 1;
    }
    if (call->target == 0x00208ec0u && count)
        return nexus_v1_title_swtchr_query_execute(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count,
            angle_swtchr_native_tick_bridge, context, result);
    if (call->target == 0x0020821cu && count)
        return nexus_v1_title_swtchr_slot_seven(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x002083f4u && count)
        return nexus_v1_title_swtchr_slot_six(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x002080f8u && count)
        return nexus_v1_title_swtchr_slot_five(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x00207fe4u && count)
        return nexus_v1_title_swtchr_slot_four(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x00207f56u && count)
        return nexus_v1_title_swtchr_slot_three(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x00207e02u && count)
        return nexus_v1_title_swtchr_slot_two(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x00207da0u && count)
        return nexus_v1_title_swtchr_slot_one(bridge->source, bridge->size,
            high, 0x100000u, low, 0x100000u, count, angle_swtchr_native_tick_bridge,
            context, result);
    if (call->target == 0x00208572u) {
        const Nexus_V1_SwtchrCall status_call = { 0x002032eau, call->r4, 0, 0 };
        if (!bridge->invoke(bridge->context, &status_call, NULL, NULL, high, low, &status)) return 0;
        *result = (status & call->r4) != 0;
        return 1;
    }
    return bridge->invoke(bridge->context, call, packet, count, high, low, result);
}

int nexus_v1_title_swtchr_tick_execute_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result)
{
    AngleSwtchrNativeTickBridge bridge = { source, source_size, invoke, context };
    if (!invoke) return 0;
    return nexus_v1_title_swtchr_tick_execute(source, source_size, high_ram, high_size,
        low_ram, low_size, angle_swtchr_native_tick_bridge, &bridge, result);
}

int nexus_v1_title_swtchr_prepare_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrPrepareInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *arg;
    const uint8_t packet[4] = { 0 };
    uint32_t response = 0, status = 0;
    Nexus_V1_SwtchrCall call;
    if (!invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x763e, source + 0x762e, 0x86) ||
        memcmp(low_ram + 0x7700, source + 0x76f0, 0x1c)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (angle_long(low + 0x9644) == 1) {
        angle_put_long(low + 0x9644, 0);
        response = UINT32_MAX - 7u;
    } else {
        call = (Nexus_V1_SwtchrCall){ 0x00204d18u, argument, 0, 0 };
        if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    }
    if (response) {
        call = (Nexus_V1_SwtchrCall){ 0x00204cd8u, argument, 0, 0 };
        if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    }
    call = (Nexus_V1_SwtchrCall){ 0x002032eau, 0, 0, 0 };
    if (!invoke(context, &call, NULL, high, low, &status)) goto fail;
    if (status & 32u) {
        angle_put_long(low + 0x963c, UINT32_MAX - 12u);
    } else {
        arg = angle_mapped_bytes(high, low, argument, 1);
        if (!arg) goto fail;
        switch (*arg & 15u) {
        case 6: angle_put_long(low + 0x963c, UINT32_MAX - 12u); break;
        case 7: angle_put_long(low + 0x963c, UINT32_MAX - 13u); break;
        case 10:
            angle_put_long(low + 0x963c, UINT32_MAX - 15u);
            call = (Nexus_V1_SwtchrCall){ 0x002087aau, 0, 0, 0 };
            if (!invoke(context, &call, packet, high, low, &response)) goto fail;
            call = (Nexus_V1_SwtchrCall){ 0x0020867cu, 0, 0, 0 };
            if (!invoke(context, &call, NULL, high, low, &response) ||
                !invoke(context, &call, NULL, high, low, &response)) goto fail;
            break;
        default: break;
        }
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = status;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_tick_error_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrPrepareInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *timer;
    uint32_t address, value, status;
    if (!invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7a5c, source + 0x7a4c, 0x30) ||
        memcmp(low_ram + 0x7af0, source + 0x7ae0, 12)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !(timer = angle_mapped_bytes(high_ram, low_ram, address, 65))) return 0;
    value = angle_long(timer + 60);
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    timer = angle_mapped_bytes(high, low, address, 65);
    if (value) {
        --value;
        if (!value || value >= UINT32_C(0x80000000)) {
            if (!nexus_v1_title_swtchr_tick_expire_native(source, source_size,
                high, high_size, low, low_size, &status)) goto fail;
            goto done;
        }
        angle_put_long(timer + 60, value);
    }
    if (!nexus_v1_title_swtchr_prepare_execute(source, source_size, high, high_size,
        low, low_size, address + 64, invoke, context, &status)) goto fail;
    if (!angle_long(low + 0x963c)) goto fail;
    status = 2;
done:
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = status;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

int nexus_v1_title_swtchr_reset(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size)
{
    static const unsigned offsets[] = {
        48, 60, 76, 80, 84, 88, 0x304, 0x30c, 0x328, 0x338, 0x348, 0x360, 0x1dc, 0x1e0
    };
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *area;
    uint32_t address;
    if (source_size != 38640u || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x8598, source + 0x8588, 0x78) ||
        memcmp(low_ram + 0x8644, source + 0x8634, 16)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !(area = angle_mapped_bytes(high_ram, low_ram, address, 0x364))) return 0;
    memset(area, 0, 23);
    memset(area + 24, 0, 23);
    angle_put_long(area + 52, UINT32_MAX);
    angle_put_long(area + 56, UINT32_MAX);
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i)
        angle_put_long(area + offsets[i], 0);
    return 1;
}

int nexus_v1_title_swtchr_tick_expire(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *timer;
    uint32_t address, value, response = 0;
    const Nexus_V1_SwtchrCall call = { 0x00208598u, 0, 0, 0 };
    if (!invoke || !result || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7a5c, source + 0x7a4c, 0x30) ||
        memcmp(low_ram + 0x7af0, source + 0x7ae0, 12)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    address = angle_long(low_ram + 0x9640);
    if ((address & 3) || !(timer = angle_mapped_bytes(high_ram, low_ram, address, 64))) return 0;
    value = angle_long(timer + 60);
    if (!value) return 0;
    value--;
    if (value && value < UINT32_C(0x80000000)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    timer = angle_mapped_bytes(high, low, address, 64);
    angle_put_long(timer + 60, value);
    if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = 3;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

typedef struct {
    const uint8_t *source;
    size_t size;
} AngleSwtchrResetBridge;

static int angle_swtchr_reset_bridge(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint8_t *high, uint8_t *low, uint32_t *result)
{
    const AngleSwtchrResetBridge *bridge = context;
    (void)packet;
    if (!bridge || call->target != 0x00208598u ||
        !nexus_v1_title_swtchr_reset(bridge->source, bridge->size, high, 0x100000u, low, 0x100000u))
        return 0;
    *result = 0;
    return 1;
}

int nexus_v1_title_swtchr_tick_expire_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size, uint32_t *result)
{
    AngleSwtchrResetBridge bridge = { source, source_size };
    return nexus_v1_title_swtchr_tick_expire(source, source_size, high_ram, high_size,
        low_ram, low_size, angle_swtchr_reset_bridge, &bridge, result);
}

int nexus_v1_title_swtchr_flush_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint8_t *high, *low, *timer;
    uint32_t address, response = 1;
    const Nexus_V1_SwtchrCall call = { 0x00207a5cu, 0, 0, 0 };
    if (!invoke || !result || !call_budget || source_size != 38640u ||
        high_size != 0x100000u || low_size != 0x100000u ||
        !angle_separate(source, source_size, high_ram, high_size) ||
        !angle_separate(source, source_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        memcmp(low_ram + 0x7bfe, source + 0x7bee, 0x28) ||
        memcmp(low_ram + 0x7d88, source + 0x7d78, 8)) return 0;
    for (size_t i = 0; i < source_size; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdb4e26f74a83c107)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto fail;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    address = angle_long(low + 0x9640);
    if ((address & 3) || !(timer = angle_mapped_bytes(high, low, address, 64))) goto fail;
    angle_put_long(timer + 60, 0x30000u);
    for (unsigned i = 0; i < call_budget && response == 1; ++i) {
        if (!invoke(context, &call, NULL, high, low, &response)) goto fail;
    }
    if (response == 1) goto fail;
    /* The source reloads the global after the callbacks. */
    address = angle_long(low + 0x9640);
    if ((address & 3) || !(timer = angle_mapped_bytes(high, low, address, 64))) goto fail;
    angle_put_long(timer + 60, 0);
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = response;
    free(high);
    free(low);
    return 1;
fail:
    free(high);
    free(low);
    return 0;
}

typedef struct {
    const uint8_t *source;
    size_t size;
    Nexus_V1_SwtchrObjectInvoke invoke;
    void *context;
} AngleSwtchrFlushBridge;

static int angle_swtchr_flush_bridge(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint8_t *high, uint8_t *low, uint32_t *result)
{
    const AngleSwtchrFlushBridge *bridge = context;
    uint8_t *timer;
    uint32_t address, value;
    if (!bridge || call->target != 0x00207a5cu) return 0;
    address = angle_long(low + 0x9640);
    if ((address & 3) || !(timer = angle_mapped_bytes(high, low, address, 64))) return 0;
    value = angle_long(timer + 60);
    if (value) {
        uint32_t decremented = value - 1;
        if (!decremented || decremented >= UINT32_C(0x80000000))
            return nexus_v1_title_swtchr_tick_expire_native(bridge->source, bridge->size,
                high, 0x100000u, low, 0x100000u, result);
    }
    return bridge->invoke && bridge->invoke(bridge->context, call, packet, high, low, result);
}

int nexus_v1_title_swtchr_flush_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result)
{
    AngleSwtchrFlushBridge bridge = { source, source_size, invoke, context };
    return nexus_v1_title_swtchr_flush_execute(source, source_size, high_ram, high_size,
        low_ram, low_size, call_budget, angle_swtchr_flush_bridge, &bridge, result);
}

typedef struct {
    const uint8_t *source;
    size_t size;
    Nexus_V1_SwtchrObjectInvoke invoke;
    void *context;
} AngleSwtchrObjectBridge;

static int angle_swtchr_object_bridge(void *context, const Nexus_V1_SwtchrCall *call,
    uint8_t *high, uint8_t *low, uint32_t *result)
{
    AngleSwtchrObjectBridge *bridge = context;
    if (!bridge || call->target != 0x002069e0u) return 0;
    return nexus_v1_title_swtchr_object_execute(bridge->source, bridge->size,
        high, 0x100000u, low, 0x100000u, call->r4, bridge->invoke, bridge->context, result);
}

int nexus_v1_title_swtchr_record_execute_objects(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrObjectInvoke invoke, void *context,
    Nexus_V1_SwtchrCall *next, uint32_t *record_result)
{
    AngleSwtchrObjectBridge bridge = { source, source_size, invoke, context };
    if (!invoke) return 0;
    return nexus_v1_title_swtchr_record_execute_native(source, source_size, high_ram, high_size,
        low_ram, low_size, argument, angle_swtchr_object_bridge, &bridge, next, record_result);
}

int nexus_v1_title_low_boot_header(const uint8_t *boot, size_t boot_size,
    uint8_t *low_ram, size_t low_size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (boot_size != 39516u || low_size != 0x100000u ||
        !angle_separate(boot, boot_size, low_ram, low_size)) return 0;
    for (size_t i = 0; i < boot_size; ++i) {
        hash ^= boot[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xf00bae379d7c2e54) ||
        angle_long(boot + 0x164) != 0x00200000U ||
        angle_long(boot + 0x15c) != 0x00200010U) return 0;
    /* 060100A2..060100BC writes the Ld signature and mode one. */
    memset(low_ram, 0, 4);
    low_ram[4] = 0x4c;
    low_ram[5] = 0x64;
    low_ram[8] = low_ram[9] = low_ram[10] = 0;
    low_ram[11] = 1;
    return 1;
}

Nexus_V1_LowDispatchResult nexus_v1_title_low_dispatch(uint8_t *low_ram,
    size_t low_size, uint32_t index, uint32_t argument, Nexus_V1_LowDispatchCall *call)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t target;
    if (low_size != 0x100000u ||
        !angle_separate(low_ram, low_size, call, sizeof(*call)) ||
        angle_long(low_ram + 0x110) != 0x002007f4U ||
        angle_long(low_ram + 0x114) != 0x002008fcU)
        return NEXUS_V1_LOW_DISPATCH_UNAVAILABLE;
    /* Identity of the captured 00200010..00200052 dispatcher. The
     * function table is live and is deliberately excluded. */
    for (size_t i = 0x10; i < 0x54; ++i) {
        hash ^= low_ram[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xdd9c700be43294cc))
        return NEXUS_V1_LOW_DISPATCH_UNAVAILABLE;
    /* The delayed branch at 0020001E stores even rejected indices. */
    low_ram[0x7f4] = (uint8_t)(index >> 24);
    low_ram[0x7f5] = (uint8_t)(index >> 16);
    low_ram[0x7f6] = (uint8_t)(index >> 8);
    low_ram[0x7f7] = (uint8_t)index;
    if (index >= 26u) return NEXUS_V1_LOW_DISPATCH_REJECTED;
    target = angle_long(low_ram + 0x8fc + index * 4u);
    if (!target) return NEXUS_V1_LOW_DISPATCH_REJECTED;
    call->target = target;
    call->argument = argument;
    return NEXUS_V1_LOW_DISPATCH_CALL;
}

int nexus_v1_title_low_mode3_prepare(uint8_t *low_ram, size_t low_size,
    Nexus_V1_LowServiceCall *call)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    static const uint32_t values[5] = {1, 29, 47, 128, 0};
    if (low_size != 0x100000u ||
        !angle_separate(low_ram, low_size, call, sizeof(*call)) ||
        angle_long(low_ram + 0x1a8) != 0x002007f8U ||
        angle_long(low_ram + 0x1b0) != 0x002004b2U) return 0;
    for (size_t i = 0x17e; i < 0x1a4; ++i) {
        hash ^= low_ram[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x6135ecf316c4c421)) return 0;
    /* 00200188..00200196 initialize the five longwords. */
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t *p = low_ram + 0x7f8 + 4 * i;
        p[0] = (uint8_t)(values[i] >> 24);
        p[1] = (uint8_t)(values[i] >> 16);
        p[2] = (uint8_t)(values[i] >> 8);
        p[3] = (uint8_t)values[i];
    }
    *call = (Nexus_V1_LowServiceCall){0x002004b2U, 3, 0x002007f8U};
    return 1;
}

static void angle_store_long(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

int nexus_v1_title_low_mode1_prepare(uint8_t *low_ram, size_t low_size,
    unsigned phase, Nexus_V1_LowServiceCall *call)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t word;
    if (low_size != 0x100000u || phase > 1 ||
        !angle_separate(low_ram, low_size, call, sizeof(*call)) ||
        angle_long(low_ram + 0x120) != 0x002007f8U ||
        angle_long(low_ram + 0x128) != 0x002004b2U) return 0;
    for (size_t i = 0xc2; i < 0x10c; ++i) {
        hash ^= low_ram[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xf30184cf7f376bfa)) return 0;
    angle_store_long(low_ram + 0x7f8, 0);
    if (!phase) {
        word = angle_word(low_ram + 0x10e);
        if (word & 0x8000u) word |= 0xffff0000u;
        angle_store_long(low_ram + 0x7fc, word);
        angle_store_long(low_ram + 0x800, angle_long(low_ram + 0x12c));
    } else {
        angle_store_long(low_ram + 0x7fc, angle_long(low_ram + 0x130));
        angle_store_long(low_ram + 0x800, 0);
    }
    *call = (Nexus_V1_LowServiceCall){0x002004b2U, 6, 0x002007f8U};
    return 1;
}

static int angle_queue_packet(uint8_t *high_ram, const uint8_t packet[8], int *slot)
{
    int result = -1;
    for (unsigned i = 0; i < 64; ++i) {
        uint8_t *entry = high_ram + 0x792ec + 8 * i;
        if (entry[0] != 0xff || entry[1] != 0xff) continue;
        memcpy(entry, packet, 8);
        result = (int)i;
        break;
    }
    *slot = result;
    return 1;
}

int nexus_v1_title_low_mode1_sound(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    int *slot)
{
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(slot, sizeof(*slot), dm, dm_size) ||
        !angle_separate(slot, sizeof(*slot), high_ram, high_size) ||
        !angle_separate(slot, sizeof(*slot), low_ram, low_size) ||
        angle_long(low_ram + 0xc) != 0x0602075cU ||
        angle_long(high_ram + 0x2084c) != 0x0604a588U ||
        angle_long(high_ram + 0x4a5a0) != 0x060208b2U ||
        angle_long(high_ram + 0x209ac) != 0x0601fb3aU ||
        angle_long(high_ram + 0x1fd50) != 0x060792ecU ||
        memcmp(high_ram + 0x2075c, dm + 0x1075c, 0x14) ||
        memcmp(high_ram + 0x208b2, dm + 0x108b2, 0x44) ||
        memcmp(high_ram + 0x1fb3a, dm + 0xfb3a, 0x54) ||
        angle_long(low_ram + 0x7f8) != 0) return 0;
    return angle_queue_packet(high_ram, low_ram + 0x7fc, slot);
}

int nexus_v1_title_low_mode1_execute(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_LowErrorCall error_call, void *context)
{
    uint8_t *high = NULL, *low = NULL;
    int ok = 0;
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto done;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    for (unsigned phase = 0; phase < 2; ++phase) {
        Nexus_V1_LowServiceCall call;
        int slot;
        if (!nexus_v1_title_low_mode1_prepare(low, low_size, phase, &call) ||
            !nexus_v1_title_low_mode1_sound(dm, dm_size, high, high_size,
                low, low_size, &slot)) goto done;
        if (slot < 0) {
            uint32_t message = angle_word(high + 0x20998);
            if (message & 0x8000u) message |= 0xffff0000u;
            call = (Nexus_V1_LowServiceCall){angle_long(high + 0x209a8),
                angle_long(high + 0x209a4), message};
            if (!error_call || !error_call(context, &call, high, low)) goto done;
        }
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    ok = 1;
done:
    free(low);
    free(high);
    return ok;
}

int nexus_v1_title_low_mode3_sound(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    int *slot)
{
    uint8_t packet[8] = {0, 60, 13, 0, 0, 0, 0, 0};
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(slot, sizeof(*slot), dm, dm_size) ||
        !angle_separate(slot, sizeof(*slot), high_ram, high_size) ||
        !angle_separate(slot, sizeof(*slot), low_ram, low_size) ||
        angle_long(low_ram + 0xc) != 0x0602075cU ||
        angle_long(high_ram + 0x2084c) != 0x0604a588U ||
        angle_long(high_ram + 0x4a594) != 0x06020798U ||
        angle_long(high_ram + 0x20858) != 0x0601fb3aU ||
        angle_long(high_ram + 0x1fd50) != 0x060792ecU ||
        memcmp(high_ram + 0x2075c, dm + 0x1075c, 0x14) ||
        memcmp(high_ram + 0x20798, dm + 0x10798, 0x5c) ||
        memcmp(high_ram + 0x1fb3a, dm + 0xfb3a, 0x54)) return 0;
    /* 06020798 takes the low byte of each of the five descriptor longs. */
    for (unsigned i = 0; i < 5; ++i) packet[3 + i] = low_ram[0x7fb + 4 * i];
    return angle_queue_packet(high_ram, packet, slot);
}

int nexus_v1_title_low_mode3_execute(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_LowErrorCall call, void *context)
{
    uint8_t *high = NULL, *low = NULL, second[8] = {0, 0, 4, 1};
    int ok = 0, slot;
    Nexus_V1_LowServiceCall event;
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        angle_long(high_ram + 0x20864) != 0x06024248U ||
        angle_long(high_ram + 0x243bc) != 0x060797acU ||
        angle_long(high_ram + 0x243ec) != 0x06049b58U ||
        angle_long(high_ram + 0x243f0) != 0x06079810U ||
        angle_long(high_ram + 0x243f4) != 0x06079814U ||
        angle_long(high_ram + 0x243f8) != 0x0607983cU ||
        angle_long(high_ram + 0x24400) != 0x06023cd8U ||
        memcmp(high_ram + 0x24248, dm + 0x14248, 0x30)) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto done;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!nexus_v1_title_low_mode3_prepare(low, low_size, &event) ||
        !nexus_v1_title_low_mode3_sound(dm, dm_size, high, high_size, low, low_size, &slot))
        goto done;
    /* The second packet retains the last four bytes of the stack packet. */
    for (unsigned i = 0; i < 4; ++i) second[4 + i] = low[0x7ff + 4 * i];
    if (slot < 0) {
        uint32_t message = angle_word(high + 0x20846);
        if (message & 0x8000u) message |= 0xffff0000u;
        event = (Nexus_V1_LowServiceCall){angle_long(high + 0x20860),
            angle_long(high + 0x2085c), message};
        if (!call || !call(context, &event, high, low)) goto done;
    }
    /* 060207E2 ignores the second enqueue's return value. */
    angle_queue_packet(high, second, &slot);
    if (!nexus_v1_title_event_queue_reset(dm, dm_size, high, high_size, 1)) goto done;
    if (angle_long(high + 0x4be24)) {
        event = (Nexus_V1_LowServiceCall){0x06023cd8U, 0, 0};
        if (!call || !call(context, &event, high, low)) goto done;
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    ok = 1;
done:
    free(low);
    free(high);
    return ok;
}

Nexus_V1_LowExecutionResult nexus_v1_title_low_execute(const uint8_t *dm,
    size_t dm_size, uint8_t *high_ram, size_t high_size, uint8_t *low_ram,
    size_t low_size, uint32_t index, uint32_t argument,
    Nexus_V1_LowErrorCall call, void *context, uint32_t *result)
{
    uint8_t *high = NULL, *low = NULL;
    Nexus_V1_LowDispatchCall dispatch;
    Nexus_V1_LowDispatchResult selected;
    Nexus_V1_LowExecutionResult status = NEXUS_V1_LOW_EXECUTION_UNAVAILABLE;
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(result, sizeof(*result), dm, dm_size) ||
        !angle_separate(result, sizeof(*result), high_ram, high_size) ||
        !angle_separate(result, sizeof(*result), low_ram, low_size)) return status;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto done;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    selected = nexus_v1_title_low_dispatch(low, low_size, index, argument, &dispatch);
    if (selected == NEXUS_V1_LOW_DISPATCH_UNAVAILABLE) goto done;
    if (selected == NEXUS_V1_LOW_DISPATCH_REJECTED) {
        status = NEXUS_V1_LOW_EXECUTION_REJECTED;
    } else {
        int ok;
        /* Dispatch uses the live table target. Both admitted routines ignore
         * their incoming argument. */
        if (dispatch.target == 0x002000c2U)
            ok = nexus_v1_title_low_mode1_execute(dm, dm_size, high, high_size,
                low, low_size, call, context);
        else if (dispatch.target == 0x0020017eU)
            ok = nexus_v1_title_low_mode3_execute(dm, dm_size, high, high_size,
                low, low_size, call, context);
        else goto done;
        if (!ok) goto done;
        status = NEXUS_V1_LOW_EXECUTION_DONE;
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *result = status == NEXUS_V1_LOW_EXECUTION_DONE ? 0 : UINT32_MAX;
done:
    free(low);
    free(high);
    return status;
}

static int angle_loader_header(uint32_t address)
{
    return address >= UINT32_C(0x00200000) &&
        address <= UINT32_C(0x002ffff4) && !(address & 3u);
}

int nexus_v1_title_outer_loader_reset_header(const uint8_t *dm, size_t dm_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size)
{
    uint32_t address;
    uint8_t *header;
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        angle_long(dm + 0xf578) != 0x060792acU) return 0;
    address = angle_long(high_ram + 0x792ac);
    if (!angle_loader_header(address)) return 0;
    header = low_ram + (address - 0x00200000u);
    /* 0601F53A..0601F550 leaves bytes six and seven untouched. */
    header[4] = 0x4c;
    header[5] = 0x64;
    memset(header, 0, 4);
    memset(header + 8, 0, 4);
    return 1;
}

static const unsigned title_loader_vectors[12] = {110,109,108,104,105,96,97,98,99,100,101,102};
static const unsigned title_loader_offsets[12] = {60,64,68,72,76,80,84,88,92,96,100,104};

int nexus_v1_title_system_apply(void *state,
    const Nexus_V1_TitleSystemCall *event, uint8_t *high_ram, uint8_t *low_ram)
{
    Nexus_V1_TitleSystemState *system = state;
    (void)high_ram;
    (void)low_ram;
    if (!system || !event) return 0;
    switch (event->service) {
    case 0x06000310U: /* SYS_SETSINT, Saturn System Program User's Manual 1.1 */
        if (event->arguments != 3 || event->r4 >= 128) return 0;
        system->handlers[event->r4] = event->r5;
        return 1;
    case 0x06000344U: /* SYS_CHGSCUIM, manual 2.2 */
        if (event->arguments != 3) return 0;
        system->scu_mask = (system->scu_mask & event->r4) | event->r5;
        return 1;
    case 0x06000340U: /* SYS_SETSCUIM, manual 2.1 */
        if (event->arguments != 1) return 0;
        system->scu_mask = event->r4;
        return 1;
    default:
        return 0;
    }
}

int nexus_v1_title_outer_loader_system_calls(const uint8_t *dm, size_t dm_size,
    const uint8_t *high_ram, size_t high_size,
    Nexus_V1_TitleSystemCall calls[NEXUS_V1_TITLE_LOADER_SYSTEM_CALLS])
{
    Nexus_V1_TitleSystemCall result[NEXUS_V1_TITLE_LOADER_SYSTEM_CALLS] = {{0}};
    if (high_size != 0x100000u || !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(calls, sizeof(result), dm, dm_size) ||
        !angle_separate(calls, sizeof(result), high_ram, high_size) ||
        angle_long(dm + 0xf448) != 0x06000344U ||
        angle_long(dm + 0xf450) != 0x06000310U ||
        angle_long(dm + 0xf454) != 0x0607923cU ||
        angle_long(dm + 0xf458) != 0x06000340U ||
        angle_long(dm + 0xf45c) != 0x060792a8U) return 0;
    result[0] = (Nexus_V1_TitleSystemCall){0x06000344U, UINT32_MAX, 0x0000bfffU, 3};
    /* SYS_SETSINT registrations follow the source instruction order.
     * The final handler comes through the pointer at 060792A0. */
    for (unsigned i = 0; i < 14; ++i)
        result[i + 1] = (Nexus_V1_TitleSystemCall){0x06000310U, 77U - i,
            angle_long(high_ram + 0x7923c + i * 4), 3};
    for (unsigned i = 0; i < 12; ++i)
        result[i + 15] = (Nexus_V1_TitleSystemCall){0x06000310U, title_loader_vectors[i],
            angle_long(high_ram + 0x7923c + title_loader_offsets[i]), 3};
    result[27] = (Nexus_V1_TitleSystemCall){0x06000340U,
        angle_long(high_ram + 0x792a8), 0, 1};
    memcpy(calls, result, sizeof(result));
    return 1;
}

int nexus_v1_title_outer_loader_prepare(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_TitleLoaderCall call, void *context, uint32_t *target)
{
    uint8_t *high = NULL, *low = NULL;
    uint32_t address;
    int ok = 0;
    if (!call || high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(target, sizeof(*target), dm, dm_size) ||
        !angle_separate(target, sizeof(*target), high_ram, high_size) ||
        !angle_separate(target, sizeof(*target), low_ram, low_size) ||
        angle_long(dm + 0xf46c) != 0x060792acU ||
        angle_long(dm + 0xf470) != 0x00200010U ||
        angle_long(dm + 0xf450) != 0x06000310U) return 0;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto done;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    if (!nexus_v1_title_outer_loader_copy(dm, dm_size, low, low_size, mode))
        goto done;
    address = angle_long(high + 0x792ac);
    if (!angle_loader_header(address)) goto done;
    if (angle_word(low + (address - 0x00200000u) + 4) != 0x4c64U &&
        !call(context, 0x0601f50eU, high, low)) goto done;
    if (!call(context, 0x0601f2d8U, high, low)) goto done;
    /* 0601F434 reloads the header pointer after initialization. */
    address = angle_long(high + 0x792ac);
    if (!angle_loader_header(address)) goto done;
    {
        uint8_t *header = low + (address - 0x00200000u);
        header[8] = (uint8_t)(mode >> 24);
        header[9] = (uint8_t)(mode >> 16);
        header[10] = (uint8_t)(mode >> 8);
        header[11] = (uint8_t)mode;
    }
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *target = 0x00200010u;
    ok = 1;
done:
    free(low);
    free(high);
    return ok;
}

typedef struct {
    const uint8_t *dm;
    size_t dm_size;
    Nexus_V1_TitleLoaderCall error_call;
    Nexus_V1_TitleSystemApplyCall system_call;
    void *context;
} TitleLoaderSystemBridge;

static int angle_loader_system_bridge(void *context, uint32_t address,
    uint8_t *high, uint8_t *low)
{
    TitleLoaderSystemBridge *bridge = context;
    Nexus_V1_TitleSystemCall calls[NEXUS_V1_TITLE_LOADER_SYSTEM_CALLS];
    if (address != 0x0601f2d8U)
        return bridge->error_call && bridge->error_call(bridge->context, address, high, low);
    if (!nexus_v1_title_outer_loader_system_calls(bridge->dm, bridge->dm_size,
            high, 0x100000u, calls)) return 0;
    for (unsigned i = 0; i < NEXUS_V1_TITLE_LOADER_SYSTEM_CALLS; ++i) {
        /* The source reloads each handler immediately before its call. */
        if (i >= 1 && i <= 14)
            calls[i].r5 = angle_long(high + 0x7923c + (i - 1) * 4);
        else if (i >= 15 && i <= 26)
            calls[i].r5 = angle_long(high + 0x7923c + title_loader_offsets[i - 15]);
        else if (i == 27) calls[i].r4 = angle_long(high + 0x792a8);
        if (!bridge->system_call(bridge->context, &calls[i], high, low)) return 0;
    }
    return 1;
}

int nexus_v1_title_outer_loader_prepare_system(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_TitleLoaderCall error_call,
    Nexus_V1_TitleSystemApplyCall system_call, void *context, uint32_t *target)
{
    TitleLoaderSystemBridge bridge = {dm, dm_size, error_call, system_call, context};
    if (!system_call) return 0;
    return nexus_v1_title_outer_loader_prepare(dm, dm_size, high_ram, high_size,
        low_ram, low_size, mode, angle_loader_system_bridge, &bridge, target);
}

typedef struct {
    Nexus_V1_TitleSystemState state;
    Nexus_V1_TitleLoaderCall error_call;
    void *context;
} TitleLoaderState;

static int angle_loader_state_error(void *context, uint32_t address,
    uint8_t *high, uint8_t *low)
{
    TitleLoaderState *loader = context;
    return loader->error_call &&
        loader->error_call(loader->context, address, high, low);
}

static int angle_loader_state_apply(void *context,
    const Nexus_V1_TitleSystemCall *event, uint8_t *high, uint8_t *low)
{
    TitleLoaderState *loader = context;
    return nexus_v1_title_system_apply(&loader->state, event, high, low);
}

int nexus_v1_title_outer_loader_prepare_with_state(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_TitleLoaderCall error_call, void *context,
    Nexus_V1_TitleSystemState *state, uint32_t *target)
{
    TitleLoaderState loader;
    if (!angle_separate(state, sizeof(*state), dm, dm_size) ||
        !angle_separate(state, sizeof(*state), high_ram, high_size) ||
        !angle_separate(state, sizeof(*state), low_ram, low_size) ||
        !angle_separate(state, sizeof(*state), target, sizeof(*target))) return 0;
    loader.state = *state;
    loader.error_call = error_call;
    loader.context = context;
    if (!nexus_v1_title_outer_loader_prepare_system(dm, dm_size, high_ram, high_size,
            low_ram, low_size, mode, angle_loader_state_error, angle_loader_state_apply,
            &loader, target)) return 0;
    *state = loader.state;
    return 1;
}

Nexus_V1_LowExecutionResult nexus_v1_title_outer_execute(const uint8_t *dm,
    size_t dm_size, uint8_t *high_ram, size_t high_size, uint8_t *low_ram,
    size_t low_size, uint32_t mode, uint32_t argument,
    Nexus_V1_TitleLoaderCall loader_error, Nexus_V1_LowErrorCall low_call,
    void *context, Nexus_V1_TitleSystemState *system, uint32_t *result)
{
    uint8_t *high = NULL, *low = NULL;
    Nexus_V1_TitleSystemState staged_system;
    Nexus_V1_LowExecutionResult status = NEXUS_V1_LOW_EXECUTION_UNAVAILABLE;
    uint32_t target, value;
    if (high_size != 0x100000u || low_size != 0x100000u ||
        !angle_dm_verified(dm, dm_size) ||
        !angle_separate(dm, dm_size, high_ram, high_size) ||
        !angle_separate(dm, dm_size, low_ram, low_size) ||
        !angle_separate(high_ram, high_size, low_ram, low_size) ||
        !angle_separate(system, sizeof(*system), dm, dm_size) ||
        !angle_separate(system, sizeof(*system), high_ram, high_size) ||
        !angle_separate(system, sizeof(*system), low_ram, low_size) ||
        !angle_separate(result, sizeof(*result), system, sizeof(*system)) ||
        !angle_separate(result, sizeof(*result), dm, dm_size) ||
        !angle_separate(result, sizeof(*result), high_ram, high_size) ||
        !angle_separate(result, sizeof(*result), low_ram, low_size)) return status;
    high = malloc(high_size);
    low = malloc(low_size);
    if (!high || !low) goto done;
    memcpy(high, high_ram, high_size);
    memcpy(low, low_ram, low_size);
    staged_system = *system;
    if (!nexus_v1_title_outer_loader_prepare_with_state(dm, dm_size,
            high, high_size, low, low_size, mode, loader_error, context,
            &staged_system, &target) || target != 0x00200010U) goto done;
    status = nexus_v1_title_low_execute(dm, dm_size, high, high_size, low, low_size,
        mode, argument, low_call, context, &value);
    if (status == NEXUS_V1_LOW_EXECUTION_UNAVAILABLE) goto done;
    memcpy(high_ram, high, high_size);
    memcpy(low_ram, low, low_size);
    *system = staged_system;
    *result = value;
done:
    free(low);
    free(high);
    return status;
}

int nexus_v1_title_initial_mode(const uint8_t *dm, size_t size,
    uint32_t state, uint32_t *output)
{
    if (!output || !angle_dm_verified(dm, size)) return 0;
    /* MOV.L @R2,R0; CMP/EQ #2,R0. The delayed branch selects
     * MOV #0,R4 when unequal, or MOV #3,R4 when equal. */
    if (angle_word(dm + 0x100e) != 0x6022 ||
        angle_word(dm + 0x1010) != 0x8802 ||
        angle_word(dm + 0x1012) != 0x8f02 ||
        angle_word(dm + 0x1018) != 0xe403 ||
        angle_word(dm + 0x101a) != 0xe400) return 0;
    *output = state == 2 ? 3u : 0u;
    return 1;
}

Nexus_V1_TitleEntryResult nexus_v1_title_entry_state_from_loader(
    const uint8_t *dm, size_t dm_size, const uint8_t *before, size_t before_size,
    const uint8_t *after_call, size_t after_size, uint32_t *output)
{
    uint32_t state;
    if (!output || !before || before_size < 12 || !angle_dm_verified(dm, dm_size) ||
        angle_word(dm + 0xf14c) != 0x8b12 ||
        angle_word(dm + 0xf158) != 0x8802 ||
        angle_word(dm + 0xf164) != 0x430b ||
        angle_word(dm + 0xf16a) != 0x5002 ||
        angle_long(dm + 0xf2b0) != UINT32_C(0x00200000) ||
        angle_long(dm + 0xf2b8) != UINT32_C(0x0020c004) ||
        angle_long(dm + 0xf2c4) != UINT32_C(0x06041f6c))
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    /* 0601F148..0601F152 tests the two header bytes. The invalid
     * path calls 0601F50E before returning zero. Its effects are unmodeled. */
    if (before[4] != 'L' || before[5] != 'd')
        return NEXUS_V1_TITLE_ENTRY_INVALID_HEADER_CALL;
    state = angle_long(before + 8);
    /* 0601F15C..0601F166 calls 06041F6C for state two, then
     * 0601F168..0601F16A reloads the longword through the saved pointer. */
    if (state == 2) {
        if (!after_call || after_size < 12)
            return NEXUS_V1_TITLE_ENTRY_STATE_TWO_CALL;
        state = angle_long(after_call + 8);
    }
    *output = state;
    return NEXUS_V1_TITLE_ENTRY_READY;
}

Nexus_V1_TitleEntryResult nexus_v1_title_entry_state_apply_loader(
    const uint8_t *dm, size_t dm_size, uint8_t *low_ram, size_t low_size,
    uint32_t *output)
{
    uint32_t state, length;
    Nexus_V1_TitleEntryResult result;
    if (!output || !low_ram || low_size != 0x100000U)
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    result = nexus_v1_title_entry_state_from_loader(dm, dm_size,
        low_ram, low_size, NULL, 0, &state);
    if (result == NEXUS_V1_TITLE_ENTRY_READY) {
        *output = state;
        return result;
    }
    if (result != NEXUS_V1_TITLE_ENTRY_STATE_TWO_CALL) return result;
    /* 06041F6C is a bytewise memmove. The caller passes 00204000,
     * 0020C004 and the long at 0020C000, then reloads 00200008.
     * Keep all accesses within the supplied low RAM image. */
    if (angle_long(dm + 0xf2bc) != UINT32_C(0x00204000) ||
        angle_long(dm + 0xf2c0) != UINT32_C(0x0020c000) ||
        angle_long(dm + 0x31f6c) != UINT32_C(0x3450891c) ||
        angle_long(dm + 0x31faa) != UINT32_C(0x000b6043))
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    length = angle_long(low_ram + 0xc000);
    if ((size_t)length > low_size - 0xc004U ||
        (size_t)length > low_size - 0x4000U)
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    memmove(low_ram + 0x4000, low_ram + 0xc004, length);
    *output = angle_long(low_ram + 8);
    return NEXUS_V1_TITLE_ENTRY_READY;
}

int nexus_v1_title_initial_angle(const uint8_t *dm, size_t size,
    uint32_t mode, uint16_t *output)
{
    uint16_t load;
    size_t literal;
    if (!output || mode != 0 || !angle_dm_verified(dm, size)) return 0;
    /* 060110FA MOV.W @(disp,PC),R0, followed by
     * 060110FC MOV.W R0,@(2,R13), R13 = 06064544. */
    load = angle_word(dm + 0x10fa);
    if ((load >> 8) != 0x90 || angle_word(dm + 0x10fc) != 0x81d1)
        return 0;
    literal = 0x10faU + 4U + (load & 255U) * 2U;
    if (literal + 2U > size) return 0;
    *output = angle_word(dm + literal);
    return 1;
}
