#include "debug.h"

#ifdef DEBUG

struct DbgEvent
{
    uint8_t type;
    uint8_t a;
    uint8_t b;
};

// Ring for infrequent events (channel changes, radio init)
volatile DbgEvent dbg_ring[DBG_RING_SIZE];
volatile uint8_t dbg_head = 0;
volatile uint8_t dbg_tail = 0;

static inline void dbg_enqueue(uint8_t type, uint8_t a, uint8_t b)
{
    uint8_t h = dbg_head;
    uint8_t next = (h + 1) & DBG_RING_MASK;
    if (next == dbg_tail)
        return; // drop if full
    dbg_ring[h].type = type;
    dbg_ring[h].a = a;
    dbg_ring[h].b = b;
    dbg_head = next;
}

// High-rate counters (8-bit for atomicity on AVR)
volatile uint8_t dbg_cnt_prep = 0;
volatile uint8_t dbg_cnt_sent_ok = 0;
volatile uint8_t dbg_cnt_sent_fail = 0;
volatile uint8_t dbg_cnt_recv = 0;
volatile uint8_t dbg_cnt_tx_drop = 0;

volatile uint8_t dbg_last_prep_sig = 0;
volatile uint8_t dbg_last_sent_sig = 0;
volatile uint8_t dbg_last_recv_sig = 0;

void dbg_log_pkt_prepared_from_isr(const uint8_t *payload)
{
    uint8_t sig = payload[0] ^ payload[16] ^ payload[31];
    dbg_cnt_prep++;
    dbg_last_prep_sig = sig;
}

void dbg_log_pkt_sent_from_isr(const uint8_t *payload, uint8_t result)
{
    uint8_t sig = payload[0] ^ payload[16] ^ payload[31];
    if (result)
        dbg_cnt_sent_ok++;
    else
        dbg_cnt_sent_fail++;
    dbg_last_sent_sig = sig;
}

void dbg_log_pkt_recv_from_isr(const uint8_t *payload, uint8_t len)
{
    uint8_t sig = 0;
    if (len > 0)
        sig = payload[0] ^ payload[16] ^ payload[(len - 1) & 0x1F];
    dbg_cnt_recv++;
    dbg_last_recv_sig = sig;
}

void dbg_log_channel_change(uint8_t prev, uint8_t next, uint8_t source)
{
    uint8_t packed = (uint8_t)((source & 0x01) << 7) | (next & 0x7F);
    dbg_enqueue(0x20, prev, packed);
}

void dbg_log_radio_init(uint8_t ok) { dbg_enqueue(0x10, ok, 0); }
void dbg_log_radio_channel_set(uint8_t channel) { dbg_enqueue(0x11, channel, 0); }

void dbg_log_tx_drop(uint8_t count) { dbg_cnt_tx_drop += count; }

void dbg_process()
{
    static unsigned long lastPrint = 0;
    unsigned long now = millis();
    if (now - lastPrint < DBG_PRINT_INTERVAL_MS)
        return;
    lastPrint = now;

    // Atomically capture and clear high-rate counters
    noInterrupts();
    uint8_t prep = dbg_cnt_prep;
    dbg_cnt_prep = 0;
    uint8_t sent_ok = dbg_cnt_sent_ok;
    dbg_cnt_sent_ok = 0;
    uint8_t sent_fail = dbg_cnt_sent_fail;
    dbg_cnt_sent_fail = 0;
    uint8_t recv = dbg_cnt_recv;
    dbg_cnt_recv = 0;
    uint8_t drops = dbg_cnt_tx_drop;
    dbg_cnt_tx_drop = 0;
    uint8_t lp = dbg_last_prep_sig;
    dbg_last_prep_sig = 0;
    uint8_t ls = dbg_last_sent_sig;
    dbg_last_sent_sig = 0;
    uint8_t lr = dbg_last_recv_sig;
    dbg_last_recv_sig = 0;
    uint8_t head = dbg_head;
    uint8_t tail = dbg_tail;
    interrupts();

    if (prep || sent_ok || sent_fail || recv || drops)
    {
        Serial.print("DBG STATS P:");
        Serial.print(prep);
        Serial.print(" S_OK:");
        Serial.print(sent_ok);
        Serial.print(" S_F:");
        Serial.print(sent_fail);
        Serial.print(" R:");
        Serial.print(recv);
        Serial.print(" DROP:");
        Serial.print(drops);
        Serial.print(" LP:0x");
        Serial.print(lp, HEX);
        Serial.print(" LS:0x");
        Serial.print(ls, HEX);
        Serial.print(" LR:0x");
        Serial.println(lr, HEX);
    }

    // Drain infrequent-event ring (channel changes, radio init)
    uint8_t idx = tail;
    while (idx != head)
    {
        uint8_t etype = dbg_ring[idx].type;
        uint8_t ea = dbg_ring[idx].a;
        uint8_t eb = dbg_ring[idx].b;
        idx = (idx + 1) & DBG_RING_MASK;

        switch (etype)
        {
        case 0x10:
            Serial.print("DBG RADIO INIT ");
            Serial.println(ea ? "OK" : "FAIL");
            break;
        case 0x11:
            Serial.print("DBG RADIO CH SET ");
            Serial.println(ea);
            break;
        case 0x20:
        {
            uint8_t prev = ea;
            uint8_t packed = eb;
            uint8_t next = packed & 0x7F;
            uint8_t source = (packed >> 7) & 0x01;
            Serial.print("DBG CH ");
            Serial.print(prev);
            Serial.print("->");
            Serial.print(next);
            Serial.print(" SRC=");
            Serial.println(source ? "UP" : "DOWN");
            break;
        }
        default:
            Serial.print("DBG EVT 0x");
            Serial.print(etype, HEX);
            Serial.print(" A=");
            Serial.print(ea);
            Serial.print(" B=");
            Serial.println(eb);
            break;
        }
    }

    // Mark ring entries consumed
    noInterrupts();
    dbg_tail = head;
    interrupts();
}

#endif
