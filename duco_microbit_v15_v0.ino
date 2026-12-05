#include <Arduino.h>
#include <stdint.h>
#include <string.h>

#ifndef DUCO_PROTOCOL_MODE
#define DUCO_PROTOCOL_MODE 1
#endif
#ifndef DUCO_DIAGNOSTIC_MODE
#define DUCO_DIAGNOSTIC_MODE 0
#endif
#ifndef DUCO_RUN_SELFTEST
#define DUCO_RUN_SELFTEST 0
#endif

#if !defined(NRF_FICR)
#error "This firmware requires the nRF51 FICR device identifier."
#endif

static const uint8_t kHashBytes = 20;
static const uint8_t kHashHexChars = 40;
static const uint8_t kMaxFieldChars = 40;
static const uint8_t kSerialBudget = 128;
static const char kHexDigits[] = "0123456789abcdef";
static const char kUpperHexDigits[] = "0123456789ABCDEF";

struct Job {
  char previousHash[kHashHexChars + 1];
  char targetHash[kHashHexChars + 1];
  uint32_t difficulty;
};

struct Field {
  char value[kMaxFieldChars + 1];
  uint8_t length;
  bool overflow;
};

static Field fieldWindow[3];
static char currentField[kMaxFieldChars + 1];
static uint8_t currentFieldLength = 0;
static bool currentFieldOverflow = false;
static uint8_t nextFieldSlot = 0;
static uint8_t fieldsSeen = 0;

static Job pendingJob;
static Job activeJob;
static bool pendingReady = false;
static bool active = false;
static uint32_t nextNonce = 0;
static uint32_t lastNonce = 0;
static bool searchExhausted = false;
static uint32_t jobStartMicros = 0;

static inline uint32_t rotateLeft(uint32_t value, uint8_t bits) {
  return (value << bits) | (value >> (32U - bits));
}

static void sha1OneBlock(const uint8_t *message, uint8_t length, uint8_t digest[kHashBytes]) {
  uint32_t words[16];
  uint32_t state[5] = {
    0x67452301UL, 0xefcdab89UL, 0x98badcfeUL,
    0x10325476UL, 0xc3d2e1f0UL
  };
  uint8_t block[64];

  memset(block, 0, sizeof(block));
  if (length != 0) {
    memcpy(block, message, length);
  }
  block[length] = 0x80;
  const uint32_t bitLength = (uint32_t)length * 8UL;
  block[60] = (uint8_t)(bitLength >> 24);
  block[61] = (uint8_t)(bitLength >> 16);
  block[62] = (uint8_t)(bitLength >> 8);
  block[63] = (uint8_t)bitLength;

  for (uint8_t i = 0; i < 16; ++i) {
    const uint8_t offset = (uint8_t)(i * 4U);
    words[i] = ((uint32_t)block[offset] << 24) |
               ((uint32_t)block[offset + 1] << 16) |
               ((uint32_t)block[offset + 2] << 8) |
               (uint32_t)block[offset + 3];
  }

  uint32_t a = state[0];
  uint32_t b = state[1];
  uint32_t c = state[2];
  uint32_t d = state[3];
  uint32_t e = state[4];

  for (uint8_t i = 0; i < 80; ++i) {
    if (i >= 16) {
      words[i & 15U] = rotateLeft(
          words[(i - 3U) & 15U] ^ words[(i - 8U) & 15U] ^
          words[(i - 14U) & 15U] ^ words[(i - 16U) & 15U], 1);
    }

    uint32_t function;
    uint32_t constant;
    if (i < 20) {
      function = (b & c) | ((~b) & d);
      constant = 0x5a827999UL;
    } else if (i < 40) {
      function = b ^ c ^ d;
      constant = 0x6ed9eba1UL;
    } else if (i < 60) {
      function = (b & c) | (b & d) | (c & d);
      constant = 0x8f1bbcdcUL;
    } else {
      function = b ^ c ^ d;
      constant = 0xca62c1d6UL;
    }

    const uint32_t temporary =
        rotateLeft(a, 5) + function + e + constant + words[i & 15U];
    e = d;
    d = c;
    c = rotateLeft(b, 30);
    b = a;
    a = temporary;
  }

  state[0] += a;
  state[1] += b;
  state[2] += c;
  state[3] += d;
  state[4] += e;
  for (uint8_t i = 0; i < 5; ++i) {
    const uint32_t word = state[i];
    const uint8_t offset = (uint8_t)(i * 4U);
    digest[offset] = (uint8_t)(word >> 24);
    digest[offset + 1] = (uint8_t)(word >> 16);
    digest[offset + 2] = (uint8_t)(word >> 8);
    digest[offset + 3] = (uint8_t)word;
  }
}

static bool hashMatchesTarget(const uint8_t digest[kHashBytes], const char target[kHashHexChars + 1]) {
  for (uint8_t i = 0; i < kHashBytes; ++i) {
    if (kHexDigits[digest[i] >> 4] != target[i * 2] ||
        kHexDigits[digest[i] & 0x0f] != target[i * 2 + 1]) {
      const char high = (char)((target[i * 2] >= 'A' && target[i * 2] <= 'F')
                                   ? target[i * 2] + ('a' - 'A')
                                   : target[i * 2]);
      const char low = (char)((target[i * 2 + 1] >= 'A' && target[i * 2 + 1] <= 'F')
                                  ? target[i * 2 + 1] + ('a' - 'A')
                                  : target[i * 2 + 1]);
      if (kHexDigits[digest[i] >> 4] != high ||
          kHexDigits[digest[i] & 0x0f] != low) {
        return false;
      }
    }
  }
  return true;
}

static bool isHexHash(const Field &field) {
  if (field.overflow || field.length != kHashHexChars) {
    return false;
  }
  for (uint8_t i = 0; i < kHashHexChars; ++i) {
    const char c = field.value[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
          (c >= 'A' && c <= 'F'))) {
      return false;
    }
  }
  return true;
}

static bool parseDifficulty(const Field &field, uint32_t *difficulty) {
  if (field.overflow || field.length == 0 || field.length > 10) {
    return false;
  }
  uint32_t value = 0;
  for (uint8_t i = 0; i < field.length; ++i) {
    const char c = field.value[i];
    if (c < '0' || c > '9') {
      return false;
    }
    const uint8_t digit = (uint8_t)(c - '0');
    if (value > (UINT32_MAX - digit) / 10UL) {
      return false;
    }
    value = value * 10UL + digit;
  }
  *difficulty = value;
  return true;
}

static bool sameJob(const Job &left, const Job &right) {
  return left.difficulty == right.difficulty &&
         strcmp(left.previousHash, right.previousHash) == 0 &&
         strcmp(left.targetHash, right.targetHash) == 0;
}

static void acceptCompletedField() {
  Field &field = fieldWindow[nextFieldSlot];
  field.length = currentFieldLength;
  field.overflow = currentFieldOverflow;
  memcpy(field.value, currentField, currentFieldLength);
  field.value[currentFieldLength] = '\0';

  const uint8_t completedSlot = nextFieldSlot;
  nextFieldSlot = (uint8_t)((nextFieldSlot + 1U) % 3U);
  if (fieldsSeen < 3) {
    ++fieldsSeen;
  }
  currentFieldLength = 0;
  currentFieldOverflow = false;
  currentField[0] = '\0';

  if (fieldsSeen < 3) {
    return;
  }

  const uint8_t firstSlot = (uint8_t)((completedSlot + 1U) % 3U);
  const uint8_t secondSlot = (uint8_t)((completedSlot + 2U) % 3U);
  const Field &previous = fieldWindow[firstSlot];
  const Field &target = fieldWindow[secondSlot];
  const Field &difficulty = fieldWindow[completedSlot];
  if (!isHexHash(previous) || !isHexHash(target)) {
    return;
  }

  Job candidate;
  if (!parseDifficulty(difficulty, &candidate.difficulty)) {
    return;
  }
  memcpy(candidate.previousHash, previous.value, kHashHexChars + 1);
  memcpy(candidate.targetHash, target.value, kHashHexChars + 1);

  if ((active && sameJob(candidate, activeJob)) ||
      (pendingReady && sameJob(candidate, pendingJob))) {
    return;
  }
  pendingJob = candidate;
  pendingReady = true;
}

static void receiveByte(uint8_t byteValue) {
  if (byteValue == ',') {
    acceptCompletedField();
    return;
  }
  if (byteValue == '\r' || byteValue == '\n') {
    if (currentFieldLength == 0 && !currentFieldOverflow) {
      return;
    }
    currentFieldOverflow = true;
    return;
  }
  if (byteValue < 0x20 || byteValue > 0x7e) {
    currentFieldOverflow = true;
    return;
  }
  if (currentFieldLength >= kMaxFieldChars) {
    currentFieldOverflow = true;
    return;
  }
  currentField[currentFieldLength++] = (char)byteValue;
  currentField[currentFieldLength] = '\0';
}

static void serviceSerialInput() {
  uint8_t budget = kSerialBudget;
  while (budget != 0 && Serial.available() > 0) {
    receiveByte((uint8_t)Serial.read());
    --budget;
  }
}

static void beginPendingJob() {
  activeJob = pendingJob;
  pendingReady = false;
  active = true;
  nextNonce = 0;
  lastNonce = activeJob.difficulty > UINT32_MAX / 100UL
                  ? UINT32_MAX
                  : activeJob.difficulty * 100UL;
  searchExhausted = false;
  jobStartMicros = (uint32_t)micros();
}

static uint8_t decimalToAscii(uint32_t value, char output[11]) {
  char reverse[10];
  uint8_t length = 0;
  do {
    reverse[length++] = (char)('0' + (value % 10UL));
    value /= 10UL;
  } while (value != 0 && length < sizeof(reverse));
  for (uint8_t i = 0; i < length; ++i) {
    output[i] = reverse[length - 1U - i];
  }
  output[length] = '\0';
  return length;
}

static void writeBinary(uint32_t value) {
  uint32_t mask = 0x80000000UL;
  while (mask != 0 && (value & mask) == 0) {
    mask >>= 1;
  }
  if (mask == 0) {
    Serial.write((uint8_t)'0');
    return;
  }
  while (mask != 0) {
    Serial.write((uint8_t)(((value & mask) != 0) ? '1' : '0'));
    mask >>= 1;
  }
}

static void writeBoardId() {
  Serial.write((const uint8_t *)"DUCOID", 6);
  const uint32_t words[2] = {
    NRF_FICR->DEVICEID[0],
    NRF_FICR->DEVICEID[1]
  };
  for (uint8_t word = 0; word < 2; ++word) {
    for (int8_t shift = 28; shift >= 0; shift -= 4) {
      Serial.write((uint8_t)kUpperHexDigits[(words[word] >> shift) & 0x0f]);
    }
  }
}

static void sendResult(uint32_t nonce, uint32_t elapsedMicros) {
  writeBinary(nonce);
  Serial.write((uint8_t)',');
  writeBinary(elapsedMicros);
  Serial.write((uint8_t)',');
  writeBoardId();
  Serial.write((uint8_t)'\n');
}

static bool hashNonce(uint32_t nonce, uint8_t digest[kHashBytes]) {
  uint8_t message[kHashHexChars + 10];
  char nonceText[11];
  const uint8_t nonceLength = decimalToAscii(nonce, nonceText);
  memcpy(message, activeJob.previousHash, kHashHexChars);
  memcpy(message + kHashHexChars, nonceText, nonceLength);
  sha1OneBlock(message, (uint8_t)(kHashHexChars + nonceLength), digest);
  return hashMatchesTarget(digest, activeJob.targetHash);
}

static void mineOneCandidate() {
  if (pendingReady) {
    active = false;
    beginPendingJob();
  }
  if (!active) {
    return;
  }

  bool found = false;
  uint32_t solvedNonce = 0;
  uint8_t digest[kHashBytes];
  if (!searchExhausted) {
    solvedNonce = nextNonce;
    found = hashNonce(solvedNonce, digest);
    if (nextNonce == lastNonce) {
      searchExhausted = true;
    } else {
      ++nextNonce;
    }
  }

  serviceSerialInput();
  if (pendingReady) {
    active = false;
    return;
  }

  if (found || searchExhausted) {
    const uint32_t elapsed = (uint32_t)micros() - jobStartMicros;
    sendResult(found ? solvedNonce : 0, elapsed);
    active = false;
  }
}

static void sha1ToHex(const uint8_t digest[kHashBytes], char output[kHashHexChars + 1]) {
  for (uint8_t i = 0; i < kHashBytes; ++i) {
    output[i * 2] = kHexDigits[digest[i] >> 4];
    output[i * 2 + 1] = kHexDigits[digest[i] & 0x0f];
  }
  output[kHashHexChars] = '\0';
}

static bool sha1SelfTest() {
  static const uint8_t expectedEmpty[kHashBytes] = {
    0xda,0x39,0xa3,0xee,0x5e,0x6b,0x4b,0x0d,0x32,0x55,
    0xbf,0xef,0x95,0x60,0x18,0x90,0xaf,0xd8,0x07,0x09
  };
  static const uint8_t expectedAbc[kHashBytes] = {
    0xa9,0x99,0x3e,0x36,0x47,0x06,0x81,0x6a,0xba,0x3e,
    0x25,0x71,0x78,0x50,0xc2,0x6c,0x9c,0xd0,0xd8,0x9d
  };
  static const char startupPrevious[] = "ba29a15896fd2d792d5c4b60668bf2b9feebc51d";
  static const char startupExpected[] = "d0beba883d7e8cd119ea2b0e09b78f60f29e0968";
  static const char zeroNonceExpected[] = "eef42ae8318b13a6dc80d10bd8d7fa39e7525844";
  static const char maxNonceExpected[] = "048b98c3b5e58e1237f6ba68b73a9b113a6c0a3e";
  uint8_t digest[kHashBytes];
  char actual[kHashHexChars + 1];
  static const uint8_t abc[] = {'a', 'b', 'c'};

  sha1OneBlock(NULL, 0, digest);
  if (memcmp(digest, expectedEmpty, kHashBytes) != 0) {
    return false;
  }
  sha1OneBlock(abc, sizeof(abc), digest);
  if (memcmp(digest, expectedAbc, kHashBytes) != 0) {
    return false;
  }

  uint8_t message[kHashHexChars + 10];
  memcpy(message, startupPrevious, kHashHexChars);
  memcpy(message + kHashHexChars, "50", 2);
  sha1OneBlock(message, kHashHexChars + 2, digest);
  sha1ToHex(digest, actual);
  if (strcmp(actual, startupExpected) != 0) {
    return false;
  }

  memset(message, '0', kHashHexChars);
  memcpy(message + kHashHexChars, "0", 1);
  sha1OneBlock(message, kHashHexChars + 1, digest);
  sha1ToHex(digest, actual);
  if (strcmp(actual, zeroNonceExpected) != 0) {
    return false;
  }

  memcpy(message + kHashHexChars, "4294967295", 10);
  sha1OneBlock(message, kHashHexChars + 10, digest);
  sha1ToHex(digest, actual);
  if (strcmp(actual, maxNonceExpected) != 0) {
    return false;
  }

  memcpy(message, startupPrevious, kHashHexChars);
  memcpy(message + kHashHexChars, "50", 2);
  sha1OneBlock(message, kHashHexChars + 2, digest);
  sha1ToHex(digest, actual);
  return strcmp(actual, startupExpected) == 0;
}

void setup() {
  Serial.begin(115200);
#if DUCO_RUN_SELFTEST
  const bool passed = sha1SelfTest();
#if DUCO_PROTOCOL_MODE
  (void)passed;
#else
  Serial.println(passed ? F("SELFTEST PASS") : F("SELFTEST FAIL"));
#endif
#endif
}

void loop() {
  serviceSerialInput();
  mineOneCandidate();
}
