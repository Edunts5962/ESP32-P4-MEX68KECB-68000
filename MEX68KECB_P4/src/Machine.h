#ifndef MEX_MACHINE_H
#define MEX_MACHINE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    enum MexRegister
    {
        MEX_D0,
        MEX_D1,
        MEX_D2,
        MEX_D3,
        MEX_D4,
        MEX_D5,
        MEX_D6,
        MEX_D7,
        MEX_A0,
        MEX_A1,
        MEX_A2,
        MEX_A3,
        MEX_A4,
        MEX_A5,
        MEX_A6,
        MEX_A7,
        MEX_PC,
        MEX_SR,
        MEX_USP,
        MEX_SSP
    };

    int mex_init(const uint8_t *image, unsigned size, int trace_enabled);
    void mex_reset(void);
    int mex_send(unsigned value);
    int mex_receive(void);
    typedef void (*MexTapeOutput)(uint64_t cycle, int high);
    typedef int (*MexTapeInput)(uint64_t cycle);
    void mex_tape_connect(MexTapeOutput output, MexTapeInput input);
    void mex_host_attach(int attached);
    int mex_host_receive(void);
    int mex_host_send(unsigned byte);
    int mex_run(unsigned budget);
    const char *mex_fault(void);
    unsigned mex_reg(enum MexRegister reg);
    unsigned mex_last_irq(void);
    unsigned mex_pending_irq(void);
    unsigned mex_pending_input(void);
    uint64_t mex_cycles(void);
    int mex_is_stopped(void);
    const char *mex_cpu_state(void);
    const char *mex_debug_status20(void);
    void mex_pause(void);
    int mex_resume(void);
    int mex_step(int over);
    int mex_run_to(unsigned address);
    unsigned mex_run_target(void);
    int mex_stack_word(unsigned offset, unsigned *word);
    int mex_step_out_rts(void);
    /* mode 0: RTS at A7; 1: LINK A6 frame; 2: standard six-byte RTE frame. */
    int mex_step_out_target26(unsigned mode, unsigned *target, unsigned *stack);
    int mex_step_out26(unsigned mode);
    int mex_irq(unsigned level, int stop_on_entry);
    int mex_breakpoint(unsigned address);
    int mex_has_breakpoint(unsigned address);
    unsigned mex_breakpoint_count(void);
    int mex_breakpoint_at(unsigned index, unsigned *address);
    int mex_breakpoint_set(unsigned address, int enabled);
    void mex_breakpoint_clear(void);
    unsigned mex_breakpoint_hit(void); // UINT32_MAX when not stopped by a breakpoint
    enum MexWatchMode { MEX_WATCH_READ = 1, MEX_WATCH_WRITE = 2 };
    enum { MEX_WATCH_SLOTS = 4 };
    int mex_watchpoint_set(unsigned address, unsigned mode); // legacy slot 0
    int mex_watchpoint_set_slot(unsigned slot, unsigned address, unsigned mode);
    int mex_watchpoint_set_range27(unsigned slot, unsigned address, unsigned mode, unsigned width);
    unsigned mex_watchpoint_width27(unsigned slot);
    unsigned mex_watchpoint_slot_address(unsigned slot);
    unsigned mex_watchpoint_slot_mode(unsigned slot);
    unsigned mex_watchpoint_hit_slot(void);
    unsigned mex_watchpoint_hit_address(void);
    unsigned mex_watchpoint_address(void);
    unsigned mex_watchpoint_mode(void);
    unsigned mex_watchpoint_hit_mode(void);
    unsigned mex_watchpoint_hit_value(void);
    unsigned mex_watchpoint_hit_pc(void);
    enum MexConditionCompare { MEX_COND_EQ, MEX_COND_NE, MEX_COND_LT, MEX_COND_LE, MEX_COND_GT, MEX_COND_GE, MEX_COND_SLT, MEX_COND_SLE, MEX_COND_SGT, MEX_COND_SGE };
    int mex_conditional_set(unsigned address, unsigned reg, uint32_t value);
    int mex_conditional_set_ex(unsigned address, unsigned reg, unsigned comparison, uint32_t value);
    unsigned mex_conditional_compare(void);
    void mex_conditional_clear(void);
    unsigned mex_conditional_address(void);
    unsigned mex_conditional_reg(void);
    uint32_t mex_conditional_value(void);
    int mex_conditional_hit(void);
    int mex_peek(unsigned address);
    int mex_poke(unsigned address, uint8_t value);
    int mex_load(unsigned address, const uint8_t *bytes, unsigned size, unsigned entry);
    int mex_load_srecord(const uint8_t *data, const uint8_t *seen, unsigned size, unsigned entry);
    unsigned mex_disassemble(unsigned address, char out[128]);
    unsigned mex_object(unsigned address, char out[25]);
    int mex_debug_entry(unsigned address);
    int mex_restart_entry(void);
    int mex_set_debug_register(enum MexRegister reg, uint32_t value);
    typedef struct
    {
        unsigned address, opcode, next_pc, changed;
        unsigned after[MEX_SSP + 1];
        int completed;
        char object[25], instruction[128];
    } MexTraceEntry;
    /* Independent, bounded observation of one actual STEP (not a subroutine OVER). */
    #define MEX_STEP_WRITES 8
    typedef struct {
        unsigned address;
        uint8_t before, after, is_ram;
    } MexStepWrite;
    typedef struct {
        unsigned address, next_pc, changed, write_count, write_total;
        unsigned before[MEX_SSP + 1], after[MEX_SSP + 1];
        MexStepWrite writes[MEX_STEP_WRITES];
        unsigned completed;
        char instruction[128];
    } MexStepEffect;
    const MexStepEffect *mex_step_effect(void);
    void mex_trace_finish(int completed);
    int mex_trace_detail(unsigned newest, MexTraceEntry *out);
    void mex_trace_enable(int enabled);
    int mex_trace_clear(void);
    typedef struct { unsigned sequence, vector, origin, handler; } MexExceptionObservation;
    const MexExceptionObservation *mex_exception_observation(void);
    int mex_trace_enabled(void);
    unsigned mex_trace_capacity(void);
    int mex_trace_resize(unsigned count);
    /* Volatile same-program checkpoint; never serialized to SD. CPU must be stopped.
       Invalidated by reset, load or a new entry snapshot. Debug settings remain live. */
    uint32_t mex_image_generation52(void);
    void mex_note_program_change52(void);
    int mex_checkpoint_capture(void);
    int mex_checkpoint_restore(void);
    int mex_checkpoint_available(void);
    /* RC19 canonical portable checkpoint, explicit STOP, same ROM, no extensions
       or external transports. Import validates all bytes before changing machine. */
    size_t mex_checkpoint_file_size19(void);
    int mex_checkpoint_export19(uint8_t *dst, size_t size);
    int mex_checkpoint_import19(const uint8_t *src, size_t size);
    int mex_entry_available(void);
    int mex_capture_entry(void);
    int mex_capture_entry_at(unsigned address);
    unsigned mex_trace_count(void);
    int mex_trace_read(unsigned newest, unsigned *address, unsigned *opcode);

    /* Hardware analyser: actual emulator events, newest index zero. */
    enum MexHwKind { MEX_HW_START, MEX_HW_READ, MEX_HW_WRITE, MEX_HW_INPUT,
                     MEX_HW_RX, MEX_HW_TX, MEX_HW_IRQ, MEX_HW_TIMER };
    typedef struct {
        uint64_t cycle;
        uint32_t address;
        uint8_t kind, value, pins[3];
    } MexHwEvent;
    void mex_hw_capture(int enabled);
    int mex_hw_enabled(void);
    unsigned mex_hw_count(void);
    unsigned mex_hw_dropped(void);
    unsigned mex_hw_revision(void);
    int mex_hw_event(unsigned newest, MexHwEvent *out);
    unsigned mex_hw_signal_count(void);
    unsigned mex_hw_signal_dropped(void);
    int mex_hw_signal(unsigned newest, MexHwEvent *out);
    unsigned mex_hw_acia(unsigned port, unsigned field); /* control,status,RX,TX */
    unsigned mex_hw_vector(unsigned level);
    /* Independent observation: no device reads with side effects. */
    enum MexIrqSource { MEX_IRQ_MANUAL=1, MEX_IRQ_TIMER=2, MEX_IRQ_E6=4,
                        MEX_IRQ_ACIA1=8, MEX_IRQ_ACIA2=16 };
    typedef struct {
        unsigned stage, sequence, level, vector, sources, fallback;
        uint32_t pc_before, sr_before, sp_before, handler, sr_after, sp_after;
    } MexIrqObservation;
    typedef struct {
        uint32_t control, status, preload, active_preload, counter;
        uint64_t periods;
        unsigned running, irq_enabled;
    } MexTimerObservation;
    unsigned mex_irq_sources(void);
    unsigned mex_irq_line(void);
    const MexIrqObservation *mex_irq_observation(void);
    void mex_timer_observation(MexTimerObservation *out);
    int mex_hw_toggle(unsigned port, unsigned bit);
    /* Optional modules on J17 decode pages. Mapping changes require CPU pause. */
    int mex_ram_range(unsigned address, unsigned size);
    int mex_extension_set(unsigned id, int enabled);
    int mex_extension_enabled(unsigned id);
    int mex_extension_input(unsigned value);
    unsigned mex_extension_stat(unsigned field); /* read/write byte counts, last address, byte */
    void mex_set_clock(int mapped, uint32_t seconds);
    void mex_set_port_input(unsigned port, uint8_t value);
    unsigned mex_port_input_value(unsigned port);

#ifdef __cplusplus
}
#endif

#endif
