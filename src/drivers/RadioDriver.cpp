#include "RadioDriver.h"
#include "../debug.h"

// --- Transmit queue (ISR producer, main consumer) ---
// Increased queue to reduce drops (memory tradeoff). 16*32 = 512 bytes.
#define TX_QUEUE_SIZE 16
#define TX_QUEUE_MASK (TX_QUEUE_SIZE - 1)
// How many queued packets to process per call to `process()` to avoid long SPI bursts
#define TX_PROCESS_LIMIT 4

static volatile uint16_t txDropCount = 0;

static volatile uint8_t txQueue[TX_QUEUE_SIZE][32];
static volatile uint8_t txHead = 0;
static volatile uint8_t txTail = 0;

// Enqueue a 32-byte payload from ISR context. Returns false if queue full.
bool RadioDriver::enqueueTransmit(const uint8_t* payload, uint8_t length) {
    if (length != 32) return false;
    uint8_t h = txHead;
    uint8_t next = (h + 1) & TX_QUEUE_MASK;
    if (next == txTail) {
        // Queue full: record drop and report via debug
        txDropCount++;
        dbg_log_tx_drop(1);
        return false; // full
    }

    // Copy payload into queue (keeping operation minimal)
    for (uint8_t i = 0; i < 32; ++i) txQueue[h][i] = payload[i];

    // Publish
    txHead = next;

    // Lightweight signature enqueue for debug
    dbg_log_pkt_prepared_from_isr(payload);
    return true;
}

// Called from main loop to flush pending transmits.
void RadioDriver::process() {
    int processed = 0;
    while (txTail != txHead && processed < TX_PROCESS_LIMIT) {
        uint8_t* pkt = (uint8_t*)txQueue[txTail];
        bool res = radio.writeFast(pkt, 32);
        dbg_log_pkt_sent_from_isr(pkt, res ? 1 : 0);
        txTail = (txTail + 1) & TX_QUEUE_MASK;
        processed++;
    }
}

RadioDriver::RadioDriver(uint8_t cePin, uint8_t csnPin) : radio(cePin, csnPin) {}

void RadioDriver::init()
{
    radio.begin();
    radio.openWritingPipe(address);
    radio.openReadingPipe(1, address);
    radio.setPALevel(RF24_PA_MAX);
    radio.setDataRate(RF24_2MBPS);
    radio.setCRCLength(RF24_CRC_8);
    radio.setAutoAck(false);
    radio.disableDynamicPayloads();
    radio.setPayloadSize(32);
    radio.setChannel(0); // Default channel
    radio.openWritingPipe(address);
    radio.openReadingPipe(1, address);

    // Report radio presence if available (non-blocking)
    bool ok = radio.isChipConnected();
    dbg_log_radio_init(ok ? 1 : 0);
}

void RadioDriver::setModeTX() { radio.stopListening(); }
void RadioDriver::setModeRX() { radio.startListening(); }
bool RadioDriver::transmit(const uint8_t *payload, uint8_t length) {
    dbg_log_pkt_prepared_from_isr(payload);
    bool res = radio.writeFast(payload, length);
    dbg_log_pkt_sent_from_isr(payload, res ? 1 : 0);
    return res;
}
bool RadioDriver::hasData() { return radio.available(); }
void RadioDriver::receive(uint8_t *buffer, uint8_t length) { radio.read(buffer, length); dbg_log_pkt_recv_from_isr((const uint8_t*)buffer, length); }
void RadioDriver::setChannel(uint8_t channel)
{
    radio.stopListening();
    radio.setChannel(channel);
    radio.startListening();
    dbg_log_radio_channel_set(channel);
}