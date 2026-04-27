#pragma once
#include <Arduino.h>
#include <stdint.h>

#ifdef DEBUG

// Small, power-of-two ring buffer for ISR-safe event enqueue
#define DBG_RING_SIZE 64
#define DBG_RING_MASK (DBG_RING_SIZE - 1)

// Throttle printing to avoid flooding Serial
#define DBG_PRINT_INTERVAL_MS 250

// Microphone sampling interval (ms) for debug (samples performed in main loop, not ISR)
#ifndef DBG_MIC_SAMPLE_MS
#define DBG_MIC_SAMPLE_MS 10
#endif

// Events (one-byte type, two small args)
// 0x01 = PKT_PREPARED (a = sig, b = unused)
// 0x02 = PKT_SENT     (a = sig, b = result)
// 0x03 = PKT_RECV     (a = sig, b = len)
// 0x10 = RADIO_INIT   (a = ok, b = unused)
// 0x11 = RADIO_CH_SET (a = channel, b = unused)
// 0x20 = CH_CHANGE    (a = prev, b = (source<<7)|next ) source: 1=UP,0=DOWN

void dbg_log_pkt_prepared_from_isr(const uint8_t* payload);
void dbg_log_pkt_sent_from_isr(const uint8_t* payload, uint8_t result);
void dbg_log_pkt_recv_from_isr(const uint8_t* payload, uint8_t len);
void dbg_log_channel_change(uint8_t prev, uint8_t next, uint8_t source);
void dbg_log_radio_init(uint8_t ok);
void dbg_log_radio_channel_set(uint8_t channel);

// Log TX queue drops from ISR (count = number of drops, usually 1)
void dbg_log_tx_drop(uint8_t count);

// Called from main loop to print aggregated/debug output
void dbg_process();


#else

static inline void dbg_log_pkt_prepared_from_isr(const uint8_t* payload) { (void)payload; }
static inline void dbg_log_pkt_sent_from_isr(const uint8_t* payload, uint8_t result) { (void)payload; (void)result; }
static inline void dbg_log_pkt_recv_from_isr(const uint8_t* payload, uint8_t len) { (void)payload; (void)len; }
static inline void dbg_log_channel_change(uint8_t prev, uint8_t next, uint8_t source) { (void)prev; (void)next; (void)source; }
static inline void dbg_log_radio_init(uint8_t ok) { (void)ok; }
static inline void dbg_log_radio_channel_set(uint8_t channel) { (void)channel; }
static inline void dbg_log_tx_drop(uint8_t count) { (void)count; }
static inline void dbg_process() { }

#endif
