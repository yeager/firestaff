#ifndef NEXUS_V1_TITLE_INITIAL_ANGLE_H
#define NEXUS_V1_TITLE_INITIAL_ANGLE_H

#include <stddef.h>
#include <stdint.h>

/* Reproduce the mode-zero literal store at 060110FA..060110FC.
 * The caller must establish the active mode and that no later writer
 * supersedes the value before the copy at 06021092. Other modes are
 * unsupported. Failure leaves output unchanged. */
int nexus_v1_title_initial_angle(const uint8_t *dm, size_t size,
    uint32_t mode, uint16_t *output);

/* Resolve the first call's mode at 0601100C..06011074. state is the
 * live long at 0604BE2C when the source reads it. Later loop iterations
 * use a different mode-selection path. Failure leaves output unchanged. */
int nexus_v1_title_initial_mode(const uint8_t *dm, size_t size,
    uint32_t state, uint32_t *output);

/* Apply the mode-two copy at the outer loader entry 0601F3F8.
 * The following header check and hardware initialization remain separate.
 * Failure leaves the low work RAM image unchanged. */
int nexus_v1_title_outer_loader_copy(const uint8_t *dm, size_t dm_size,
    uint8_t *low_ram, size_t low_size, uint32_t mode);

/* Apply the final header stores at 0601F53A after the error handler's
 * reporting calls. The live pointer is read from high work RAM. */
int nexus_v1_title_outer_loader_reset_header(const uint8_t *dm, size_t dm_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size);

/* Install the authentic SLEV00.BIN program at 00200010. The first
 * sixteen bytes and the remaining work RAM belong to the caller. */
int nexus_v1_title_low_load_slev00(const uint8_t *slev, size_t slev_size,
    uint8_t *low_ram, size_t low_size);

/* Install the SWTCHR.BIN overlay selected by 0DMSTRT.BIN at 00200010. */
int nexus_v1_title_low_load_swtchr(const uint8_t *source, size_t source_size,
    uint8_t *low_ram, size_t low_size);

/* Apply the 0DMSTRT.BIN stores at 060100A2..060100BC before the
 * jump to 00200010. Bytes six, seven and the vector at twelve are retained. */
int nexus_v1_title_low_boot_header(const uint8_t *boot, size_t boot_size,
    uint8_t *low_ram, size_t low_size);

/* Execute the SWTCHR entry through its first nested routine and optional
 * error call. The host executes the calls on staged RAM. The next source
 * call is 00200064, returned with its arguments after successful execution. */
typedef struct {
    uint32_t target, r4, r5, r6;
} Nexus_V1_SwtchrCall;
typedef int (*Nexus_V1_SwtchrInvoke)(void *context,
    const Nexus_V1_SwtchrCall *call, uint8_t *low_ram, uint32_t *result);
int nexus_v1_title_swtchr_entry(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, uint8_t device_byte, Nexus_V1_SwtchrInvoke invoke,
    void *context, Nexus_V1_SwtchrCall *next);

/* Resume after 00200064 returns its descriptor pointer. Apply the mode
 * store, invoke the error handler if the descriptor is nonzero, and
 * return the following call to the boot image at 06010000. */
int nexus_v1_title_swtchr_resume(uint32_t mode, uint32_t descriptor,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrInvoke invoke, void *context, Nexus_V1_SwtchrCall *next);

/* Execute the 002001E6 interrupt check used by the descriptor routines.
 * status_word is the live 25890008 register. An asserted bit five invokes
 * the live error vector. The returned value is the source's R0. */
int nexus_v1_title_swtchr_irq_check(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint16_t status_word, Nexus_V1_SwtchrInvoke invoke, void *context,
    uint32_t *result);

/* Begin the 00200064 descriptor routine. Apply the interrupt check and
 * initialize the three live descriptor globals before calling 002036BC. */
int nexus_v1_title_swtchr_descriptor_begin(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t descriptor, uint32_t owner, uint16_t status_word,
    Nexus_V1_SwtchrInvoke invoke, void *context, Nexus_V1_SwtchrCall *next);

/* Resolve 002036BC through its first service call or error tail call.
 * The live descriptor table pointer is read from 0020961C. */
int nexus_v1_title_swtchr_descriptor_resolve(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrCall *next);

/* Resume 002036BC after 00205076. A negative service result tail-calls
 * 00204660 with -9. Success calls it with 0. */
int nexus_v1_title_swtchr_descriptor_resume(const uint8_t *source, size_t source_size,
    uint32_t service_result, Nexus_V1_SwtchrCall *next);

/* Execute the 00204660 status update and optional descriptor callback.
 * Both RAM images are staged. Callback arguments are R4 and R5. */
int nexus_v1_title_swtchr_status(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t requested, Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result);

/* Finish 002036BC after the status service and resolve the following
 * 0020385A call in the enclosing descriptor routine. */
int nexus_v1_title_swtchr_descriptor_finish(uint32_t service_result,
    uint32_t status_result, Nexus_V1_SwtchrCall *next);

/* Execute the 0020385A validation and free-record allocation. Resolve
 * the 00204774 call or the 00204660 error call on staged work RAM. */
int nexus_v1_title_swtchr_record_prepare(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrCall *next);

/* Initialize the allocated record at 002058EC and resolve 0020621A.
 * The offset and argument come from the preceding 00204774 call. */
int nexus_v1_title_swtchr_record_init(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t record, uint32_t offset, uint32_t argument, Nexus_V1_SwtchrCall *next);

/* Finish 00204774 after 0020621A returns. */
int nexus_v1_title_swtchr_record_finish(uint8_t *high_ram, size_t high_size,
    uint8_t *low_ram, size_t low_size, uint32_t record, uint32_t service_result,
    uint32_t *result);

typedef int (*Nexus_V1_SwtchrRamInvoke)(void *context, const Nexus_V1_SwtchrCall *call,
    uint8_t *high_ram, uint8_t *low_ram, uint32_t *result);

/* Execute the 0020385A allocation and 00204774 initialization through
 * the 0020621A service. Publish both RAM images only on success. The
 * returned call is the following status service, with the record in
 * record_result for the enclosing routine's return path. */
int nexus_v1_title_swtchr_record_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrRamInvoke invoke, void *context,
    Nexus_V1_SwtchrCall *next, uint32_t *record_result);

/* Execute 0020621A using the live source descriptor. The host executes
 * the nested service on staged RAM. A zero descriptor address
 * requires unmapped BIOS data and is currently unavailable. */
int nexus_v1_title_swtchr_service_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t destination, uint32_t descriptor, uint32_t id,
    Nexus_V1_SwtchrRamInvoke invoke, void *context, uint32_t *result);

/* Execute the record path and its 0020621A service together. The host
 * handles the remaining 002069E0 call. */
int nexus_v1_title_swtchr_record_execute_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrRamInvoke invoke, void *context,
    Nexus_V1_SwtchrCall *next, uint32_t *record_result);

/* The six-byte packet is supplied to 00207320 in place of its SH-2
 * stack pointer. Other calls receive a null packet. */
typedef int (*Nexus_V1_SwtchrObjectInvoke)(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint8_t *high_ram, uint8_t *low_ram, uint32_t *result);
int nexus_v1_title_swtchr_object_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t destination, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute the cold overlay through the descriptor and record routines.
 * The overlay must already be installed with its source header. The next
 * call is the interrupt check at 002001E6 after the null-record initializer.
 * An interrupt at the second check instead returns the 06010000 boot handoff.
 * The two status words are sampled at the respective interrupt checks.
 * The host supplies the remaining device services on staged RAM. For
 * low-RAM-only services the high-RAM argument is null. The null initializer
 * leaves its output pointers untouched. */
int nexus_v1_title_swtchr_start_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, uint8_t device_byte, uint16_t status_word, uint16_t status_after_descriptor,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next);

/* Execute the null-record branch of 00203AA6. The output pointers are never
 * written on this branch. The returned value is the final status result. */
int nexus_v1_title_swtchr_null_initialize(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result);

/* Continue after the third interrupt check at 002000BA. Frame contains the
 * two big-endian stack words at R15 and R15+4. They are preserved or updated
 * as the source uses them. The destination owner is 06010000. */
int nexus_v1_title_swtchr_start_finish(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint16_t status_word, Nexus_V1_SwtchrInvoke invoke,
    void *context, uint32_t *return_address);

/* Run the cold entry through the boot handoff at 06010000. The four status
 * samples correspond to the entry, descriptor, post-initializer and
 * continuation checks. The caller supplies the live source stack words. */
int nexus_v1_title_swtchr_start_boot(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next);

/* Cold boot with 00203504 and its work-table/device-enable path executed
 * internally. The host still supplies the device transfer and setup services. */
int nexus_v1_title_swtchr_start_boot_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, Nexus_V1_SwtchrCall *next);

/* Cold boot with the native device probe and its live first stack word. */
int nexus_v1_title_swtchr_start_boot_with_probe(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint8_t frame[8], uint32_t mode, uint8_t device_byte, const uint16_t status[4],
    uint32_t probe_stack_word, unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, Nexus_V1_SwtchrCall *next);

/* Execute the 002044C0 work-table initializer, including 00204480.
 * Count is the source R4. Only mapped work RAM is accepted. */
int nexus_v1_title_swtchr_work_initialize(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size, uint32_t count);

/* Execute the null-argument branch of 00203678 and its status service. */
int nexus_v1_title_swtchr_work_clear(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result);

/* Execute the non-null 00203678 descriptor binding and record scan. */
int nexus_v1_title_swtchr_work_bind(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, Nexus_V1_SwtchrInvoke invoke, void *context, uint32_t *result);

/* Execute 00207BFE, storing the device marker through the live SWTCHR pointer. */
int nexus_v1_title_swtchr_device_mark(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size, uint32_t marker);

/* Execute 00207C06. The host services 00207A5C until it returns a value
 * other than one. Exhausting the call budget leaves both RAM images unchanged. */
int nexus_v1_title_swtchr_device_close(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute 00205112. The first stack word is supplied by the caller.
 * The 002077E6 callback receives the eight-byte source stack packet.
 * Other callbacks receive null. The budget bounds retries and close polling. */
int nexus_v1_title_swtchr_device_probe(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, uint32_t stack_word, unsigned call_budget,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute 00206190 around the device transfer at 00206F68. */
int nexus_v1_title_swtchr_device_enable(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_SwtchrRamInvoke invoke, void *context, uint32_t *result);

/* Execute 00203504 through its 002043E0 device setup call. R4, R5 and R6
 * are the source count, work-table address and optional control address. */
int nexus_v1_title_swtchr_open(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, uint32_t *result);

int nexus_v1_title_swtchr_open_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke,
    void *context, uint32_t *result);

int nexus_v1_title_swtchr_open_with_probe(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t count, uint32_t table, uint32_t control, uint32_t probe_stack_word,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute the 002043E0 setup routing and both 00203678 branches.
 * Device operations remain host calls. */
int nexus_v1_title_swtchr_device_setup(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute the setup probe natively using its live stack word. Other device
 * operations remain host calls. */
int nexus_v1_title_swtchr_device_setup_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t control, uint32_t probe_stack_word, unsigned call_budget,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Resolve the 00207BA0 slot dispatch to its source handler. */
int nexus_v1_title_swtchr_slot_dispatch(const uint8_t *source, size_t source_size,
    const uint8_t *low_ram, size_t low_size, uint32_t index, uint32_t *target);

/* Test the live SWTCHR slot selected by 00207B28. */
int nexus_v1_title_swtchr_slot_ready(const uint8_t *source, size_t source_size,
    const uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    uint32_t index, uint32_t *result);

/* Execute 00207A5C. For 002087AA packet contains four bytes.
 * For 00207BA0 count points to the source loop's stack counter.
 * The native bridge supplies eight bytes to 00208FCC. For 00204D12
 * its result carries the byte written to the source stack.
 * Other calls receive null for both. */
typedef int (*Nexus_V1_SwtchrTickInvoke)(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint32_t *count, uint8_t *high_ram, uint8_t *low_ram, uint32_t *result);
int nexus_v1_title_swtchr_tick_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Build the source command packet for 00208A28, 00208AAA, 00208E70 or 00208E98.
 * The callback receives five or eight bytes respectively at 00208FCC.
 * The first helper also consumes R7. */
int nexus_v1_title_swtchr_command_execute(const uint8_t *source, size_t source_size,
    uint8_t *low_ram, size_t low_size, uint32_t target, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7, uint8_t *high_ram, size_t high_size,
    Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute 00208EC0. The 00203392 callback receives an eight-byte
 * command packet and two writable big-endian-value words in count.
 * The three decoded output values are returned in values. */
int nexus_v1_title_swtchr_query_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t values[3], Nexus_V1_SwtchrTickInvoke invoke,
    void *context, uint32_t *result);

/* The 00208EC0 query callback receives three writable words in count. */
int nexus_v1_title_swtchr_slot_seven(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute the 002083F4 queue handler for slot six. */
int nexus_v1_title_swtchr_slot_six(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute slot five at 002080F8 using the source loop counter. */
int nexus_v1_title_swtchr_slot_five(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute slot four at 00207FE4 using the source loop counter. */
int nexus_v1_title_swtchr_slot_four(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute slot three at 00207F56 using the source loop counter. */
int nexus_v1_title_swtchr_slot_three(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute slot two at 00207E02. The count argument is the source loop
 * counter. 00208B2E receives two writable stack words through count,
 * and 00208BA0 receives the second word through count. */
int nexus_v1_title_swtchr_slot_two(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute slot one at 00207DA0. The counter represents its source
 * stack argument and is updated only on success. */
int nexus_v1_title_swtchr_slot_one(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t *count, Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute the tick with native slot checks and status-mask testing. */
int nexus_v1_title_swtchr_tick_execute_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrTickInvoke invoke, void *context, uint32_t *result);

/* Execute 0020763E. The 002087AA call receives a four-byte zero
 * packet in place of its stack pointer. Other callbacks receive null. */
typedef int (*Nexus_V1_SwtchrPrepareInvoke)(void *context, const Nexus_V1_SwtchrCall *call,
    const uint8_t *packet, uint8_t *high_ram, uint8_t *low_ram, uint32_t *result);
int nexus_v1_title_swtchr_prepare_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrPrepareInvoke invoke, void *context, uint32_t *result);

/* Execute 00207A5C through timer expiry or a preparation error.
 * A successful preparation continues outside this function and is rejected
 * without publishing staged RAM. */
int nexus_v1_title_swtchr_tick_error_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrPrepareInvoke invoke, void *context, uint32_t *result);

/* Execute the 00208598 work-area reset through the live SWTCHR pointer. */
int nexus_v1_title_swtchr_reset(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size);

/* Execute the timer-expiry branch of 00207A5C. Other timer states
 * require the caller to handle the remaining source routine. */
int nexus_v1_title_swtchr_tick_expire(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute timer expiry with the native 00208598 reset. */
int nexus_v1_title_swtchr_tick_expire_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size, uint32_t *result);

/* Execute 00207C06. The callback runs 00207A5C on staged RAM.
 * A non-one result ends the loop. Exhausting the call budget rejects it. */
int nexus_v1_title_swtchr_flush_execute(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute the flush loop, handling timer expiry and reset natively.
 * The callback handles other 00207A5C paths. */
int nexus_v1_title_swtchr_flush_native(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    unsigned call_budget, Nexus_V1_SwtchrObjectInvoke invoke, void *context, uint32_t *result);

/* Execute the record, descriptor service and object initialization together.
 * The callback handles the remaining object services on staged RAM. */
int nexus_v1_title_swtchr_record_execute_objects(const uint8_t *source, size_t source_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t argument, Nexus_V1_SwtchrObjectInvoke invoke, void *context,
    Nexus_V1_SwtchrCall *next, uint32_t *record_result);

/* The callback handles the source error handler or hardware initialization
 * on staged RAM only. Returning zero rejects the entire transfer. */
typedef int (*Nexus_V1_TitleLoaderCall)(void *context, uint32_t address,
    uint8_t *high_ram, uint8_t *low_ram);

/* Prepare the outer loader's tail jump to 00200010. Both RAM images and
 * the target are published only after the callbacks and pointer checks.
 * The initializer may replace the header pointer at 060792AC. */
int nexus_v1_title_outer_loader_prepare(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_TitleLoaderCall call, void *context, uint32_t *target);

typedef struct {
    uint32_t service, r4, r5;
    unsigned arguments;
} Nexus_V1_TitleSystemCall;

#define NEXUS_V1_TITLE_LOADER_SYSTEM_CALLS 28

/* Resolve the ordered system services called by 0601F2D8. Service
 * addresses identify system vectors for the host to implement. Only
 * arguments marked present are defined by the source. Bit zero marks
 * R4 and bit one marks R5. */
int nexus_v1_title_outer_loader_system_calls(const uint8_t *dm, size_t dm_size,
    const uint8_t *high_ram, size_t high_size,
    Nexus_V1_TitleSystemCall calls[NEXUS_V1_TITLE_LOADER_SYSTEM_CALLS]);

typedef int (*Nexus_V1_TitleSystemApplyCall)(void *context,
    const Nexus_V1_TitleSystemCall *event, uint8_t *high_ram, uint8_t *low_ram);

/* Master SH-2 registration state. A zero handler represents the system
 * default. SCU delivery and CPU interrupt execution are owned by the host. */
typedef struct {
    uint32_t handlers[128];
    uint32_t scu_mask;
} Nexus_V1_TitleSystemState;

/* Apply one projected loader service to caller-owned staging state. */
int nexus_v1_title_system_apply(void *state,
    const Nexus_V1_TitleSystemCall *event, uint8_t *high_ram, uint8_t *low_ram);

/* Execute the loader through the ordered system services. The error
 * handler remains a separate callback. Callbacks must stage their effects
 * with the supplied RAM or arrange their own rollback on failure. */
int nexus_v1_title_outer_loader_prepare_system(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_TitleLoaderCall error_call,
    Nexus_V1_TitleSystemApplyCall system_call, void *context, uint32_t *target);

/* Publish the master registration state together with the prepared RAM.
 * The error callback has the same staging responsibilities as above. */
int nexus_v1_title_outer_loader_prepare_with_state(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    uint32_t mode, Nexus_V1_TitleLoaderCall error_call, void *context,
    Nexus_V1_TitleSystemState *state, uint32_t *target);

typedef enum {
    NEXUS_V1_LOW_DISPATCH_UNAVAILABLE = 0,
    NEXUS_V1_LOW_DISPATCH_REJECTED,
    NEXUS_V1_LOW_DISPATCH_CALL
} Nexus_V1_LowDispatchResult;

typedef struct {
    uint32_t target, argument;
} Nexus_V1_LowDispatchCall;

/* Execute the 00200010 dispatcher through its indirect call. Rejected
 * indices and empty entries still store the requested index at 002007F4.
 * The caller executes the returned target and handles its return value. */
Nexus_V1_LowDispatchResult nexus_v1_title_low_dispatch(uint8_t *low_ram,
    size_t low_size, uint32_t index, uint32_t argument, Nexus_V1_LowDispatchCall *call);

typedef struct {
    uint32_t target, r4, r5;
} Nexus_V1_LowServiceCall;

/* Prepare the source's index-three initialization before its 002004B2
 * call. The caller owns execution of that service. */
int nexus_v1_title_low_mode3_prepare(uint8_t *low_ram, size_t low_size,
    Nexus_V1_LowServiceCall *call);

/* Execute the index-three sound packet construction and queue insertion.
 * The slot is -1 when the source queue is full. */
int nexus_v1_title_low_mode3_sound(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    int *slot);

/* Prepare either of the two ordered index-one descriptor calls. Execute
 * the first call before preparing the second. */
int nexus_v1_title_low_mode1_prepare(uint8_t *low_ram, size_t low_size,
    unsigned phase, Nexus_V1_LowServiceCall *call);

/* Execute command six for the prepared descriptor. A full queue returns
 * slot -1 for the caller's source error handling. */
int nexus_v1_title_low_mode1_sound(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, const uint8_t *low_ram, size_t low_size,
    int *slot);

typedef int (*Nexus_V1_LowErrorCall)(void *context,
    const Nexus_V1_LowServiceCall *call, uint8_t *high_ram, uint8_t *low_ram);

/* Execute both index-one calls in order. A full queue invokes the source
 * error routine before continuing. Callbacks operate on staged RAM and
 * must stage any external effects. Failure leaves both images unchanged. */
int nexus_v1_title_low_mode1_execute(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_LowErrorCall error_call, void *context);

/* Execute index three, including its second packet and event queue reset.
 * The callback handles source error reporting and an enabled sound service. */
int nexus_v1_title_low_mode3_execute(const uint8_t *dm, size_t dm_size,
    uint8_t *high_ram, size_t high_size, uint8_t *low_ram, size_t low_size,
    Nexus_V1_LowErrorCall call, void *context);

typedef enum {
    NEXUS_V1_LOW_EXECUTION_UNAVAILABLE = 0,
    NEXUS_V1_LOW_EXECUTION_REJECTED,
    NEXUS_V1_LOW_EXECUTION_DONE
} Nexus_V1_LowExecutionResult;

/* Dispatch through the live low RAM table and execute the admitted
 * index-one or index-three target. A source rejection returns FFFFFFFF;
 * successful execution returns zero. Unsupported targets leave RAM and
 * the result unchanged. */
Nexus_V1_LowExecutionResult nexus_v1_title_low_execute(const uint8_t *dm,
    size_t dm_size, uint8_t *high_ram, size_t high_size, uint8_t *low_ram,
    size_t low_size, uint32_t index, uint32_t argument,
    Nexus_V1_LowErrorCall call, void *context, uint32_t *result);

/* Prepare the outer loader and execute its low RAM target in one
 * transaction. The caller supplies the live low RAM image and the R5
 * argument at the tail jump. Unsupported targets leave all state intact. */
Nexus_V1_LowExecutionResult nexus_v1_title_outer_execute(const uint8_t *dm,
    size_t dm_size, uint8_t *high_ram, size_t high_size, uint8_t *low_ram,
    size_t low_size, uint32_t mode, uint32_t argument,
    Nexus_V1_TitleLoaderCall loader_error, Nexus_V1_LowErrorCall low_call,
    void *context, Nexus_V1_TitleSystemState *system, uint32_t *result);

typedef enum {
    NEXUS_V1_TITLE_ENTRY_UNAVAILABLE = 0,
    NEXUS_V1_TITLE_ENTRY_READY,
    NEXUS_V1_TITLE_ENTRY_INVALID_HEADER_CALL,
    NEXUS_V1_TITLE_ENTRY_STATE_TWO_CALL
} Nexus_V1_TitleEntryResult;

/* Bound the loader tail call at 0601F138. The first span starts at
 * 00200000 when that routine begins. For state two, the second span
 * starts at the pointer reloaded from 060792AC after the external call.
 * The caller must establish that pointer and the call's completion.
 * An invalid header enters an unmodeled external call. Only READY
 * writes output. */
Nexus_V1_TitleEntryResult nexus_v1_title_entry_state_from_loader(
    const uint8_t *dm, size_t dm_size, const uint8_t *before, size_t before_size,
    const uint8_t *after_call, size_t after_size, uint32_t *output);

/* Execute the bounded state-two byte copy in a complete low work RAM image.
 * The caller owns the snapshot at 0601F138. Copies that cross the image
 * boundary are unavailable. Failure leaves RAM and output unchanged. */
Nexus_V1_TitleEntryResult nexus_v1_title_entry_state_apply_loader(
    const uint8_t *dm, size_t dm_size, uint8_t *low_ram, size_t low_size,
    uint32_t *output);

#endif
