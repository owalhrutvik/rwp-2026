// RWP — Open-loop velocity test, attempt #2
// ESP32-DevKitC WROOM-32E + SimpleFOC Mini (DRV8313) + 2208 80KV
// Pins per RWP-Project-ESP32-Pin-Plan.md §2. Limits per SimpleFOC Mini Ref §3.5.
// KEY FIX (field log 2026-07-10): SimpleFOC 2.4.0+ requires motor.loopFOC()
// in loop() even for open-loop modes. Without it: init OK, phases 0 V, no spin.

#include <SimpleFOC.h>

#define PIN_FOC_IN1   25
#define PIN_FOC_IN2   26
#define PIN_FOC_IN3   32
#define PIN_FOC_EN    33

BLDCMotor motor = BLDCMotor(7);  // 7 pole pairs — VERIFY by magnet count (still open on checklist)
BLDCDriver3PWM driver = BLDCDriver3PWM(PIN_FOC_IN1, PIN_FOC_IN2, PIN_FOC_IN3, PIN_FOC_EN);

Commander command = Commander(Serial);
void doTarget(char* cmd) { command.scalar(&motor.target, cmd); }

void setup() {
  Serial.begin(115200);
  SimpleFOCDebug::enable(&Serial);

  driver.voltage_power_supply = 12.0f;  // 3S nominal-ish; fine at 10–12.6 V
  driver.voltage_limit = 3.0f;          // commissioning limit, non-negotiable
  if (!driver.init()) { Serial.println("DRIVER INIT FAIL"); while (1) delay(100); }

  motor.linkDriver(&driver);
  motor.voltage_limit = 2.0f;           // ~75 mA into 26.5 Ω windings — gentle
  motor.controller = MotionControlType::velocity_openloop;

  if (!motor.init()) { Serial.println("MOTOR INIT FAIL"); while (1) delay(100); }

  command.add('T', doTarget, "target rad/s");
  motor.target = 0.0f;
  Serial.println("Ready. T3 to spin, T0 to stop, T-3 for reverse.");
}

void loop() {
  motor.loopFOC();   // <-- the line that cost two days. Required in 2.4.0+ even open-loop.
  motor.move();      // non-blocking; main chain stays unstarved
  command.run();
}
