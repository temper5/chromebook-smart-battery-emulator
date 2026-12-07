/*
 * Chromebook Smart Battery Emulator
 *
 * Tested on HP Chromebook 11A G6 EE (AMD Careena).
 * Emulates the HP GB02XL Smart Battery over SMBus.
 *
 * Hardware: Arduino Nano (ATmega168)
 * SMBus address: 0x0B (7-bit)
 *
 * This emulator reports static battery parameters.
 * It does not implement actual battery monitoring,
 * charging control or cell protection.
 *
 * https://github.com/temper5/chromebook-smart-battery-emulator
 */

#include <Wire.h>

#define BATTERY_ADDRESS 0x0B

volatile uint8_t requestedCommand = 0;
volatile uint16_t manufacturerSubcommand = 0;

// HP GB02XL emulated battery parameters.
// Nominal voltage: 7.7 V
// Design capacity: 6150 mAh
// Design energy: 47.3 Wh
// All reported values are static.

const uint16_t remainingCapacityAlarm = 615;
const uint16_t remainingTimeAlarm     = 10;
const uint16_t batteryMode            = 0x6001;

const int16_t  atRate                 = 0;
const uint16_t atRateOK               = 1;

const uint16_t temperature            = 2981; // 0.1 K (25.0 C)
const uint16_t voltage                = 8100; // mV

const int16_t current                 = 0; // mA
const int16_t averageCurrent          = 0;

const uint16_t maxError               = 1;

const uint16_t relativeSOC            = 80;
const uint16_t absoluteSOC            = 80;

const uint16_t remainingCapacity      = 4920;
const uint16_t fullCapacity           = 6150;

const uint16_t runTimeToEmpty         = 0xFFFF;
const uint16_t averageTimeToEmpty     = 0xFFFF;
const uint16_t averageTimeToFull      = 0xFFFF;

const uint16_t chargingCurrent        = 3300;
const uint16_t chargingVoltage        = 8800;

const uint16_t batteryStatus          = 0x00C0;

const uint16_t cycleCount             = 70;
const uint16_t designCapacity         = 6150;
const uint16_t designVoltage          = 7700;

const uint16_t specificationInfo      = 0x0031;

// 2019-05-04 SBS packed-date
const uint16_t manufactureDate        = 0x4EA4;

const uint16_t serialNumber           = 33939;

const uint32_t operationStatus = 0x0000038FUL;

// SMBus Packet Error Code (PEC).
// CRC-8 polynomial: 0x07 (x^8 + x^2 + x + 1).
uint8_t crc8_update(uint8_t crc, uint8_t data)
{
  crc ^= data;

  for (uint8_t i = 0; i < 8; i++) {
    if (crc & 0x80)
      crc = (crc << 1) ^ 0x07;
    else
      crc <<= 1;
  }

  return crc;
}

void sendWord(uint16_t value)
{
  uint8_t lo = lowByte(value);
  uint8_t hi = highByte(value);

  uint8_t pec = 0;

  // SMBus transaction:
  // Slave+W, Command, Slave+R, DataLow, DataHigh
  pec = crc8_update(pec, (BATTERY_ADDRESS << 1) | 0);
  pec = crc8_update(pec, requestedCommand);
  pec = crc8_update(pec, (BATTERY_ADDRESS << 1) | 1);
  pec = crc8_update(pec, lo);
  pec = crc8_update(pec, hi);

  Wire.write(lo);
  Wire.write(hi);
  Wire.write(pec);

  uint8_t reply[3] = { lo, hi, pec };
  logResponse(requestedCommand, reply, 3);
}

void sendString(const char *text)
{
  uint8_t len = strlen(text);

  uint8_t pec = 0;

  // SMBus Block Read PEC:
  // Slave+W, Command, Slave+R, Length, Data..., PEC

  pec = crc8_update(pec, (BATTERY_ADDRESS << 1) | 0);
  pec = crc8_update(pec, requestedCommand);
  pec = crc8_update(pec, (BATTERY_ADDRESS << 1) | 1);
  pec = crc8_update(pec, len);

  for (uint8_t i = 0; i < len; i++) {
    pec = crc8_update(pec, (uint8_t)text[i]);
  }

  Wire.write(len);
  Wire.write((const uint8_t *)text, len);
  Wire.write(pec);

  uint8_t reply[15];
  uint8_t replyLen = 0;
  reply[replyLen++] = len;
  for (uint8_t i = 0; i < len && replyLen < 14; i++)
    reply[replyLen++] = (uint8_t)text[i];
  reply[replyLen++] = pec;
  logResponse(requestedCommand, reply, replyLen);
}

void sendOperationStatus44()
{
  uint8_t len = 6;

  // ManufacturerBlockAccess response:
  // Length = 6
  // MAC = 0x0054
  // OperationStatus = 0x0000038F

  uint8_t d0 = 0x54;
  uint8_t d1 = 0x00;

  uint8_t d2 = (operationStatus >> 0)  & 0xFF;
  uint8_t d3 = (operationStatus >> 8)  & 0xFF;
  uint8_t d4 = (operationStatus >> 16) & 0xFF;
  uint8_t d5 = (operationStatus >> 24) & 0xFF;

  uint8_t pec = 0;

  pec = crc8_update(pec, (BATTERY_ADDRESS << 1) | 0);
  pec = crc8_update(pec, 0x44);
  pec = crc8_update(pec, (BATTERY_ADDRESS << 1) | 1);

  pec = crc8_update(pec, len);
  pec = crc8_update(pec, d0);
  pec = crc8_update(pec, d1);
  pec = crc8_update(pec, d2);
  pec = crc8_update(pec, d3);
  pec = crc8_update(pec, d4);
  pec = crc8_update(pec, d5);

  Wire.write(len);
  Wire.write(d0);
  Wire.write(d1);
  Wire.write(d2);
  Wire.write(d3);
  Wire.write(d4);
  Wire.write(d5);
  Wire.write(pec);

  uint8_t reply[8] = { len, d0, d1, d2, d3, d4, d5, pec };
  logResponse(0x44, reply, 8);
}

// ---------- Compact SMBus logger ----------
// Memory-efficient ring buffer for AVR microcontrollers.
// Each entry stores up to 8 bytes of transaction data.
// Read entries include the command byte and up to 7 response bytes.
// Longer block responses are truncated in the diagnostic log.
// The PEC of the OperationStatus response is reconstructed in loop().

struct LogEntry {
  uint8_t type;       // 'W' or 'R'
  uint8_t len;
  uint8_t data[8];
};

#define LOG_SIZE 16

volatile LogEntry logBuffer[LOG_SIZE];
volatile uint8_t logHead = 0;
volatile uint8_t logTail = 0;

void logWrite(const uint8_t *data, uint8_t len)
{
  uint8_t next = (logHead + 1) & (LOG_SIZE - 1);
  if (next == logTail) return;

  LogEntry &e = (LogEntry &)logBuffer[logHead];
  e.type = 'W';
  e.len = (len > 8) ? 8 : len;
  for (uint8_t i = 0; i < e.len; i++) e.data[i] = data[i];

  logHead = next;
}

void logResponse(uint8_t command, const uint8_t *data, uint8_t len)
{
  uint8_t next = (logHead + 1) & (LOG_SIZE - 1);
  if (next == logTail) return;

  LogEntry &e = (LogEntry &)logBuffer[logHead];
  e.type = 'R';
  e.data[0] = command;

  // One byte is reserved for command, so retain up to 7 response bytes.
  // For the special 0x44 reply (8 response bytes), the PEC is reconstructed
  // in loop() from the known OperationStatus reply instead of consuming SRAM.
  uint8_t copyLen = (len > 7) ? 7 : len;
  e.len = copyLen + 1;
  for (uint8_t i = 0; i < copyLen; i++) e.data[i + 1] = data[i];

  logHead = next;
}

// ---------- I2C callbacks ----------

void receiveEvent(int count)
{
  uint8_t buf[8];
  uint8_t n = 0;

  while (Wire.available()) {
    uint8_t b = Wire.read();

    if (n < sizeof(buf))
      buf[n++] = b;
  }

  if (n > 0) {
    requestedCommand = buf[0];

    // ManufacturerAccess command:
    // 00 54 00 = OperationStatus (0x0054)
    if (n >= 3 && buf[0] == 0x00) {
      manufacturerSubcommand =
          ((uint16_t)buf[2] << 8) | buf[1];
    }

    logWrite(buf, n);
  }
}

void requestEvent()
{
  // OperationStatus selected by ManufacturerAccess (00 54 00).
  // Chromebook reads the response through ManufacturerBlockAccess (0x44).
  if (manufacturerSubcommand == 0x0054 && requestedCommand == 0x44) {
    sendOperationStatus44();
    return;
  }

  switch (requestedCommand) {

    case 0x01: sendWord(remainingCapacityAlarm); break;
    case 0x02: sendWord(remainingTimeAlarm); break;
    case 0x03: sendWord(batteryMode); break;
    case 0x04: sendWord((uint16_t)atRate); break;

    case 0x07: sendWord(atRateOK); break;

    case 0x08: sendWord(temperature); break;
    case 0x09: sendWord(voltage); break;
    case 0x0A: sendWord((uint16_t)current); break;
    case 0x0B: sendWord((uint16_t)averageCurrent); break;
    case 0x0C: sendWord(maxError); break;

    case 0x0D: sendWord(relativeSOC); break;
    case 0x0E: sendWord(absoluteSOC); break;
    case 0x0F: sendWord(remainingCapacity); break;
    case 0x10: sendWord(fullCapacity); break;

    case 0x11: sendWord(runTimeToEmpty); break;
    case 0x12: sendWord(averageTimeToEmpty); break;
    case 0x13: sendWord(averageTimeToFull); break;

    case 0x14: sendWord(chargingCurrent); break;
    case 0x15: sendWord(chargingVoltage); break;

    case 0x16: sendWord(batteryStatus); break;
    case 0x17: sendWord(cycleCount); break;
    case 0x18: sendWord(designCapacity); break;
    case 0x19: sendWord(designVoltage); break;
    case 0x1A: sendWord(specificationInfo); break;
    case 0x1B: sendWord(manufactureDate); break;
    case 0x1C: sendWord(serialNumber); break;

    case 0x20: sendString("333-17-DA-A"); break; // ManufacturerName
    case 0x21: sendString("GB02047XL"); break; // DeviceName
    case 0x22: sendString("LION"); break; // DeviceChemistry

    default:
      sendWord(0);
      break;
  }
}

void setup()
{
  Serial.begin(115200);

  // Arduino SMBus/I2C slave 0x0B
  Wire.begin(BATTERY_ADDRESS);

  // Disable internal pull-up resistors on SDA and SCL.
  // Use the pull-up resistors provided by the host SMBus.
  digitalWrite(A4, LOW);
  digitalWrite(A5, LOW);

  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);

  Serial.println("GB02XL battery emulator");
  Serial.println("SMBus slave address: 0x0B");
}

// ---------- Print outside ISR ----------

void loop()
{
  while (logTail != logHead) {
    uint8_t type, len, data[8];

    noInterrupts();
    type = logBuffer[logTail].type;
    len  = logBuffer[logTail].len;
    for (uint8_t i = 0; i < len; i++) data[i] = logBuffer[logTail].data[i];
    logTail = (logTail + 1) & (LOG_SIZE - 1);
    interrupts();

    Serial.print((char)type);
    Serial.print(F(": "));

    if (type == 'R' && len >= 2) {
      uint8_t cmd = data[0];
      if (cmd < 0x10) Serial.print('0');
      Serial.print(cmd, HEX);
      Serial.print(F(" -> "));

      for (uint8_t i = 1; i < len; i++) {
        if (data[i] < 0x10) Serial.print('0');
        Serial.print(data[i], HEX);
        Serial.print(' ');
      }

      // 0x44 has 8 response bytes; compact buffer stores the first 7.
      // Print the known PEC as the eighth byte so the diagnostic line is complete.
      if (cmd == 0x44 && manufacturerSubcommand == 0x0054) {
        uint8_t pec = 0;
        const uint8_t r[] = { 0x16, 0x44, 0x17, 0x06, 0x54, 0x00,
                              (uint8_t)(operationStatus),
                              (uint8_t)(operationStatus >> 8),
                              (uint8_t)(operationStatus >> 16),
                              (uint8_t)(operationStatus >> 24) };
        for (uint8_t i = 0; i < sizeof(r); i++) pec = crc8_update(pec, r[i]);
        if (pec < 0x10) Serial.print('0');
        Serial.print(pec, HEX);
        Serial.print(' ');
      }
    } else {
      for (uint8_t i = 0; i < len; i++) {
        if (data[i] < 0x10) Serial.print('0');
        Serial.print(data[i], HEX);
        Serial.print(' ');
      }
    }

    Serial.println();
  }
}
