/* Canonical MC68000 checkpoint format 1, little endian, no native struct or
 * pointer serialization. The ROM is identified by its CRC32, not distributed.
 * CRC32 detects accidental corruption, not malicious tampering.
 * The decoder validates into a temporary PSRAM image before committing. */
extern void mex_core_export19(uint32_t out[8]);
extern int mex_core_valid19(const uint32_t in[8]);
extern void mex_core_import19(const uint32_t in[8]);

enum {
    CHECKPOINT19_SIZE = 16 + 20*4 + 8*4 + RAM_SIZE + 32 + 3 +
    2*13 + 3*(4+FIFO_SIZE) + 4*8 + 9*4 + 4
};

static uint32_t checkpoint_crc19(const uint8_t *data, size_t size)
{
    uint32_t crc = 0xffffffffu;
    while (size--) {
        crc ^= *data++;
        for (unsigned bit = 0; bit < 8; ++bit)
        crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static void checkpoint_put19(uint8_t **p, uint64_t value, unsigned width)
{
    for (unsigned i = 0; i < width; ++i) {
        *(*p)++ = (uint8_t)value;
        value >>= 8;
    }
}

static uint64_t checkpoint_get19(const uint8_t **p, unsigned width)
{
    uint64_t value = 0;
    for (unsigned i = 0; i < width; ++i)
    value |= (uint64_t)*(*p)++ << (8*i);
    return value;
}

static void checkpoint_fifo_write19(uint8_t **p, const Fifo *fifo)
{
    checkpoint_put19(p, fifo->count, 4);
    for (unsigned i = 0; i < FIFO_SIZE; ++i)
    *(*p)++ = i < fifo->count ? fifo->bytes[(fifo->read+i)%FIFO_SIZE] : 0;
}

static int checkpoint_fifo_read19(const uint8_t **p, Fifo *fifo)
{
    fifo->read = 0;
    fifo->count = (unsigned)checkpoint_get19(p, 4);
    memcpy(fifo->bytes, *p, FIFO_SIZE);
    *p += FIFO_SIZE;
    return fifo->count <= FIFO_SIZE;
}

size_t mex_checkpoint_file_size19(void)
{
    return CHECKPOINT19_SIZE;
}

int mex_checkpoint_export19(uint8_t *dst, size_t size)
{
    if (!dst || size != CHECKPOINT19_SIZE || !checkpoint_guard17()) return 0;
    uint32_t core[8];
    mex_core_export19(core);
    if (!mex_core_valid19(core)) return 0;
    unsigned pc = mex_reg(MEX_PC);
    if ((pc & 1) || pc >= ROM_BASE+ROM_SIZE) return 0;
    uint8_t *p = dst;
    memcpy(p, "MEXSTATE", 8);
    p += 8;
    checkpoint_put19(&p, 1, 4);
    checkpoint_put19(&p, checkpoint_crc19(rom, sizeof rom), 4);
    for (unsigned i = 0; i <= MEX_SSP; ++i)
    checkpoint_put19(&p, mex_reg((enum MexRegister)i), 4);
    for (unsigned i = 0; i < 8; ++i) checkpoint_put19(&p, core[i], 4);
    memcpy(p, ram, sizeof ram);
    p += sizeof ram;
    memcpy(p, pit, sizeof pit);
    p += sizeof pit;
    memcpy(p, port_input, sizeof port_input);
    p += sizeof port_input;
    for (unsigned i = 0; i < 2; ++i) {
        const Acia *a = &serial[i];
        *p++ = a->control;
        *p++ = a->rx_data;
        *p++ = a->tx_data;
        *p++ = (uint8_t)a->rx_full;
        *p++ = (uint8_t)a->tx_busy;
        checkpoint_put19(&p, a->tx_due, 8);
    }
    checkpoint_fifo_write19(&p, &input);
    checkpoint_fifo_write19(&p, &output);
    checkpoint_fifo_write19(&p, &host_output);
    checkpoint_put19(&p, cycles, 8);
    checkpoint_put19(&p, rx_due, 8);
    checkpoint_put19(&p, timer_started, 8);
    checkpoint_put19(&p, timer_period_seen, 8);
    checkpoint_put19(&p, timer_initial, 4);
    checkpoint_put19(&p, timer_latched, 4);
    checkpoint_put19(&p, clock_seconds, 4);
    checkpoint_put19(&p, clock_mapped, 4);
    checkpoint_put19(&p, pending_irq, 4);
    checkpoint_put19(&p, irq_wait_ack, 4);
    checkpoint_put19(&p, last_irq, 4);
    checkpoint_put19(&p, stop_on_irq, 4);
    checkpoint_put19(&p, irq_entry, 4);
    if ((size_t)(p-dst) != size-4) return 0;
    checkpoint_put19(&p, checkpoint_crc19(dst, size-4), 4);
    return 1;
}

int mex_checkpoint_import19(const uint8_t *src, size_t size)
{
    if (!src || size != CHECKPOINT19_SIZE || !checkpoint_guard17() ||
    memcmp(src, "MEXSTATE", 8)) return 0;
    const uint8_t *p = src+8;
    const uint8_t *end = src+size-4;
    if (checkpoint_get19(&p,4) != 1 ||
    checkpoint_get19(&p,4) != checkpoint_crc19(rom,sizeof rom) ||
    checkpoint_get19(&end,4) != checkpoint_crc19(src,size-4)) return 0;
    uint32_t regs[20], core[8];
    for (unsigned i=0; i<20; ++i) regs[i]=(uint32_t)checkpoint_get19(&p,4);
    for (unsigned i=0; i<8; ++i) core[i]=(uint32_t)checkpoint_get19(&p,4);
    if ((regs[MEX_PC]&1) || regs[MEX_PC]>=ROM_BASE+ROM_SIZE ||
    (regs[MEX_SR]&~0xa71fu) || !mex_core_valid19(core) ||
    regs[MEX_A7]!=regs[(regs[MEX_SR]&0x2000)?MEX_SSP:MEX_USP]) return 0;
#ifdef ARDUINO_ARCH_ESP32
    MexCheckpoint17 *c=(MexCheckpoint17*)heap_caps_malloc(sizeof(*c),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
    MexCheckpoint17 *c=(MexCheckpoint17*)malloc(sizeof(*c));
#endif
    if (!c) return 0;
    int valid=1;
    memcpy(c->ram,p,sizeof c->ram);
    p+=sizeof c->ram;
    memcpy(c->pit,p,sizeof c->pit);
    p+=sizeof c->pit;
    memcpy(c->ports,p,sizeof c->ports);
    p+=sizeof c->ports;
    for (unsigned i=0; i<2; ++i) {
        Acia *a=&c->serial[i];
        a->control=*p++;
        a->rx_data=*p++;
        a->tx_data=*p++;
        a->rx_full=*p++;
        a->tx_busy=*p++;
        a->tx_due=checkpoint_get19(&p,8);
        if (a->rx_full>1 || a->tx_busy>1) valid=0;
    }
    if (!checkpoint_fifo_read19(&p,&c->input)) valid=0;
    if (!checkpoint_fifo_read19(&p,&c->output)) valid=0;
    if (!checkpoint_fifo_read19(&p,&c->host_output)) valid=0;
    c->cycles=checkpoint_get19(&p,8);
    c->rx_due=checkpoint_get19(&p,8);
    c->timer_started=checkpoint_get19(&p,8);
    c->timer_period_seen=checkpoint_get19(&p,8);
    c->timer_initial=(uint32_t)checkpoint_get19(&p,4);
    c->timer_latched=(uint32_t)checkpoint_get19(&p,4);
    c->clock_seconds=(uint32_t)checkpoint_get19(&p,4);
    c->clock_mapped=(int)checkpoint_get19(&p,4);
    c->pending_irq=(unsigned)checkpoint_get19(&p,4);
    c->irq_wait_ack=(unsigned)checkpoint_get19(&p,4);
    c->last_irq=(unsigned)checkpoint_get19(&p,4);
    c->stop_on_irq=(int)checkpoint_get19(&p,4);
    c->irq_entry=(int)checkpoint_get19(&p,4);
    if (p!=src+size-4 || c->cycles>UINT64_MAX-1000000000u ||
    ((c->pit[16]&1) && !(c->pit[16]&6) && c->timer_started>c->cycles) || c->timer_initial>0xffffffu ||
    c->timer_latched>0xffffffu || c->clock_mapped<0 || c->clock_mapped>1 ||
    c->pending_irq>7 || c->irq_wait_ack>7 || c->last_irq>7 ||
    c->stop_on_irq<0 || c->stop_on_irq>1 || c->irq_entry<0 || c->irq_entry>1)
    valid=0;
    if (!valid) {
        free(c);
        return 0;
    }
    /* Commit: no further allocation or external writes; current callbacks remain. */
    memcpy(ram,c->ram,sizeof ram);
    memcpy(pit,c->pit,sizeof pit);
    memcpy(port_input,c->ports,sizeof port_input);
    memcpy(serial,c->serial,sizeof serial);
    input=c->input;
    output=c->output;
    host_output=c->host_output;
    cycles=c->cycles;
    rx_due=c->rx_due;
    timer_started=c->timer_started;
    timer_period_seen=c->timer_period_seen;
    timer_initial=c->timer_initial;
    timer_latched=c->timer_latched;
    clock_seconds=c->clock_seconds;
    clock_mapped=c->clock_mapped;
    pending_irq=c->pending_irq;
    irq_wait_ack=c->irq_wait_ack;
    last_irq=c->last_irq;
    stop_on_irq=c->stop_on_irq;
    irq_entry=c->irq_entry;
    free(c);
    for (unsigned i=0; i<MEX_A7; ++i)
    m68k_set_reg((m68k_register_t)(M68K_REG_D0+i),regs[i]);
    m68k_set_reg(M68K_REG_SR,regs[MEX_SR]);
    m68k_set_reg(M68K_REG_USP,regs[MEX_USP]);
    m68k_set_reg(M68K_REG_ISP,regs[MEX_SSP]);
    m68k_set_reg(M68K_REG_PC,regs[MEX_PC]);
    mex_core_import19(core);
    stopped=1;
    step_remaining=-1;
    bypass=over_address=bp_hit=run_target=UINT32_MAX;
    clear_debug_hits();
    history_head=history_count=0;
    trace_pending=0;
    clear_step_effect();
    memset(&irq_observation,0,sizeof irq_observation);
    memset(&exception_observation,0,sizeof exception_observation);
    mex_hw_capture(hw_enabled);
    if(!hw_enabled){
        hw_head=hw_count=hw_dropped=0;
        hw_signal_head=hw_signal_count=hw_signal_dropped=0;
    }
    checkpoint_clear17();
    saved_valid=0;
    /* A different program may have been imported. */
    mex_note_program_change52();
    return 1;
}
