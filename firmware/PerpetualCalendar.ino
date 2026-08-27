/*
  ESP32 perpetual calendar: three 28BYJ-48 / ULN2003 motors and Hall indexes.
  Set Wi-Fi credentials and timezone values before uploading.
*/
#include <WiFi.h>
#include <time.h>

constexpr char WIFI_SSID[] = "YOUR_WIFI_NAME";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
// POSIX timezone example: US Eastern with automatic daylight-saving transitions.
// Replace with your local POSIX TZ string (for example, "UTC0" for UTC).
constexpr char TIME_ZONE[] = "EST5EDT,M3.2.0/2,M11.1.0/2";
constexpr char NTP_SERVER[] = "pool.ntp.org";

constexpr int HALF_STEP_SEQUENCE[8][4] = {
  {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
  {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}
};
constexpr unsigned long STEP_DELAY_US = 1200;
constexpr unsigned long HOME_TIMEOUT_STEPS = 12000;

struct Ring {
  const char* name;
  uint8_t pins[4];
  uint8_t hallPin;
  uint8_t slots;
  long stepsPerRingRev;
  int homeOffsetSteps;
  int currentSlot;
  uint8_t phase;
};

Ring dayRing     = {"day",     {13, 14, 16, 17}, 32, 31, 4096, 0, -1, 0};
Ring monthRing   = {"month",   {18, 19, 21, 22}, 33, 12, 4096, 0, -1, 0};
Ring weekdayRing = {"weekday", {23, 25, 26, 27}, 34,  7, 4096, 0, -1, 0};
Ring* rings[] = {&dayRing, &monthRing, &weekdayRing};

int lastDay = -1, lastMonth = -1, lastWeekday = -1;
unsigned long lastNtpSync = 0;
constexpr unsigned long NTP_RESYNC_MS = 15UL * 60UL * 1000UL;
constexpr unsigned long DATE_CHECK_MS = 10000;

bool hallActive(const Ring& ring) {
  return digitalRead(ring.hallPin) == LOW;
}

void releaseMotor(Ring& ring) {
  for (uint8_t pin : ring.pins) digitalWrite(pin, LOW);
}

void step(Ring& ring, bool forward) {
  ring.phase = forward ? (ring.phase + 1) % 8 : (ring.phase + 7) % 8;
  for (uint8_t coil = 0; coil < 4; ++coil)
    digitalWrite(ring.pins[coil], HALF_STEP_SEQUENCE[ring.phase][coil]);
  delayMicroseconds(STEP_DELAY_US);
}

void moveSteps(Ring& ring, long count, bool forward) {
  for (long i = 0; i < count; ++i) step(ring, forward);
  releaseMotor(ring);
}

long slotToSteps(const Ring& ring, int slot) {
  // Absolute rounding distributes fractional steps evenly across the revolution.
  return lroundf((float)slot * ring.stepsPerRingRev / ring.slots);
}

bool homeRing(Ring& ring) {
  Serial.printf("Homing %s ring...\n", ring.name);
  unsigned long count = 0;
  // Clear the magnet if the machine restarted while sitting on its index.
  while (hallActive(ring) && count++ < HOME_TIMEOUT_STEPS) step(ring, true);
  if (hallActive(ring)) {
    releaseMotor(ring);
    Serial.printf("ERROR: %s Hall sensor remains active\n", ring.name);
    return false;
  }
  // Find the next leading edge of the magnet's Hall window.
  count = 0;
  while (!hallActive(ring) && count++ < HOME_TIMEOUT_STEPS) step(ring, true);
  releaseMotor(ring);
  if (count >= HOME_TIMEOUT_STEPS) {
    Serial.printf("ERROR: %s Hall sensor not found\n", ring.name);
    return false;
  }
  if (ring.homeOffsetSteps != 0)
    moveSteps(ring, abs(ring.homeOffsetSteps), ring.homeOffsetSteps > 0);
  ring.currentSlot = 0;
  return true;
}

void moveToSlot(Ring& ring, int targetSlot) {
  if (ring.currentSlot < 0 && !homeRing(ring)) return;
  targetSlot %= ring.slots;
  if (targetSlot < 0) targetSlot += ring.slots;
  long current = slotToSteps(ring, ring.currentSlot);
  long target = slotToSteps(ring, targetSlot);
  long delta = target - current;
  if (delta < 0) delta += ring.stepsPerRingRev;
  if (delta > 0) moveSteps(ring, delta, true);
  ring.currentSlot = targetSlot;
  Serial.printf("%s -> slot %d\n", ring.name, targetSlot);
}

bool connectAndSyncTime() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    unsigned long started = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) delay(250);
  }
  if (WiFi.status() != WL_CONNECTED) return false;
  setenv("TZ", TIME_ZONE, 1);
  tzset();
  configTime(0, 0, NTP_SERVER);
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10000)) return false;
  lastNtpSync = millis();
  return true;
}

void displayToday() {
  struct tm now;
  if (!getLocalTime(&now, 1000)) return;
  int day = now.tm_mday;             // 1–31
  int month = now.tm_mon + 1;        // 1–12
  int weekday = (now.tm_wday + 6) % 7; // tm_wday: Sun=0; calendar: Mon=0
  if (day == lastDay && month == lastMonth && weekday == lastWeekday) return;

  Serial.printf("Date: %04d-%02d-%02d\n", now.tm_year + 1900, month, day);
  moveToSlot(dayRing, day - 1);
  moveToSlot(monthRing, month - 1);
  moveToSlot(weekdayRing, weekday);
  lastDay = day;
  lastMonth = month;
  lastWeekday = weekday;
}

void setup() {
  Serial.begin(115200);
  for (Ring* ring : rings) {
    for (uint8_t pin : ring->pins) pinMode(pin, OUTPUT);
    pinMode(ring->hallPin, ring->hallPin == 34 ? INPUT : INPUT_PULLUP);
    releaseMotor(*ring);
  }
  connectAndSyncTime();
  for (Ring* ring : rings) homeRing(*ring);
  displayToday();
}

void loop() {
  if (millis() - lastNtpSync > NTP_RESYNC_MS) connectAndSyncTime();
  displayToday();
  delay(DATE_CHECK_MS);
}
