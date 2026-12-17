#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

#include "hardware/nfc_rf_counts.h"

// Which reader chip sits on the bus. Every function below speaks to the one
// nfcDetectChip() chose at boot; a PN7160 is driven by hardware/nfc_pn7160.cpp.
enum NfcChip : uint8_t {
  NFC_CHIP_PN532  = 0,   // the default, and what an empty bus is treated as
  NFC_CHIP_PN7160 = 1,
};
// Decides once, before nfcHardwareBegin(). A PN532 is recognised from the boot
// scan alone (i2cScanRefresh() must have run), so its path sends nothing new
// on the bus. Only when 0x24 did not answer is a PN7160 looked for at 0x28,
// which first needs its VEN line high - see nfc_pn7160.h.
NfcChip nfcDetectChip(TwoWire* wire);
NfcChip nfcChip();
const char* nfcChipName();
// Whether the chosen reader acknowledges its address right now. A PN532 gets
// one probe, as before; a PN7160 a few, since in standby it may refuse once.
bool nfcChipOnBus(TwoWire& wire);

// irq_pin: connector pin 8 (hw_pins::NFC_IRQ); the PN532 library only sets it
// to input, the wake test reads it in deep sleep.
// A PN7160 ignores reset_pin and irq_pin and uses hw_pins::NFC_VEN/NFC_IRQ.
// firmware_version: the PN532's GetFirmwareVersion word; for a PN7160 the same
// layout built from its CORE_RESET notification (major << 16 | minor << 8).
bool nfcHardwareBegin(TwoWire* wire, int8_t reset_pin, int8_t irq_pin,
                      uint32_t* firmware_version = nullptr);
bool nfcHardwarePing();
// Gives a reader that answers the ping its start set-up again (PN532: SAMConfig,
// PN7160: discovery), for one that lost power for a moment or stopped looking
// for tags. False when it does not take it.
bool nfcHardwareRearm();
bool nfcHardwareReinit(uint32_t* firmware_version = nullptr);
// What a uid buffer handed to nfcReadPassiveTarget() has to hold. ISO 14443-3A
// knows three sizes - 4, 7 and 10 bytes - and the library copies whatever the
// chip reports without looking at the buffer. Every buffer used to be 7 or 8:
// a triple size card wrote three bytes past it, onto the loop task's stack.
// An ISO 15693 UID (PN7160 only) is 8 bytes and fits as well.
#define NFC_UID_MAX 10
// ISO 14443A only, which is all the scan path knows. With a PN7160 an ISO 15693
// tag on the reader answers false here; nfcReadAnyTarget() reports it.
bool nfcReadPassiveTarget(uint8_t* uid, uint8_t* uid_len, uint16_t timeout_ms);
// Either technology. tech receives NFC_TECH_A or NFC_TECH_V. An ISO 15693 UID
// comes in the order it was received, least significant byte first, so a
// printed one ("E0 04 ...") reads it backwards. The PN532 only knows A.
#define NFC_TECH_A 0   // ISO 14443A: NTAG, MIFARE Classic
#define NFC_TECH_V 1   // ISO 15693: ICODE SLIX, OpenPrintTag
bool nfcReadAnyTarget(uint8_t* uid, uint8_t* uid_len, uint16_t timeout_ms, uint8_t* tech);
// One 4 byte block (READ SINGLE BLOCK) of the ISO 15693 tag the last poll
// found. PN7160 only; false on a PN532.
bool nfcReadVicinityBlock(uint8_t block, uint8_t data[4]);
// count blocks from first into out (count * 4 bytes), with READ MULTIPLE
// BLOCKS in chunks and READ SINGLE BLOCK where a tag refuses that. PN7160
// only; false on a PN532, or when any block could not be read.
bool nfcReadVicinityBlocks(uint8_t first, uint16_t count, uint8_t* out);
// WRITE SINGLE BLOCK, addressed to the ISO 15693 tag with this UID (as the
// poll returned it, LSB first): another tag in the field does not take it.
// PN7160 only; false on a PN532, for block 0, or when the tag refused it.
// Called only from openprinttag/opt_write.cpp, which reads the block back.
bool nfcWriteVicinityBlock(const uint8_t uid[8], uint8_t block, const uint8_t data[4]);
// Switches the RF field off and on again, which resets a card that a refused
// key has left halted (a plain wake no longer reaches it). Returns which steps
// worked, as NFC_RF_* bits, for the caller's log line.
// PN7160: RF_DEACTIVATE to idle (field off), 20 ms, RF_DISCOVER (field on).
#define NFC_RF_OFF_OK  0x01
#define NFC_RF_ON_OK   0x02
#define NFC_RF_CHIP_OK 0x04   // the reader still answers afterwards
uint8_t nfcRfFieldCycle();
// Drops every target the reader still holds (InRelease). After a refused key
// the reader may keep the card as its current target and not list it again.
// PN7160: RF_DEACTIVATE back to discovery, which drops the activated target.
bool nfcInRelease();
// Which of a sector's two keys to authenticate with. The library takes zero
// for key A and anything else for key B.
#define NFC_KEY_A 0
#define NFC_KEY_B 1
// NFC_KEY_B is what every caller has always had and what Bambu tags read
// with, including its second attempt, left exactly as it was. NFC_KEY_A tries
// key A only, which no caller used before Snapmaker tags. Either way a sector
// gets up to three attempts, each after a fresh selection of the card.
bool nfcReadMifareSector(int sector, uint8_t key[6], uint8_t uid[4], uint8_t blocks[4][16],
                         uint8_t key_type = NFC_KEY_B);
// Whether the card itself refused a key during the last nfcReadMifareSector()
// or nfcAuthMifareSector():
// it answered the authentication and turned the key down (PN532 status 0x14,
// PN7160 status 0x03, see nfc_rf_counts.h). False when every attempt went
// unanswered - a weak or halted card, which may well hold that key. Only what
// the read already did; no command of its own. Evidence, not proof: a weak
// Bambu chip has been seen refusing its own keys (15.11.2026).
bool nfcLastSectorRefusedByCard();
// The chip's status of the last failed authentication in that read, for the
// log; NFC_AUTH_STATUS_NONE when none failed or no answer came back. The codes
// are the chip's own: 0x14 is a refusal on a PN532, 0x03 on a PN7160.
#define NFC_AUTH_STATUS_NONE 0xFF
uint8_t nfcLastAuthStatus();
// The last failed authentication in words, for a log line.
inline const char* nfcLastAuthWord() {
  return nfcLastSectorRefusedByCard() ? "refused by the card" : "no answer from the card";
}
bool nfcReadMifareBlock(uint8_t block, uint8_t data[16]);
// One authentication of a sector trailer, no retry and no reselect: the
// Creality writer probes which key a blank tag opens with, and a second try
// on a refused key only halts the card a second time.
bool nfcAuthMifareSector(int sector, const uint8_t key[6], const uint8_t uid[4],
                         uint8_t key_type);
// Writes one 16 byte block of the sector authenticated last.
bool nfcWriteMifareBlock(uint8_t block, const uint8_t data[16]);
bool nfcReadNtagPage(uint8_t page, uint8_t* data);
// One READ: the four pages from page on, 16 bytes, which the tag sends for
// every page read anyway. Past its last page a tag rolls over to page 0, so
// a caller uses only the pages it asked for (tagw::readPages()).
#define NFC_NTAG_PAGES_PER_READ  4
bool nfcReadNtag4Pages(uint8_t page, uint8_t out[16]);
bool nfcWriteNtagPage(uint8_t page, uint8_t* data);

// Leaves the reader searching, for a tag to wake the ESP from deep sleep over
// its IRQ line (the wake test, services/nfc_wake_test.h). PN532: an
// InListPassiveTarget whose answer is left pending, so IRQ falls when a card
// comes. PN7160: discovery with nothing left to read, so IRQ rises then.
bool nfcArmForWake();
// After a deep-sleep wake, with the reset wire verified: RSTPDN low for long
// enough to switch the PN532 and its field off, then high again. Without it
// the PN532 did not start again, or a tag on it stayed silent until it was
// moved (21.11.2026). Before nfcDetectChip(). False, and the pin untouched,
// unless the boot scan saw a PN532.
bool nfcPn532PowerCycle(TwoWire* wire, int8_t rstpdn_pin);
// Before deep sleep, for a PN532 whose reset wire is not used: aborts its
// search and sends PowerDown, waking on the next I2C frame. False unless the
// chip confirmed it (services/sleep_cuts.cpp).
bool nfcPn532PowerDown();

// How the tag commands since the last call went, by cause (see
// nfc_rf_counts.h); then zero. True for both chips.
bool nfcRfCountsTake(NfcRfCounts* out);
