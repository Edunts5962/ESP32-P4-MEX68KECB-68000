/* Motorola MEX68KECB Rev D, PC serial prototype.
 * The host calls this single-machine interface from one thread.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Machine.h"
#include "musashi/m68k.h"
#ifdef ARDUINO_ARCH_ESP32
#include <esp_heap_caps.h>
#endif

enum
{
    RAM_SIZE = 0x8000,
    ROM_BASE = 0x8000,
    ROM_SIZE = 0x4000,
    ADDRESS_MASK = 0xffffff,
    IO_BASE = 0x10000,
    IO_END = 0x1ffff,
    FIFO_SIZE = 4096,
    CPU_HZ = 4000000,
    BAUD = 9600,
    FRAME_CYCLES = (CPU_HZ * 10 + BAUD - 1) / BAUD,
    SLICE_CYCLES = 512,
    RDRF = 0x01,
    TDRE = 0x02,
    ACIA_IRQ = 0x80
};

typedef struct
{
    uint8_t bytes[FIFO_SIZE];
    unsigned read;
    unsigned count;
} Fifo;

typedef struct
{
    uint8_t control;
    uint8_t rx_data;
    uint8_t tx_data;
    int rx_full;
    int tx_busy;
    uint64_t tx_due;
} Acia;

#ifdef ARDUINO_ARCH_ESP32
/* RC39: emulated memory is CPU-only. Keep 48 KiB out of internal DMA SRAM. */
static uint8_t *ram;
static uint8_t *rom;
static int ensure_machine_memory39(void)
{
    if (ram && rom) return 1;
    uint8_t *new_ram = heap_caps_malloc(RAM_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    uint8_t *new_rom = heap_caps_malloc(ROM_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!new_ram || !new_rom) {
        free(new_ram);
        free(new_rom);
        return 0;
    }
    ram = new_ram;
    rom = new_rom;
    return 1;
}
#else
static uint8_t ram[RAM_SIZE];
static uint8_t rom[ROM_SIZE];
#endif
static uint8_t pit[32];
static Acia serial[2];
static Fifo input;
static Fifo output;
static Fifo host_output;
static int host_attached;
static uint64_t cycles;
static int executing;
static uint64_t timer_started;
static uint32_t timer_initial, timer_latched;
static uint64_t timer_period_seen;
static MexTapeOutput tape_output;
static MexTapeInput tape_input;

static uint64_t io_cycle(void)
{
    return cycles + (executing ? (unsigned)m68k_cycles_run() : 0);
}

static uint32_t timer_count(void)
{
    if (!(pit[16] & 1) || (pit[16] & 6))
        return timer_latched;
    uint64_t ticks = (io_cycle() - timer_started) / 32;
    if (!ticks) return timer_latched; /* first prescaled tick loads CPR */
    --ticks;
    if ((pit[16] & 0x10) && ticks > timer_initial)
        return 0xffffffu - ((ticks - timer_initial - 1u) % 0x1000000u);
    return timer_initial - (ticks % (timer_initial + 1u));
}

void mex_tape_connect(MexTapeOutput output_callback, MexTapeInput input_callback)
{
    tape_output = output_callback;
    tape_input = input_callback;
}
static uint64_t rx_due;
static int active;
/* RC52: identify a successful program installation, independent of PC/name. */
static uint32_t image_generation52;
uint32_t mex_image_generation52(void) { return image_generation52; }
void mex_note_program_change52(void) { ++image_generation52; }
static int bus_fault;
static unsigned pending_irq;
static unsigned irq_wait_ack;
static unsigned last_irq;
static MexIrqObservation irq_observation;
static MexExceptionObservation exception_observation;

const MexExceptionObservation *mex_exception_observation(void)
{
    return &exception_observation;
}

/* Observation only: called by the existing exception vector jump. */
void mex_exception_entered(unsigned vector, unsigned origin, unsigned handler)
{
    if (bus_fault) return;
    ++exception_observation.sequence;
    exception_observation.vector = vector;
    exception_observation.origin = origin;
    exception_observation.handler = handler;
}


const MexIrqObservation *mex_irq_observation(void)
{
    return &irq_observation;
}
static int stop_on_irq;
static int irq_entry;
static int stopped;
static int step_remaining = -1;
static unsigned bypass = UINT32_MAX;
static unsigned over_address = UINT32_MAX;
static unsigned over_sp;
static enum MexRegister over_stack_reg = MEX_A7;
static unsigned over_supervisor = 2; /* 2 means no mode check */
static unsigned run_target = UINT32_MAX;
/* Debugger command metadata only; not part of the emulated CPU or checkpoint. */
static const char *debug_mode20 = "RUN";
static const char *debug_reason20 = "RESET";
static unsigned breakpoints[12];
static unsigned bp_count;
static unsigned bp_hit = UINT32_MAX;
static unsigned wp_addresses[MEX_WATCH_SLOTS], wp_modes[MEX_WATCH_SLOTS];
static unsigned wp_widths27[MEX_WATCH_SLOTS];
static unsigned wp_mode; /* aggregate mask: fast path when all slots are disabled */
static unsigned wp_hit_mode, wp_hit_value, wp_hit_pc, wp_hit_address, wp_hit_slot;
static unsigned cond_address = UINT32_MAX, cond_reg, cond_compare;
static uint32_t cond_value;
static int cond_hit;

static void clear_debug_hits(void)
{
    debug_reason20 = "STOP";
    wp_hit_mode = wp_hit_value = 0;
    wp_hit_pc = wp_hit_address = wp_hit_slot = UINT32_MAX;
    cond_hit = 0;
}
static uint8_t port_input[3];
static int clock_mapped;
/* E1: optional 64 KiB SRAM on the documented user decode page.
 * E6: illustrative 8-bit board, not a historically sold Motorola module. */
#define E1_BASE 0x020000u
#define E1_SIZE 0x10000u
#define E6_BASE 0x030000u
static uint8_t *e1_ram, *saved_e1;
static int e1_enabled, e6_enabled;
static uint8_t e6_input, e6_output, e6_control, e6_pending;
static uint32_t e1_reads, e1_writes, e1_last;
static uint8_t e1_value;

static uint8_t *extension_alloc(void)
{
#ifdef ARDUINO_ARCH_ESP32
    uint8_t *p = (uint8_t *)heap_caps_malloc(E1_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (p) return p;
#endif
    return (uint8_t *)malloc(E1_SIZE);
}
static int e1_contains(unsigned address)
{
    return e1_enabled && address >= E1_BASE && address - E1_BASE < E1_SIZE;
}
static int e6_contains(unsigned address)
{
    return e6_enabled && address >= E6_BASE && address - E6_BASE < 6u;
}
int mex_ram_range(unsigned address, unsigned size)
{
    if (!size) return 0;
    if (address >= 8 && address < RAM_SIZE) return size <= RAM_SIZE - address;
    return e1_contains(address) && size <= E1_SIZE - (address - E1_BASE);
}
int mex_extension_enabled(unsigned id)
{
    return id == 1 ? e1_enabled : id == 6 ? e6_enabled : 0;
}
unsigned mex_extension_stat(unsigned field)
{
    switch (field) {
    case 0: return e1_reads;
    case 1: return e1_writes;
    case 2: return e1_last;
    case 3: return e1_value;
    default: return 0;
    }
}
static unsigned e6_read(unsigned address)
{
    switch (address - E6_BASE) {
    case 1: return e6_input;
    case 3: return e6_output;
    case 5: return e6_control | e6_pending;
    default: return 0xff; /* unused upper lane */
    }
}

#define HW_CAPACITY 128
static MexHwEvent hw_events[HW_CAPACITY];
static unsigned hw_head, hw_count, hw_dropped, hw_revision;
/* Independent journal: pin changes and important peripheral events survive polling. */
static MexHwEvent hw_signals[HW_CAPACITY];
static unsigned hw_signal_head, hw_signal_count, hw_signal_dropped;
static int hw_enabled;
static const unsigned hw_port_index[3] = {8, 9, 12};

static unsigned pin_value(unsigned port)
{
    uint8_t direction = pit[2 + port];
    return (pit[hw_port_index[port]] & direction) | (port_input[port] & (uint8_t)~direction);
}

static void hw_record(unsigned kind, unsigned address, unsigned value)
{
    if (!hw_enabled) return;
    MexHwEvent *event = &hw_events[hw_head];
    event->cycle = io_cycle();
    event->address = address;
    event->kind = (uint8_t)kind;
    event->value = (uint8_t)value;
    for (unsigned port = 0; port < 3; ++port) event->pins[port] = pin_value(port);
    int significant = kind == MEX_HW_START || kind >= MEX_HW_RX ||
                      (e6_contains(address) && (kind == MEX_HW_WRITE || kind == MEX_HW_INPUT));
    if (hw_signal_count) {
        const MexHwEvent *previous = &hw_signals[(hw_signal_head + HW_CAPACITY - 1) % HW_CAPACITY];
        significant |= memcmp(previous->pins, event->pins, sizeof event->pins) != 0;
    }
    if (significant) {
        hw_signals[hw_signal_head] = *event;
        hw_signal_head = (hw_signal_head + 1) % HW_CAPACITY;
        if (hw_signal_count < HW_CAPACITY) ++hw_signal_count;
        else ++hw_signal_dropped;
    }
    hw_head = (hw_head + 1) % HW_CAPACITY;
    if (hw_count < HW_CAPACITY) ++hw_count;
    else ++hw_dropped;
    ++hw_revision;
}

int mex_extension_set(unsigned id, int enabled)
{
    if (!active || !stopped || bus_fault || (id != 1 && id != 6)) return 0;
    enabled = enabled != 0;
    if (id == 1) {
        if (!enabled && e1_contains(m68k_get_reg(NULL, M68K_REG_PC))) return 0;
        if (enabled && !e1_ram) {
            e1_ram = extension_alloc();
            if (!e1_ram) return 0;
            memset(e1_ram, 0, E1_SIZE);
        }
        e1_enabled = enabled;
    } else {
        if (e6_enabled != enabled) e6_input = e6_output = e6_control = e6_pending = 0;
        e6_enabled = enabled;
    }
    return 1;
}
int mex_extension_input(unsigned value)
{
    if (!active || bus_fault || !e6_enabled || value > 255) return 0;
    if (e6_input != value) {
        e6_input = (uint8_t)value;
        e6_pending = 1;
        hw_record(MEX_HW_INPUT, E6_BASE + 1, value);
    }
    return 1;
}
void mex_hw_capture(int enabled)
{
    hw_enabled = enabled != 0;
    if (hw_enabled) {
        hw_head = hw_count = hw_dropped = 0;
        hw_signal_head = hw_signal_count = hw_signal_dropped = 0;
        hw_record(MEX_HW_START, 0, 0);
    }
    ++hw_revision;
}
int mex_hw_enabled(void) { return hw_enabled; }
unsigned mex_hw_count(void) { return hw_count; }
unsigned mex_hw_dropped(void) { return hw_dropped; }
unsigned mex_hw_revision(void) { return hw_revision; }
int mex_hw_event(unsigned newest, MexHwEvent *out)
{
    if (!out || newest >= hw_count) return 0;
    *out = hw_events[(hw_head + HW_CAPACITY - 1 - newest) % HW_CAPACITY];
    return 1;
}
unsigned mex_hw_signal_count(void) { return hw_signal_count; }
unsigned mex_hw_signal_dropped(void) { return hw_signal_dropped; }
int mex_hw_signal(unsigned newest, MexHwEvent *out)
{
    if (!out || newest >= hw_signal_count) return 0;
    *out = hw_signals[(hw_signal_head + HW_CAPACITY - 1 - newest) % HW_CAPACITY];
    return 1;
}

static uint32_t clock_seconds;
static int trace;
#define HISTORY_SIZE 64
static MexTraceEntry history_default[HISTORY_SIZE];
static MexTraceEntry *history = history_default;
static unsigned history_capacity = HISTORY_SIZE;
static unsigned trace_before[MEX_SSP + 1];
static int trace_pending;
static MexStepEffect step_effect;
static int effect_pending, effect_valid;

const MexStepEffect *mex_step_effect(void)
{
    return stopped && effect_valid ? &step_effect : NULL;
}

static void clear_step_effect(void)
{
    effect_pending = effect_valid = 0;
}

static void step_write(unsigned address, unsigned before, unsigned after, int is_ram)
{
    if (!effect_pending) return;
    if (step_effect.write_count < MEX_STEP_WRITES)
    {
        MexStepWrite *w = &step_effect.writes[step_effect.write_count++];
        w->address = address;
        w->before = (uint8_t)before;
        w->after = (uint8_t)after;
        w->is_ram = is_ram != 0;
    }
    ++step_effect.write_total;
}
extern unsigned mex_core_stop_flags(void);
extern void mex_core_clear_stop(void);
static unsigned history_head, history_count;
static int history_enabled;
static uint8_t *saved_ram;
static void *saved_context;
static struct
{
    uint8_t pit[32], ports[3];
    Acia serial[2];
    Fifo input, output, host_output;
    uint64_t cycles, rx_due, timer_started, timer_period_seen;
    uint32_t timer_initial, timer_latched, clock_seconds;
    int clock_mapped, host_attached;
    int e1_enabled, e6_enabled;
    uint8_t e6_input, e6_output, e6_control, e6_pending;
    uint32_t e1_reads, e1_writes, e1_last;
    uint8_t e1_value;
} saved_io;
static int saved_valid;
/* Separate from the replay-from-entry image. Raw Musashi context contains
   process-local pointers: never serialize it or reuse it across boots. */
typedef struct {
    uint8_t ram[RAM_SIZE], pit[32], ports[3];
    Acia serial[2];
    Fifo input, output, host_output;
    uint64_t cycles, rx_due, timer_started, timer_period_seen;
    uint32_t timer_initial, timer_latched, clock_seconds;
    int clock_mapped, stop_on_irq, irq_entry;
    unsigned pending_irq, irq_wait_ack, last_irq;
    MexIrqObservation irq;
    MexExceptionObservation exception;
} MexCheckpoint17;
static MexCheckpoint17 *checkpoint17;
static void *checkpoint_context17;
static int checkpoint_valid17;

static void checkpoint_clear17(void) {
    checkpoint_valid17=0;
    free(checkpoint17); checkpoint17=NULL;
    free(checkpoint_context17); checkpoint_context17=NULL;
}



static char fault_message[128];

static int fifo_push(Fifo *fifo, uint8_t byte)
{
    if (fifo->count == FIFO_SIZE)
    {
        return 0;
    }
    fifo->bytes[(fifo->read + fifo->count) % FIFO_SIZE] = byte;
    ++fifo->count;
    return 1;
}

static int fifo_pop(Fifo *fifo)
{
    if (fifo->count == 0)
    {
        return -1;
    }
    int byte = fifo->bytes[fifo->read];
    fifo->read = (fifo->read + 1) % FIFO_SIZE;
    --fifo->count;
    return byte;
}

void mex_host_attach(int attached)
{
    host_attached = !!attached;
    if (!host_attached) host_output.count = 0;
}

int mex_host_receive(void)
{
    host_attached = 1;
    return fifo_pop(&host_output);
}

int mex_host_send(unsigned byte)
{
    if (serial[1].rx_full)
        return 0;
    serial[1].rx_data = byte;
    serial[1].rx_full = 1;
    hw_record(MEX_HW_RX, 0x10043, byte);
    return 1;
}

static unsigned function_code;

static void set_function_code(unsigned value)
{
    function_code = value;
}

void mex_double_fault(void)
{
    bus_fault = 1;
    snprintf(fault_message, sizeof fault_message, "Double bus fault: HALT / RESET");
}

static void signal_bus_fault(unsigned address, unsigned width, const char *operation)
{
    if (bus_fault)
    {
        return;
    }
    if (executing)
        mex_raise_bus_error(address, operation[0] == 'r', function_code);
    bus_fault = 1;
    snprintf(fault_message, sizeof fault_message, "%s.%u $%06X (PC $%06X, IR $%04X)", operation,
             width, address, m68k_get_reg(NULL, M68K_REG_PPC) & ADDRESS_MASK,
             m68k_get_reg(NULL, M68K_REG_IR) & 0xffff);
    /* Outside an active CPU time slice there is no execution context to unwind. */
    m68k_end_timeslice();
}

static unsigned acia_status(const Acia *port)
{
    unsigned status = (port->rx_full ? RDRF : 0) | (port->tx_busy ? 0 : TDRE);
    if ((port->rx_full && (port->control & 0x80)) ||
        (!port->tx_busy && (port->control & 0x60) == 0x20))
    {
        status |= ACIA_IRQ;
    }
    return status;
}

static unsigned acia_read(unsigned offset)
{
    Acia *port = &serial[offset & 1];
    if ((offset & 2) == 0)
    {
        return acia_status(port);
    }
    port->rx_full = 0;
    return port->rx_data;
}

static void acia_write(unsigned offset, uint8_t value)
{
    unsigned port_index = offset & 1;
    Acia *port = &serial[port_index];
    if ((offset & 2) == 0)
    {
        if (trace)
        {
            fprintf(stderr, "[ACIA%u] control $%02X\n", port_index + 1, value);
        }
        if ((value & 3) == 3)
        {
            memset(port, 0, sizeof *port);
        }
        else
        {
            port->control = value;
        }
        return;
    }
    if (!port->tx_busy)
    {
        port->tx_data = value;
        port->tx_busy = 1;
        port->tx_due = cycles + FRAME_CYCLES;
    }
}

static void service_serial(void)
{
    if (cycles >= rx_due && !serial[0].rx_full && input.count)
    {
        serial[0].rx_data = (uint8_t)fifo_pop(&input);
        serial[0].rx_full = 1;
        rx_due = cycles + FRAME_CYCLES;
        hw_record(MEX_HW_RX, 0x10042, serial[0].rx_data);
    }

    Acia *terminal = &serial[0];
    if (terminal->tx_busy && cycles >= terminal->tx_due && fifo_push(&output, terminal->tx_data))
    {
        terminal->tx_busy = 0;
        hw_record(MEX_HW_TX, 0x10042, terminal->tx_data);
    }

    Acia *host = &serial[1];
    if (host->tx_busy && cycles >= host->tx_due &&
        (!host_attached || fifo_push(&host_output, host->tx_data)))
    {
        host->tx_busy = 0;
        hw_record(MEX_HW_TX, 0x10043, host->tx_data);
    }
}

static void service_timer(void)
{
    if (!(pit[16] & 1) || (pit[16] & 6)) return;
    uint64_t ticks = (io_cycle() - timer_started) / 32ULL;
    uint64_t first = timer_initial + 1u;
    uint64_t repeat = (pit[16] & 0x10) ? 0x1000000u : first;
    uint64_t period = ticks < first ? 0 : 1 + (ticks - first) / repeat;
    if (period > timer_period_seen) {
        timer_period_seen = period;
        if (!(pit[26] & 1)) {
            pit[26] |= 1;
            hw_record(MEX_HW_TIMER, 0x10035, pit[26]);
        }
    }
}

static unsigned io_read_mode(unsigned address, int observe)
{
    unsigned offset = address & 0x7f;
    if (offset & 0x40)
    {
        return acia_read(offset);
    }
    /* Only LDS connects to the PI/T. The unused UDS lane reads high. */
    if (!(offset & 1))
    {
        return 0xff;
    }
    unsigned index = offset >> 1;
    if (index == 12 && tape_input && !observe)
        port_input[2] = (port_input[2] & 0xfe) | (tape_input(io_cycle()) != 0);
    if (index >= 23 && index <= 25)
        return (timer_count() >> ((25 - index) * 8)) & 255;
    if (index == 26 && !observe) service_timer();
    if (index == 10 || index == 11) return pin_value(index - 10);
    if (index == 14 || index == 15 || index == 18 || index == 22 || index >= 27) return 0;
    unsigned port = index == 8 ? 0 : index == 9 ? 1 : index == 12 ? 2 : 3;
    if (port < 3)
    {
        return pin_value(port);
    }
    return pit[index];
}

static unsigned io_read(unsigned address)
{
    unsigned value = io_read_mode(address, 0);
    unsigned offset = address & 0x7f;
    if ((offset & 0x40) || (offset & 1)) hw_record(MEX_HW_READ, address, value);
    return value;
}

static void io_write(unsigned address, uint8_t value)
{
    unsigned offset = address & 0x7f;
    if (offset & 0x40)
    {
        acia_write(offset, value);
    }
    else if (offset & 1)
    {
        unsigned index = offset >> 1;
        service_timer();
        if (index == 26) {
            pit[26] &= (uint8_t)~(value & 1);
            hw_record(MEX_HW_WRITE, address, value);
            return;
        }
        if (index == 16 && ((value ^ pit[16]) & 1))
        {
            if (value & 1)
            {
                timer_started = io_cycle();
                timer_period_seen = 0;
                timer_initial = ((uint32_t)pit[19] << 16) | (pit[20] << 8) | pit[21];
                pit[26] &= ~1;
            }
            else {
                timer_latched = timer_count();
                pit[26] &= (uint8_t)~1;
            }
        }
        if (index == 12 && tape_output && (pit[4] & 2) && ((value ^ pit[12]) & 2))
            tape_output(io_cycle(), (value & 2) != 0);
        /* Counter and alternate input registers are read-only. */
        if ((index >= 23 && index <= 25) || index == 10 || index == 11 ||
            index == 14 || index == 15 || index == 18 || index == 22 || index >= 27) {
            hw_record(MEX_HW_WRITE, address, value);
            return;
        }
        if (index == 16) value &= (uint8_t)~8;
        pit[index] = value;
        if (trace)
        {
            fprintf(stderr, "[PI/T] $%06X <- $%02X\n", address, value);
        }
    }
    if ((offset & 0x40) || (offset & 1)) hw_record(MEX_HW_WRITE, address, value);
}

/* Only actual CPU data-space accesses, not debugger peeks or opcode fetches. */
static void record_watch(unsigned address, unsigned mode, unsigned value)
{
    if (!executing || wp_hit_mode || !(wp_mode & mode) ||
        (function_code != 1 && function_code != 5)) return;
    unsigned slot;
    for (slot = 0; slot < MEX_WATCH_SLOTS; ++slot)
        if ((wp_modes[slot] & mode) && address >= wp_addresses[slot] &&
            address - wp_addresses[slot] < wp_widths27[slot]) break;
    if (slot == MEX_WATCH_SLOTS) return;
    wp_hit_slot = slot;
    wp_hit_address = address;
    wp_hit_mode = mode;
    wp_hit_value = value & 0xff;
    wp_hit_pc = m68k_get_reg(NULL, M68K_REG_PPC) & ADDRESS_MASK;
    m68k_end_timeslice();
}

static unsigned read_bus_byte(unsigned int address)
{
    address &= ADDRESS_MASK;
    if (bus_fault)
    {
        return 0xff;
    }
    if (address < 8)
    {
        return rom[address];
    }
    if (address < RAM_SIZE)
    {
        return ram[address];
    }
    if (address < ROM_BASE + ROM_SIZE)
    {
        return rom[address - ROM_BASE];
    }
    if (address >= IO_BASE && address <= IO_END)
    {
        return io_read(address);
    }
    if (e1_contains(address)) {
        ++e1_reads;
        e1_last = address;
        return e1_value = e1_ram[address - E1_BASE];
    }
    if (e6_contains(address)) {
        unsigned value = e6_read(address);
        if (address & 1) hw_record(MEX_HW_READ, address, value);
        return value;
    }
    if (clock_mapped && address >= 0x40000 && address < 0x40004)
    {
        return (clock_seconds >> (24 - 8 * (address - 0x40000))) & 0xff;
    }
    signal_bus_fault(address, 8, "read");
    return 0xff;
}

unsigned int m68k_read_memory_8(unsigned int address)
{
    unsigned value = read_bus_byte(address);
    if (!bus_fault && wp_mode) record_watch(address & ADDRESS_MASK, MEX_WATCH_READ, value);
    return value;
}

unsigned int m68k_read_memory_16(unsigned int address)
{
    address &= ADDRESS_MASK;
    if (address >= ROM_BASE + ROM_SIZE && (address < IO_BASE || address > IO_END) &&
        !e1_contains(address) && !e6_contains(address) &&
        !(clock_mapped && address >= 0x40000 && address < 0x40004))
    {
        signal_bus_fault(address, 16, "read");
        return 0xffff;
    }
    unsigned high = m68k_read_memory_8(address);
    return (high << 8) | m68k_read_memory_8(address + 1);
}

unsigned int m68k_read_memory_32(unsigned int address)
{
    unsigned high = m68k_read_memory_16(address);
    return (high << 16) | m68k_read_memory_16(address + 2);
}

void m68k_write_memory_8(unsigned int address, unsigned int value)
{
    address &= ADDRESS_MASK;
    if (bus_fault)
    {
        return;
    }
    if (address >= 8 && address < RAM_SIZE)
    {
        step_write(address, ram[address], value, 1);
        ram[address] = (uint8_t)value;
    }
    else if (address >= IO_BASE && address <= IO_END)
    {
        io_write(address, (uint8_t)value);
        step_write(address, 0, value, 0);
    }
    else if (e1_contains(address)) {
        ++e1_writes;
        e1_last = address;
        step_write(address, e1_ram[address - E1_BASE], value, 1);
        e1_ram[address - E1_BASE] = e1_value = (uint8_t)value;
    }
    else if (e6_contains(address)) {
        if (address == E6_BASE + 3) e6_output = (uint8_t)value;
        if (address == E6_BASE + 5) {
            e6_control = value & 2;
            if (value & 1) e6_pending = 0;
            /* Re-evaluate the level-sensitive IRQ line before the next instruction. */
            if (executing) m68k_end_timeslice();
        }
        if (address & 1) hw_record(MEX_HW_WRITE, address, value);
        step_write(address, 0, value, 0);
    }
    else
    {
        signal_bus_fault(address, 8, "write");
        return;
    }
    if (wp_mode) record_watch(address, MEX_WATCH_WRITE, value);
}

void m68k_write_memory_16(unsigned int address, unsigned int value)
{
    address &= ADDRESS_MASK;
    if (address < 8 || (address >= RAM_SIZE && (address < IO_BASE || address > IO_END) &&
                        !e1_contains(address) && !e6_contains(address)))
    {
        signal_bus_fault(address, 16, "write");
        return;
    }
    m68k_write_memory_8(address, value >> 8);
    m68k_write_memory_8(address + 1, value);
}

void m68k_write_memory_32(unsigned int address, unsigned int value)
{
    m68k_write_memory_16(address, value >> 16);
    m68k_write_memory_16(address + 2, value);
}

void m68k_write_memory_32_pd(unsigned int address, unsigned int value)
{
    /* A predecrement long store presents the lower word on the bus first. */
    m68k_write_memory_16(address + 2, value);
    m68k_write_memory_16(address, value >> 16);
}

static void reset_pit(void)
{
    timer_initial = timer_latched = 0;
    timer_period_seen = 0;
    memset(pit, 0, sizeof pit);
    pit[5] = 0x0f;
    pit[17] = 0x0f;
}

unsigned mex_hw_acia(unsigned port, unsigned field)
{
    if (port >= 2) return 0;
    const Acia *a = &serial[port];
    switch (field) {
    case 0: return a->control;
    case 1: return acia_status(a);
    case 2: return a->rx_data;
    case 3: return a->tx_data;
    default: return 0;
    }
}

unsigned mex_hw_vector(unsigned level)
{
    if (level < 1 || level > 7) return 0;
    if (level == 2) return pit[17];
    if (level == 3) return pit[5] & 0xfc;
    return 24 + level;
}

unsigned mex_irq_sources(void)
{
    unsigned sources = pending_irq ? MEX_IRQ_MANUAL : 0;
    if (e6_enabled && e6_pending && e6_control) sources |= MEX_IRQ_E6;
    if ((pit[16] & 0xe6) == 0xa0 && (pit[26] & 1)) sources |= MEX_IRQ_TIMER;
    if (acia_status(&serial[0]) & ACIA_IRQ) sources |= MEX_IRQ_ACIA1;
    if (acia_status(&serial[1]) & ACIA_IRQ) sources |= MEX_IRQ_ACIA2;
    return sources;
}

unsigned mex_irq_line(void)
{
    const unsigned sources = mex_irq_sources();
    unsigned level = pending_irq;
    if ((sources & MEX_IRQ_TIMER) && level < 2) level = 2;
    if ((sources & MEX_IRQ_E6) && level < 4) level = 4;
    if ((sources & MEX_IRQ_ACIA1) && level < 5) level = 5;
    if ((sources & MEX_IRQ_ACIA2) && level < 6) level = 6;
    return level;
}

void mex_timer_observation(MexTimerObservation *out)
{
    if (!out) return;
    out->control = pit[16];
    out->status = pit[26];
    out->preload = ((uint32_t)pit[19] << 16) | (pit[20] << 8) | pit[21];
    out->active_preload = timer_initial;
    out->counter = timer_count();
    out->periods = timer_period_seen;
    out->running = (pit[16] & 1) && !(pit[16] & 6);
    out->irq_enabled = (pit[16] & 0xe6) == 0xa0;
}

/* Called only after the core has stacked the exception frame and jumped. */
void mex_irq_entered(unsigned vector, unsigned fallback)
{
    if (irq_observation.stage != 1 || bus_fault || (mex_core_stop_flags() & 2)) return;
    irq_observation.vector = vector;
    irq_observation.fallback = fallback;
    irq_observation.handler = mex_reg(MEX_PC);
    irq_observation.sr_after = mex_reg(MEX_SR);
    irq_observation.sp_after = mex_reg(MEX_A7);
    irq_observation.stage = 2;
}

static int acknowledge_irq(int level)
{
    const unsigned sequence = irq_observation.sequence + 1;
    memset(&irq_observation, 0, sizeof irq_observation);
    irq_observation.sequence = sequence;
    irq_observation.stage = 1;
    irq_observation.level = (unsigned)level;
    irq_observation.vector = mex_hw_vector(level);
    irq_observation.sources = mex_irq_sources();
    irq_observation.pc_before = mex_reg(MEX_PC);
    irq_observation.sr_before = mex_reg(MEX_SR);
    irq_observation.sp_before = mex_reg(MEX_A7);
    last_irq = (unsigned)level;
    hw_record(MEX_HW_IRQ, level, mex_hw_vector(level));
    if ((unsigned)level == irq_wait_ack)
    {
        pending_irq = 0;
        irq_wait_ack = 0;
        irq_entry = stop_on_irq;
        stop_on_irq = 0;
    }
    if (level == 2)
    {
        return pit[17];
    }
    if (level == 3)
    {
        return pit[5] & 0xfc;
    }
    return M68K_INT_ACK_AUTOVECTOR;
}

void mex_reset(void)
{
    if (!active)
    {
        return;
    }
    mex_note_program_change52();
    checkpoint_clear17();
    reset_pit();
    e6_input = e6_output = e6_control = e6_pending = 0;
    e1_reads = e1_writes = e1_last = e1_value = 0;
    mex_hw_capture(0);
    hw_head = hw_count = hw_dropped = 0;
    hw_signal_head = hw_signal_count = hw_signal_dropped = 0;
    memset(serial, 0, sizeof serial);
    input.count = output.count = host_output.count = 0;
    rx_due = cycles;
    pending_irq = irq_wait_ack = last_irq = 0;
    memset(&irq_observation, 0, sizeof irq_observation);
    memset(&exception_observation, 0, sizeof exception_observation);
    stop_on_irq = irq_entry = stopped = 0;
    step_remaining = -1;
    bypass = over_address = bp_hit = run_target = UINT32_MAX;
    clear_debug_hits();
    bus_fault = 0;
    fault_message[0] = '\0';

    history_head = history_count = 0;
    trace_pending = 0;
    clear_step_effect();
    history_enabled = 0;
    saved_valid = 0;
    free(saved_ram);
    saved_ram = NULL;
    free(saved_e1);
    saved_e1 = NULL;
    free(saved_context);
    saved_context = NULL;
    m68k_pulse_reset();
    debug_mode20 = "RUN";
    debug_reason20 = "RESET";
    if (trace)
    {
        fprintf(stderr, "[RESET] SSP $%08X, PC $%08X, SR $%04X\n", m68k_get_reg(NULL, M68K_REG_ISP),
                m68k_get_reg(NULL, M68K_REG_PC), m68k_get_reg(NULL, M68K_REG_SR));
    }
}

int mex_init(const uint8_t *image, unsigned size, int trace_enabled)
{
    static const uint8_t reset_vectors[] = {0, 0, 4, 0x44, 0, 0, 0x81, 0x46};
    if (!image || size != ROM_SIZE || memcmp(image, reset_vectors, sizeof reset_vectors))
    {
        return 0;
    }
#ifdef ARDUINO_ARCH_ESP32
    if (!ensure_machine_memory39()) return 0;
#endif
    free(e1_ram);
    e1_ram = NULL;
    e1_enabled = e6_enabled = 0;
    memcpy(rom, image, ROM_SIZE);
    memset(ram, 0, RAM_SIZE);
    memset(serial, 0, sizeof serial);
    memset(&input, 0, sizeof input);
    memset(&output, 0, sizeof output);
    cycles = 0;
    bp_count = 0;
    wp_mode = 0;
    memset(wp_modes, 0, sizeof wp_modes);
    memset(wp_addresses, 0, sizeof wp_addresses);
    memset(wp_widths27, 0, sizeof wp_widths27);
    cond_address = UINT32_MAX;
    cond_compare = MEX_COND_EQ;
    clock_mapped = 0;
    clock_seconds = 0;
    memset(port_input, 0, sizeof port_input);
    trace = trace_enabled;
    m68k_init();
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    m68k_set_fc_callback(set_function_code);
    m68k_set_int_ack_callback(acknowledge_irq);
    m68k_set_reset_instr_callback(reset_pit);
    active = 1;
    mex_reset();
    return 1;
}

int mex_send(unsigned value)
{
    return active && !bus_fault && fifo_push(&input, (uint8_t)value);
}

int mex_receive(void)
{
    return fifo_pop(&output);
}

int mex_run(unsigned budget)
{
    if (!active || bus_fault)
    {
        return -1;
    }
    unsigned elapsed = 0;
    while (elapsed < budget && !bus_fault && !stopped)
    {
        service_serial();
        service_timer();
        unsigned irq = mex_irq_line();
        m68k_set_irq(irq);

        unsigned slice = budget - elapsed;
        if (slice > SLICE_CYCLES)
        {
            slice = SLICE_CYCLES;
        }
        executing = 1;
        int executed = m68k_execute((int)slice);
        executing = 0;
        if (wp_hit_mode)
        {
            debug_reason20 = "WATCHPOINT";
            stopped = 1;
            over_address = run_target = UINT32_MAX;
            step_remaining = -1;
        }
        if (trace_pending || effect_pending)
            mex_trace_finish(0); // exception/unwind before normal completion hook
        if ((mex_core_stop_flags() & 2) || (mex_core_stop_flags() && step_remaining == 0))
        {
            debug_reason20 = (mex_core_stop_flags() & 2) ? "FAULT/HALT" : "WAIT IRQ";
            stopped = 1;
            over_address = run_target = UINT32_MAX;
            step_remaining = -1;
        }
        if (pending_irq == 0 && irq == 7)
        {
            m68k_set_irq(0);
        }
        unsigned advanced = executed > 0 ? (unsigned)executed : stopped ? 0 : slice;
        cycles += advanced;
        elapsed += advanced;
    }
    service_serial();
    service_timer();
    if (bus_fault)
    {
        debug_reason20 = "FAULT/HALT";
        stopped = 1;
        over_address = run_target = UINT32_MAX;
        step_remaining = -1;
        return -1;
    }
    return (int)elapsed;
}

const char *mex_fault(void)
{
    return fault_message;
}

unsigned mex_reg(enum MexRegister reg)
{
    if (reg <= MEX_A7)
    {
        return m68k_get_reg(NULL, (m68k_register_t)(M68K_REG_D0 + reg));
    }
    switch (reg)
    {
    case MEX_PC:
        return m68k_get_reg(NULL, M68K_REG_PC);
    case MEX_SR:
        return m68k_get_reg(NULL, M68K_REG_SR);
    case MEX_USP:
        return m68k_get_reg(NULL, M68K_REG_USP);
    case MEX_SSP:
        return m68k_get_reg(NULL, M68K_REG_ISP);
    default:
        return 0;
    }
}

uint64_t mex_cycles(void)
{
    return cycles;
}

unsigned mex_last_irq(void)
{
    return last_irq;
}

unsigned mex_pending_irq(void)
{
    return pending_irq;
}

unsigned mex_pending_input(void)
{
    return input.count + (unsigned)serial[0].rx_full;
}

int mex_is_stopped(void)
{
    return stopped || bus_fault || (mex_core_stop_flags() & 2);
}

const char *mex_cpu_state(void)
{
    unsigned flags = mex_core_stop_flags();
    if (bus_fault || (flags & 2)) return "FAULT/HALT";
    if (flags & 1) return "WAIT IRQ";
    return stopped ? "PAUSE" : "RUN";
}

const char *mex_debug_status20(void)
{
    const unsigned flags = mex_core_stop_flags();
    if (bus_fault || (flags & 2)) return "FAULT/HALT";
    if (flags & 1) return "WAIT IRQ";
    return stopped ? debug_reason20 : debug_mode20;
}

void mex_pause(void)
{
    if (!stopped) debug_reason20 = "STOP";
    over_address = run_target = bypass = UINT32_MAX;
    step_remaining = -1;
    stopped = 1;
}

int mex_resume(void)
{
    if (!active || bus_fault || (mex_core_stop_flags() & 2)) return 0;
    if (stopped)
    {
        clear_step_effect();
        const unsigned pc = mex_reg(MEX_PC) & ADDRESS_MASK;
        bypass = bp_hit == pc ? pc : UINT32_MAX;
        bp_hit = UINT32_MAX;
        clear_debug_hits();
        step_remaining = -1;
        over_address = run_target = UINT32_MAX;
        stopped = 0;
        debug_mode20 = "RUN";
    }
    return 1;
}

static int condition_matches(void)
{
    const uint32_t value = mex_reg((enum MexRegister)cond_reg);
    switch (cond_compare)
    {
    case MEX_COND_EQ: return value == cond_value;
    case MEX_COND_NE: return value != cond_value;
    case MEX_COND_LT: return value < cond_value;
    case MEX_COND_LE: return value <= cond_value;
    case MEX_COND_GT: return value > cond_value;
    case MEX_COND_GE: return value >= cond_value;
    /* Bias the sign bit to order two's-complement values without a signed cast. */
    case MEX_COND_SLT: return (value ^ UINT32_C(0x80000000)) < (cond_value ^ UINT32_C(0x80000000));
    case MEX_COND_SLE: return (value ^ UINT32_C(0x80000000)) <= (cond_value ^ UINT32_C(0x80000000));
    case MEX_COND_SGT: return (value ^ UINT32_C(0x80000000)) > (cond_value ^ UINT32_C(0x80000000));
    case MEX_COND_SGE: return (value ^ UINT32_C(0x80000000)) >= (cond_value ^ UINT32_C(0x80000000));
    default: return 0;
    }
}

int mex_break_before_fetch(unsigned pc)
{
    pc &= ADDRESS_MASK;
    if (trace_pending || effect_pending) mex_trace_finish(0);
    unsigned skip = bypass;
    bypass = UINT32_MAX;
    const int conditional = pc != skip && pc == cond_address && condition_matches();
    const int hit = pc != skip && (mex_has_breakpoint(pc) || conditional);
    if (wp_hit_mode || irq_entry || step_remaining == 0 || (pc == over_address && mex_reg(over_stack_reg) == over_sp &&
         (over_supervisor == 2 || ((mex_reg(MEX_SR) >> 13) & 1u) == over_supervisor)) || pc == run_target || hit)
    {
        debug_reason20 = wp_hit_mode ? "WATCHPOINT" : irq_entry ? "IRQ" :
            hit ? (conditional ? "CONDITIONAL BP" : "BREAKPOINT") :
            step_remaining == 0 ? "STEP DONE" : pc == run_target ? "TARGET" :
            "OVER/OUT DONE";
        bp_hit = hit ? pc : UINT32_MAX;
        cond_hit = conditional;
        irq_entry = 0;
        over_address = run_target = UINT32_MAX;
        step_remaining = -1;
        stopped = 1;
        return 1;
    }
    if (step_remaining > 0)
    {
        memset(&step_effect, 0, sizeof step_effect);
        step_effect.address = pc;
        mex_disassemble(pc, step_effect.instruction);
        for (unsigned i = 0; i <= MEX_SSP; ++i)
            step_effect.before[i] = mex_reg((enum MexRegister)i);
        effect_pending = 1;
        effect_valid = 0;
        --step_remaining;
    }
    if (history_enabled)
    {
        MexTraceEntry *record = &history[history_head];
        memset(record, 0, sizeof *record);
        record->address = pc;
        record->opcode = m68k_read_disassembler_16(pc);
        mex_object(pc, record->object);
        mex_disassemble(pc, record->instruction);
        for (unsigned i = 0; i <= MEX_SSP; ++i)
            trace_before[i] = mex_reg((enum MexRegister)i);
        trace_pending = 1;
        history_head = (history_head + 1) % history_capacity;
        if (history_count < history_capacity)
            ++history_count;
    }
    return 0;
}

void mex_trace_finish(int completed)
{
    if (effect_pending)
    {
        step_effect.completed = completed != 0;
        step_effect.next_pc = mex_reg(MEX_PC);
        for (unsigned i = 0; i <= MEX_SSP; ++i)
        {
            step_effect.after[i] = mex_reg((enum MexRegister)i);
            if (step_effect.before[i] != step_effect.after[i])
                step_effect.changed |= 1u << i;
        }
        effect_pending = 0;
        effect_valid = 1;
    }
    if (!trace_pending) return;
    MexTraceEntry *record = &history[(history_head + history_capacity - 1) % history_capacity];
    record->completed = completed != 0;
    record->next_pc = mex_reg(MEX_PC);
    for (unsigned i = 0; i <= MEX_SSP; ++i)
    {
        record->after[i] = mex_reg((enum MexRegister)i);
        if (record->after[i] != trace_before[i]) record->changed |= 1u << i;
    }
    trace_pending = 0;
}

int mex_step(int over)
{
    if (!active || !stopped || bus_fault || mex_core_stop_flags())
    {
        return 0;
    }
    unsigned pc = mex_reg(MEX_PC) & ADDRESS_MASK;
    unsigned op = m68k_read_disassembler_16(pc);
    mex_resume();
    bypass = pc; // STEP executes the current instruction even if it has a BP.
    step_remaining = 1;
    debug_mode20 = over ? "STEP OVER" : "STEP";
    if (over && ((op & 0xffc0) == 0x4e80 || (op & 0xff00) == 0x6100))
    {
        char text[128];
        over_address = (pc + mex_disassemble(pc, text)) & ADDRESS_MASK;
        over_sp = mex_reg(MEX_A7);
        over_stack_reg = MEX_A7;
        over_supervisor = 2;
        step_remaining = -1;
    }
    return 1;
}

unsigned mex_run_target(void)
{
    return run_target;
}

int mex_run_to(unsigned address)
{
    if (!active || bus_fault || !stopped || mex_core_stop_flags() ||
        (address & 1u) || (address >= ROM_BASE + ROM_SIZE && !e1_contains(address)))
        return 0;
    if (address == (mex_reg(MEX_PC) & ADDRESS_MASK)) { debug_reason20 = "TARGET"; return 1; }
    mex_resume();
    run_target = address;
    debug_mode20 = "RUN TO";
    return 1;
}

/* Debugger stack inspection: no MMIO reads and no side effects. */
int mex_stack_word(unsigned offset, unsigned *word)
{
    const unsigned sp = mex_reg(MEX_A7);
    if (!active || !word || (sp & 1u) || (offset & 1u) || offset > 0xffffffu ||
        sp > 0xffffffu - offset || !mex_ram_range(sp + offset, 2)) return 0;
    const unsigned address = sp + offset;
    *word = ((unsigned)mex_peek(address) << 8) | (unsigned)mex_peek(address + 1);
    return 1;
}

/* Explicit frame selection: the debugger never guesses stack contents.
 * Standard MC68000 RTE frames are six bytes; bus/address-error frames
 * are not supported. The caller must confirm the frame kind. */
int mex_step_out_target26(unsigned mode, unsigned *target, unsigned *stack)
{
    if (!active || !stopped || bus_fault || mex_core_stop_flags() ||
        !target || !stack || mode > 2) return 0;
    const unsigned sp = mex_reg(MEX_A7);
    const unsigned base = mode == 1 ? mex_reg(MEX_A6) : sp;
    const unsigned count = mode == 0 ? 4 : mode == 1 ? 8 : 6;
    const unsigned offset = mode == 0 ? 0 : mode == 1 ? 4 : 2;
    if ((base & 1u) || base > 0xffffffu - count ||
        !mex_ram_range(base, count) || (mode == 1 && base < sp) ||
        (mode == 2 && !(mex_reg(MEX_SR) & 0x2000u))) return 0;
    unsigned pc = 0;
    for (unsigned i=0; i<4; ++i) pc=(pc<<8)|mex_peek(base+offset+i);
    if ((pc & 1u) || pc < 8 ||
        (pc >= ROM_BASE + ROM_SIZE && !e1_contains(pc))) return 0;
    *target=pc; *stack=base+count;
    return 1;
}

int mex_step_out26(unsigned mode)
{
    unsigned target, stack;
    if (!mex_step_out_target26(mode, &target, &stack)) return 0;
    unsigned supervisor = (mex_reg(MEX_SR) >> 13) & 1u;
    if (mode == 2) supervisor = (mex_peek(mex_reg(MEX_A7)) >> 5) & 1u;
    mex_resume();
    over_address = target;
    over_sp = stack;
    over_stack_reg = mode == 2 ? MEX_SSP : MEX_A7;
    over_supervisor = supervisor;
    debug_mode20 = mode == 0 ? "STEP OUT RTS" : mode == 1 ? "STEP OUT A6" : "STEP OUT RTE";
    bypass = mex_reg(MEX_PC) & ADDRESS_MASK;
    return 1;
}

int mex_step_out_rts(void) { return mex_step_out26(0); }

int mex_irq(unsigned level, int stop_on_entry)
{
    if (!active || bus_fault || (mex_core_stop_flags() & 2) || pending_irq || level < 1 || level > 7)
    {
        return 0;
    }
    unsigned mask = (mex_reg(MEX_SR) >> 8) & 7;
    if (level != 7 && level <= mask)
    {
        return 0;
    }
    pending_irq = irq_wait_ack = level;
    stop_on_irq = stop_on_entry;
    mex_resume();
    debug_mode20 = "IRQ";
    return 1;
}

int mex_has_breakpoint(unsigned address)
{
    for (unsigned i = 0; i < bp_count; ++i)
    {
        if (breakpoints[i] == address)
        {
            return 1;
        }
    }
    return 0;
}

unsigned mex_breakpoint_count(void) { return bp_count; }

int mex_breakpoint_at(unsigned index, unsigned *address)
{
    if (!address || index >= bp_count) return 0;
    *address = breakpoints[index];
    return 1;
}

unsigned mex_breakpoint_hit(void) { return bp_hit; }

void mex_breakpoint_clear(void)
{
    bp_count = 0;
    bp_hit = UINT32_MAX;
}

int mex_breakpoint_set(unsigned address, int enabled)
{
    // Only executable, mapped RAM/ROM addresses; no MMIO or odd addresses.
    if ((enabled && address >= ROM_BASE + ROM_SIZE && !e1_contains(address)) || (address & 1)) return -1;
    unsigned i = 0;
    while (i < bp_count && breakpoints[i] < address) ++i;
    if (i < bp_count && breakpoints[i] == address)
    {
        if (enabled) return 1;
        memmove(breakpoints + i, breakpoints + i + 1, (bp_count - i - 1) * sizeof breakpoints[0]);
        --bp_count;
        if (bp_hit == address) bp_hit = UINT32_MAX;
        return 0;
    }
    if (!enabled) return 0;
    if (bp_count == sizeof breakpoints / sizeof breakpoints[0]) return -1;
    memmove(breakpoints + i + 1, breakpoints + i, (bp_count - i) * sizeof breakpoints[0]);
    breakpoints[i] = address;
    ++bp_count;
    return 1;
}

int mex_breakpoint(unsigned address)
{
    return mex_breakpoint_set(address, !mex_has_breakpoint(address));
}

int mex_watchpoint_set_range27(unsigned slot, unsigned address, unsigned mode, unsigned width)
{
    if (!active || !stopped || bus_fault || mode > 3 || slot >= MEX_WATCH_SLOTS ||
        (width != 1 && width != 2 && width != 4)) return 0;
    if (mode) {
        if (address > ADDRESS_MASK || width - 1 > ADDRESS_MASK - address) return 0;
        const unsigned last = address + width - 1;
        if (!(mex_ram_range(address, width) ||
              (address >= IO_BASE && last <= IO_END) ||
              (e6_contains(address) && e6_contains(last)))) return 0;
    }
    wp_addresses[slot] = mode ? address : 0;
    wp_modes[slot] = mode;
    wp_widths27[slot] = mode ? width : 0;
    wp_mode = 0;
    for (unsigned i = 0; i < MEX_WATCH_SLOTS; ++i) wp_mode |= wp_modes[i];
    wp_hit_mode = 0;
    wp_hit_slot = wp_hit_address = UINT32_MAX;
    return 1;
}
int mex_watchpoint_set_slot(unsigned slot, unsigned address, unsigned mode)
{
    return mex_watchpoint_set_range27(slot, address, mode, 1);
}
unsigned mex_watchpoint_width27(unsigned slot)
{
    return slot < MEX_WATCH_SLOTS && wp_widths27[slot] ? wp_widths27[slot] : 1;
}
int mex_watchpoint_set(unsigned address, unsigned mode)
{
    return mex_watchpoint_set_slot(0, address, mode);
}
unsigned mex_watchpoint_address(void) { return wp_addresses[0]; }
unsigned mex_watchpoint_mode(void) { return wp_modes[0]; }
unsigned mex_watchpoint_slot_address(unsigned slot) { return slot < MEX_WATCH_SLOTS ? wp_addresses[slot] : 0; }
unsigned mex_watchpoint_slot_mode(unsigned slot) { return slot < MEX_WATCH_SLOTS ? wp_modes[slot] : 0; }
unsigned mex_watchpoint_hit_slot(void) { return wp_hit_slot; }
unsigned mex_watchpoint_hit_address(void) { return wp_hit_address; }
unsigned mex_watchpoint_hit_mode(void) { return wp_hit_mode; }
unsigned mex_watchpoint_hit_value(void) { return wp_hit_value; }
unsigned mex_watchpoint_hit_pc(void) { return wp_hit_pc; }

int mex_conditional_set_ex(unsigned address, unsigned reg, unsigned comparison, uint32_t value)
{
    if (!active || !stopped || bus_fault || reg > MEX_A7 || comparison > MEX_COND_SGE || (address & 1u) ||
        (address >= ROM_BASE + ROM_SIZE && !e1_contains(address))) return 0;
    cond_address = address;
    cond_reg = reg;
    cond_compare = comparison;
    cond_value = value;
    cond_hit = 0;
    return 1;
}
int mex_conditional_set(unsigned address, unsigned reg, uint32_t value)
{
    return mex_conditional_set_ex(address, reg, MEX_COND_EQ, value);
}
unsigned mex_conditional_compare(void) { return cond_compare; }
void mex_conditional_clear(void) { cond_address = UINT32_MAX; cond_hit = 0; }
unsigned mex_conditional_address(void) { return cond_address; }
unsigned mex_conditional_reg(void) { return cond_reg; }
uint32_t mex_conditional_value(void) { return cond_value; }
int mex_conditional_hit(void) { return cond_hit; }

int mex_peek(unsigned address)
{
#ifdef ARDUINO_ARCH_ESP32
    if (!ram || !rom) return -1;
#endif
    if (address < 8)
    {
        return rom[address];
    }
    if (address < RAM_SIZE)
    {
        return ram[address];
    }
    if (address < ROM_BASE + ROM_SIZE)
    {
        return rom[address - ROM_BASE];
    }
    if (address >= IO_BASE && address <= IO_END)
    {
        unsigned offset = address & 0x7f;
        if (offset & 0x40)
        {
            const Acia *port = &serial[offset & 1];
            return offset & 2 ? port->rx_data : acia_status(port);
        }
        return (int)io_read_mode(address, 1);
    }
    if (e1_contains(address)) return e1_ram[address - E1_BASE];
    if (e6_contains(address)) return e6_read(address);
    if (clock_mapped && address >= 0x40000 && address < 0x40004)
    {
        return (clock_seconds >> (24 - 8 * (address - 0x40000))) & 0xff;
    }
    return -1;
}

int mex_poke(unsigned address, uint8_t value)
{
    if (!active || bus_fault || !stopped || !mex_ram_range(address, 1))
    {
        return 0;
    }
    clear_step_effect();
    if (e1_contains(address)) e1_ram[address - E1_BASE] = value;
    else ram[address] = value;
    return 1;
}

static void set_entry(unsigned entry)
{
    stopped = 1;
    input.count = 0;
    serial[0].rx_full = 0;
    pending_irq = irq_wait_ack = last_irq = 0;
    memset(&irq_observation, 0, sizeof irq_observation);
    memset(&exception_observation, 0, sizeof exception_observation);
    stop_on_irq = irq_entry = 0;
    m68k_set_irq(0);
    step_remaining = -1;
    bypass = over_address = bp_hit = run_target = UINT32_MAX;
    clear_debug_hits();
    mex_core_clear_stop();
    m68k_set_reg(M68K_REG_SR, 0x2700);
    m68k_set_reg(M68K_REG_ISP, 0x7ff0);
    m68k_set_reg(M68K_REG_PC, entry);
    history_head = history_count = 0;
    trace_pending = 0;
    clear_step_effect();
    history_enabled = 1;
}

static void save_debug_entry(unsigned entry)
{
    checkpoint_clear17();
    (void)entry;
    if (!saved_ram)
    {
#ifdef ARDUINO_ARCH_ESP32
        saved_ram = (uint8_t *)heap_caps_malloc(RAM_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
        saved_ram = (uint8_t *)malloc(RAM_SIZE);
#endif
    }
    if (!saved_context) {
#ifdef ARDUINO_ARCH_ESP32
        saved_context = heap_caps_malloc(m68k_context_size(), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
        saved_context = malloc(m68k_context_size());
#endif
    }
    if (e1_enabled && !saved_e1) saved_e1 = extension_alloc();
    saved_valid = saved_ram && saved_context && (!e1_enabled || saved_e1);
    if (!saved_valid) return;
    memcpy(saved_ram, ram, RAM_SIZE);
    if (e1_enabled) memcpy(saved_e1, e1_ram, E1_SIZE);
    saved_io.e1_enabled = e1_enabled;
    saved_io.e6_enabled = e6_enabled;
    saved_io.e6_input = e6_input;
    saved_io.e6_output = e6_output;
    saved_io.e6_control = e6_control;
    saved_io.e6_pending = e6_pending;
    saved_io.e1_reads = e1_reads;
    saved_io.e1_writes = e1_writes;
    saved_io.e1_last = e1_last;
    saved_io.e1_value = e1_value;
    m68k_get_context(saved_context);
    memcpy(saved_io.pit, pit, sizeof pit);
    memcpy(saved_io.ports, port_input, sizeof port_input);
    memcpy(saved_io.serial, serial, sizeof serial);
    saved_io.input = input;
    saved_io.output = output;
    saved_io.host_output = host_output;
    saved_io.cycles = cycles;
    saved_io.rx_due = rx_due;
    saved_io.timer_started = timer_started;
    saved_io.timer_period_seen = timer_period_seen;
    saved_io.timer_initial = timer_initial;
    saved_io.timer_latched = timer_latched;
    saved_io.clock_mapped = clock_mapped;
    saved_io.clock_seconds = clock_seconds;
    saved_io.host_attached = host_attached;
}

/* No extension or external transport state is captured. Those configurations
   are refused, not silently approximated. Restore is always stopped. */
static int checkpoint_guard17(void) {
    return active && stopped && !executing && !bus_fault && !e1_enabled && !e6_enabled &&
           !host_attached && !tape_input && !tape_output;
}
int mex_checkpoint_available(void) { return checkpoint_valid17; }
int mex_checkpoint_capture(void) {
    if(!checkpoint_guard17()) return 0;
    if(!checkpoint17) {
#ifdef ARDUINO_ARCH_ESP32
        checkpoint17=(MexCheckpoint17*)heap_caps_malloc(sizeof(*checkpoint17),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        checkpoint_context17=heap_caps_malloc(m68k_context_size(),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
        checkpoint17=(MexCheckpoint17*)malloc(sizeof(*checkpoint17));
        checkpoint_context17=malloc(m68k_context_size());
#endif
        if(!checkpoint17||!checkpoint_context17){checkpoint_clear17();return 0;}
    }
    MexCheckpoint17 *c=checkpoint17;
    memcpy(c->ram,ram,RAM_SIZE); memcpy(c->pit,pit,sizeof pit);
    memcpy(c->ports,port_input,sizeof port_input); memcpy(c->serial,serial,sizeof serial);
    c->input=input; c->output=output; c->host_output=host_output;
    c->cycles=cycles; c->rx_due=rx_due; c->timer_started=timer_started;
    c->timer_period_seen=timer_period_seen; c->timer_initial=timer_initial;
    c->timer_latched=timer_latched; c->clock_seconds=clock_seconds; c->clock_mapped=clock_mapped;
    c->pending_irq=pending_irq; c->irq_wait_ack=irq_wait_ack; c->last_irq=last_irq;
    c->stop_on_irq=stop_on_irq; c->irq_entry=irq_entry;
    c->irq=irq_observation; c->exception=exception_observation;
    m68k_get_context(checkpoint_context17);
    checkpoint_valid17=1;
    return 1;
}
int mex_checkpoint_restore(void) {
    if(!checkpoint_valid17||!checkpoint_guard17())return 0;
    const MexCheckpoint17 *c=checkpoint17;
    memcpy(ram,c->ram,RAM_SIZE); memcpy(pit,c->pit,sizeof pit);
    memcpy(port_input,c->ports,sizeof port_input); memcpy(serial,c->serial,sizeof serial);
    input=c->input; output=c->output; host_output=c->host_output;
    cycles=c->cycles; rx_due=c->rx_due; timer_started=c->timer_started;
    timer_period_seen=c->timer_period_seen; timer_initial=c->timer_initial;
    timer_latched=c->timer_latched; clock_seconds=c->clock_seconds; clock_mapped=c->clock_mapped;
    pending_irq=c->pending_irq; irq_wait_ack=c->irq_wait_ack; last_irq=c->last_irq;
    stop_on_irq=c->stop_on_irq; irq_entry=c->irq_entry;
    irq_observation=c->irq; exception_observation=c->exception;
    m68k_set_context(checkpoint_context17);
    stopped=1; step_remaining=-1;
    bypass=over_address=bp_hit=run_target=UINT32_MAX;
    clear_debug_hits(); history_head=history_count=0; trace_pending=0;
    clear_step_effect();
    mex_hw_capture(hw_enabled);
    if(!hw_enabled){hw_head=hw_count=hw_dropped=0;hw_signal_head=hw_signal_count=hw_signal_dropped=0;}
    return 1;
}

#include "CheckpointFile19_impl.h"

int mex_set_debug_register(enum MexRegister reg, uint32_t value)
{
    if (!active || !stopped || bus_fault || reg < MEX_D0 || reg > MEX_SSP)
        return 0;
    if (reg == MEX_PC && ((value & 1) || (value >= ROM_BASE + ROM_SIZE && !e1_contains(value)))) return 0;
    if (reg == MEX_SR && (value & ~0xa71fu)) return 0;
    if ((reg == MEX_USP || reg == MEX_SSP || reg == MEX_A7) && (value & 1)) return 0;
    m68k_register_t target = (m68k_register_t)(M68K_REG_D0 + reg);
    switch (reg)
    {
    case MEX_PC: target = M68K_REG_PC; break;
    case MEX_SR: target = M68K_REG_SR; break;
    case MEX_USP: target = M68K_REG_USP; break;
    case MEX_SSP: target = M68K_REG_ISP; break;
    default: break;
    }
    if (reg == MEX_PC) bp_hit = UINT32_MAX;
    clear_step_effect();
    if (reg == MEX_SR && ((mex_reg(MEX_SR) ^ value) & 0x2000u)) {
        /* Musashi's public SR setter does not switch the active SP.
           Preserve both stack banks when the debugger changes supervisor mode. */
        const uint32_t usp = mex_reg(MEX_USP);
        const uint32_t ssp = mex_reg(MEX_SSP);
        m68k_set_reg(target, value);
        m68k_set_reg(M68K_REG_USP, usp);
        m68k_set_reg(M68K_REG_ISP, ssp);
    } else m68k_set_reg(target, value);
    return 1;
}

int mex_entry_available(void)
{
    return active && saved_valid;
}

int mex_restart_entry(void)
{
    if (!active || !saved_valid) return 0;
    memcpy(ram, saved_ram, RAM_SIZE);
    e1_enabled = saved_io.e1_enabled;
    if (e1_enabled) memcpy(e1_ram, saved_e1, E1_SIZE);
    e6_enabled = saved_io.e6_enabled;
    e6_input = saved_io.e6_input;
    e6_output = saved_io.e6_output;
    e6_control = saved_io.e6_control;
    e6_pending = saved_io.e6_pending;
    e1_reads = saved_io.e1_reads;
    e1_writes = saved_io.e1_writes;
    e1_last = saved_io.e1_last;
    e1_value = saved_io.e1_value;
    m68k_set_context(saved_context);
    memcpy(pit, saved_io.pit, sizeof pit);
    memcpy(port_input, saved_io.ports, sizeof port_input);
    memcpy(serial, saved_io.serial, sizeof serial);
    input = saved_io.input;
    output = saved_io.output;
    host_output = saved_io.host_output;
    cycles = saved_io.cycles;
    rx_due = saved_io.rx_due;
    timer_started = saved_io.timer_started;
    timer_period_seen = saved_io.timer_period_seen;
    timer_initial = saved_io.timer_initial;
    timer_latched = saved_io.timer_latched;
    clock_mapped = saved_io.clock_mapped;
    clock_seconds = saved_io.clock_seconds;
    host_attached = saved_io.host_attached;
    bus_fault = 0;
    fault_message[0] = 0;
    pending_irq = irq_wait_ack = last_irq = 0;
    memset(&irq_observation, 0, sizeof irq_observation);
    memset(&exception_observation, 0, sizeof exception_observation);
    stop_on_irq = irq_entry = 0;
    stopped = 1;
    step_remaining = -1;
    bypass = over_address = bp_hit = run_target = UINT32_MAX;
    clear_debug_hits();
    history_head = history_count = 0;
    trace_pending = 0;
    clear_step_effect();
    history_enabled = 1;
    mex_hw_capture(hw_enabled);
    if (!hw_enabled) {
        hw_head = hw_count = hw_dropped = 0;
        hw_signal_head = hw_signal_count = hw_signal_dropped = 0;
    }
    return 1;
}

int mex_debug_entry(unsigned address)
{
    if (!active || bus_fault || (address & 1) || address < 0x900 || !mex_ram_range(address, 2))
        return 0;
    set_entry(address);
    save_debug_entry(address);
    return 1;
}

int mex_trace_clear(void)
{
    if (!active || !stopped) return 0;
    history_head = history_count = 0;
    trace_pending = 0;
    return 1;
}

void mex_trace_enable(int enabled)
{
    history_enabled = enabled != 0;
}

int mex_trace_enabled(void) { return history_enabled; }
unsigned mex_trace_capacity(void) { return history_capacity; }
int mex_trace_resize(unsigned count)
{
    if (!stopped || (count != 64 && count != 128 && count != 256)) return 0;
    if (count == history_capacity) return 1;
    MexTraceEntry *replacement = history_default;
    if (count != HISTORY_SIZE)
    {
#ifdef ARDUINO_ARCH_ESP32
        replacement = (MexTraceEntry *)heap_caps_malloc(count * sizeof *replacement, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
        replacement = (MexTraceEntry *)malloc(count * sizeof *replacement);
#endif
        if (!replacement) return 0;
    }
    if (history != history_default) free(history);
    history = replacement;
    history_capacity = count;
    history_head = history_count = 0;
    trace_pending = 0;
    return 1;
}

int mex_capture_entry(void)
{
    if (!active || !stopped || bus_fault) return 0;
    save_debug_entry(mex_reg(MEX_PC));
    return saved_valid;
}

int mex_capture_entry_at(unsigned address)
{
    if (!active || !stopped || bus_fault || (address & 1u) || address < 0x900 || !mex_ram_range(address, 2)) return 0;
    const unsigned old = mex_reg(MEX_PC);
    if (!mex_set_debug_register(MEX_PC, address)) return 0;
    if (mex_capture_entry()) return 1;
    mex_set_debug_register(MEX_PC, old);
    return 0;
}

unsigned mex_trace_count(void)
{
    return history_count;
}

int mex_trace_read(unsigned newest, unsigned *address, unsigned *opcode)
{
    if (newest >= history_count || !address || !opcode)
        return 0;
    unsigned slot = (history_head + history_capacity - 1 - newest) % history_capacity;
    *address = history[slot].address;
    *opcode = history[slot].opcode;
    return 1;
}

int mex_trace_detail(unsigned newest, MexTraceEntry *out)
{
    if (!out || newest >= history_count) return 0;
    *out = history[(history_head + history_capacity - 1 - newest) % history_capacity];
    return 1;
}

int mex_load(unsigned address, const uint8_t *bytes, unsigned size, unsigned entry)
{
    if (!active || bus_fault || !bytes || address < 0x900 || size < 2 ||
        !mex_ram_range(address, size) || (entry & 1) || entry < address || entry - address > size - 2)
    {
        return 0;
    }
    memcpy(e1_contains(address) ? e1_ram + address - E1_BASE : ram + address, bytes, size);
    set_entry(entry);
    save_debug_entry(entry);
    mex_note_program_change52();
    return 1;
}

static int image_byte_present(const uint8_t *seen, unsigned offset)
{
    return seen[offset >> 3] & (1u << (offset & 7));
}

int mex_load_srecord(const uint8_t *data, const uint8_t *seen, unsigned size, unsigned entry)
{
    const unsigned base = 0x900;
    if (!active || bus_fault || !data || !seen || size < 2 || size > RAM_SIZE - base ||
        entry < base || entry - base > size - 2 || (entry & 1) ||
        !image_byte_present(seen, entry - base) || !image_byte_present(seen, entry - base + 1))
    {
        return 0;
    }
    for (unsigned offset = 0; offset < size; ++offset)
    {
        if (image_byte_present(seen, offset))
            ram[base + offset] = data[offset];
    }
    set_entry(entry);
    save_debug_entry(entry);
    mex_note_program_change52();
    return 1;
}

unsigned m68k_read_disassembler_8(unsigned address)
{
    int result = mex_peek(address & ADDRESS_MASK);
    return result < 0 ? 0xff : (unsigned)result;
}

unsigned m68k_read_disassembler_16(unsigned address)
{
    return (m68k_read_disassembler_8(address) << 8) | m68k_read_disassembler_8(address + 1);
}

unsigned m68k_read_disassembler_32(unsigned address)
{
    return (m68k_read_disassembler_16(address) << 16) | m68k_read_disassembler_16(address + 2);
}

unsigned mex_disassemble(unsigned address, char out[128])
{
    if ((address & 1) || mex_peek(address) < 0 || mex_peek(address + 1) < 0)
    {
        snprintf(out, 128, "%s", "--");
        return 2;
    }
    return m68k_disassemble(out, address, M68K_CPU_TYPE_68000) & 0xff;
}

void mex_set_clock(int mapped, uint32_t seconds)
{
    clock_mapped = mapped;
    clock_seconds = seconds;
}

void mex_set_port_input(unsigned port, uint8_t value)
{
    if (port < 3)
    {
        if (value != port_input[port]) {
            port_input[port] = value;
            hw_record(MEX_HW_INPUT, port, value);
        }
    }
}

int mex_hw_toggle(unsigned port, unsigned bit)
{
    if (!active || port >= 3 || bit >= 8 || (pit[2 + port] & (1u << bit)) ||
        (port == 2 && bit == 0)) return 0;
    mex_set_port_input(port, port_input[port] ^ (1u << bit));
    return 1;
}

unsigned mex_port_input_value(unsigned port)
{
    return port < 3 ? port_input[port] : 0;
}

unsigned mex_object(unsigned address, char out[25])
{
    char instruction[128];
    unsigned length = mex_disassemble(address, instruction);
    if (length < 2 || length > 10 || (length & 1))
        length = 2;
    unsigned pos = 0;
    for (unsigned i = 0; i < length; i += 2)
    {
        int hi = mex_peek((address + i) & ADDRESS_MASK);
        int lo = mex_peek((address + i + 1) & ADDRESS_MASK);
        if (i)
            out[pos++] = ' ';
        if (hi < 0 || lo < 0)
            pos += snprintf(out + pos, 25 - pos, "----");
        else
            pos += snprintf(out + pos, 25 - pos, "%04X", (unsigned)((hi << 8) | lo));
    }
    return length;
}
