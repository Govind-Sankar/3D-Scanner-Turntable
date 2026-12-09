/*
    ARDUINO VL53L0X 3D SCANNER
    Hardware: Arduino Uno, 2x BYJ-48 stepper motors, 2x ULN2003 drivers, VL53L0X distance sensor
    Wiring:
      ROTATION MOTOR: IN1 -> D2, IN2 -> D3, IN3 -> D4, IN4 -> D5
      VERTICAL MOTOR: IN1 -> D6, IN2 -> D7, IN3 -> D8, IN4 -> D9
      VL53L0X: SDA -> A4, SCL -> A5, VIN -> 5V, GND -> GND
    
    IMPORTANT: The vertical axis should have hanical limits or limit switches. This program assumes the carriage starts at a known position.
*/

#include <Wire.h>
#include <Adafruit_VL53L0X.h>

// Pin Configuration
const int ROT_IN1 = 2, ROT_IN2 = 3, ROT_IN3 = 4, ROT_IN4 = 5;
const int VERT_IN1 = 6, VERT_IN2 = 7, VERT_IN3 = 8, VERT_IN4 = 9;

// BYJ-48 typically uses approximately 4096 half-steps for one output shaft revolution.
// Start with 4096. Calibrate Later.
const long ROTATION_STEPS_PER_REV = 4096;

// Number of angular measurements per revolution.
// Example: 360 points = approximately 1 degree per measurement, 180 points = approximately 2 degrees, 90 points  = approximately 4 degrees
const int ANGLE_POINTS = 360;

// Number of motor steps between measurements.
const int VERTICAL_STEP_SIZE = 100;
// Number of vertical positions.
// Example: 40 positions × 100 steps = 4000 steps total.
const int VERTICAL_POINTS = 40;

// Delay between motor half-steps.
// Smaller = faster. Increase this if your motor skips steps.
const int MOTOR_STEP_DELAY_MS = 2;

// Delay after motor movement before measuring.
// Gives the scanner time to stop vibrating.
const int SENSOR_SETTLE_TIME_MS = 50;

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

class BYJ48 {
  private:
    int pins[4];
    // Half-step sequence for BYJ-48
    const uint8_t sequence[8][4] = {
      {1, 0, 0, 0},
      {1, 1, 0, 0},
      {0, 1, 0, 0},
      {0, 1, 1, 0},
      {0, 0, 1, 0},
      {0, 0, 1, 1},
      {0, 0, 0, 1},
      {1, 0, 0, 1}
    };
    int sequenceIndex = 0;
  public:
    BYJ48(int p1, int p2, int p3, int p4) {
      pins[0] = p1;
      pins[1] = p2;
      pins[2] = p3;
      pins[3] = p4;
    }

    void begin() {
      for (int i = 0; i < 4; i++) {
        pinMode(pins[i], OUTPUT);
        digitalWrite(pins[i], LOW);
      }
    }

    void release() {
      for (int i = 0; i < 4; i++) {
        digitalWrite(pins[i], LOW);
      }
    }

    void step(int direction) {
      sequenceIndex += direction;
      if (sequenceIndex >= 8)
        sequenceIndex = 0;
      if (sequenceIndex < 0)
        sequenceIndex = 7;
      for (int i = 0; i < 4; i++) {
        digitalWrite(
          pins[i],
          sequence[sequenceIndex][i]
        );
      }
      delay(MOTOR_STEP_DELAY_MS);
    }

    void move(long steps) {
      int direction;
      if (steps >= 0)
        direction = 1;
      else
        direction = -1;
      steps = abs(steps);
      for (long i = 0; i < steps; i++) {
        step(direction);
      }
      release();
    }
};

// MOTOR OBJECTS
BYJ48 rotationMotor(ROT_IN1, ROT_IN2, ROT_IN3, ROT_IN4);
BYJ48 verticalMotor(VERT_IN1, VERT_IN2, VERT_IN3, VERT_IN4);

// Current estimated positions.
// These are software positions; there are no encoders.
long rotationPosition = 0;
long verticalPosition = 0;

int readDistance() {
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);
  if (measure.RangeStatus != 4) {
    // Return distance in millimeters
    return measure.RangeMilliMeter;
  }
  // Sensor out of range
  return -1;
}

void rotateSteps(long steps) {
  rotationMotor.move(steps);
  rotationPosition += steps;
}


void rotateToPosition(long target) {
  long difference = target - rotationPosition;
  rotateSteps(difference);
}

void rotateOneRevolution() {
  rotateSteps(ROTATION_STEPS_PER_REV);
}

void moveVertical(long steps) {
  /*
     ToDo: Add limit-switch checking here Later. For example:
     if (steps > 0 && upperLimitTriggered())
         return;
     if (steps < 0 && lowerLimitTriggered())
         return;
  */
  verticalMotor.move(steps);
  verticalPosition += steps;
}

void moveVerticalUp() {
  moveVertical(VERTICAL_STEP_SIZE);
}

void moveVerticalDown() {
  moveVertical(-VERTICAL_STEP_SIZE);
}

bool initializeSensor() {
  Serial.println(F("Initializing VL53L0X..."));
  if (!lox.begin()) {
    Serial.println(F("ERROR: VL53L0X not detected."));
    return false;
  }
  Serial.println(F("VL53L0X OK."));
  return true;
}

void measurePoint(int verticalIndex, int angleIndex) {
  int distance = readDistance();
  Serial.print(verticalIndex);
  Serial.print(",");
  Serial.print(angleIndex);
  Serial.print(",");
  Serial.println(distance);
}

void scanRotation(int verticalIndex) {
  Serial.print(F("Scanning vertical level "));
  Serial.println(verticalIndex);
  // Make sure we are starting from zero degrees.
  rotateToPosition(0);
  // Number of motor steps between measurements.
  long stepsPerAngle = ROTATION_STEPS_PER_REV / ANGLE_POINTS;
  for (int angle = 0; angle < ANGLE_POINTS; angle++) {
    delay(SENSOR_SETTLE_TIME_MS);
    measurePoint(verticalIndex, angle);
    // Move to next angle.
    rotateSteps(stepsPerAngle);
  }
  // Return rotation platform to zero.
  rotateToPosition(0);
}

void performScan() {
  Serial.println(F(""));
  Serial.println(F("STARTING SCAN"));
  Serial.println(F("Z(HEIGHT),ANGLE,DISTANCE_MM"));
  // Start at vertical position zero.
  verticalPosition = 0;
  // Scan every vertical level.
  for (int z = 0; z < VERTICAL_POINTS; z++) {
    // Scan entire 360 degree rotation.
    scanRotation(z);
    // Move sensor upward for next layer.
    // Don't move after the final layer.
    if (z < VERTICAL_POINTS - 1) {
      moveVertical(VERTICAL_STEP_SIZE);
    }
  }
  moveVertical(-verticalPosition);
  Serial.println(F(""));
  Serial.println(F("SCAN COMPLETE"));
}

void setup() {
  Serial.begin(115200);
  // Give USB serial monitor time to connect.
  delay(1000);
  Serial.println(F(""));
  Serial.println(F("3D SCANNER"));
  Serial.println(F("=========="));
  // Initialize motors.
  rotationMotor.begin();
  verticalMotor.begin();
  // Initialize I2C and sensor.
  Wire.begin();
  if (!initializeSensor()) {
    // Stop here if sensor isn't detected.
    while (1) {
      rotationMotor.release();
      verticalMotor.release();
      delay(1000);
    }
  }
  Serial.println(F(""));
  Serial.println(F("Scanner ready."));
  Serial.println(F("Send 'S' to start scan."));
}

void loop() {
  if (Serial.available()) {
    char command = Serial.read();
    // Start scan
    if (command == 'S' || command == 's') {
      performScan();
      Serial.println(F(""));
      Serial.println(F("Ready for next scan."));
    }
    // Manual rotation test
    else if (command == 'R' || command == 'r') {
      Serial.println(F("Rotating 1 revolution..."));
      rotateOneRevolution();
      Serial.println(F("Done."));
    }
    // Manual vertical UP test
    else if (command == 'U' || command == 'u') {
      Serial.println(F("Moving vertical UP..."));
      moveVerticalUp();
      Serial.println(F("Done."));
    }
    // Manual vertical DOWN test
    else if (command == 'D' || command == 'd') {
      Serial.println(F("Moving vertical DOWN..."));
      moveVerticalDown();
      Serial.println(F("Done."));
    }
    // Single sensor measurement
    else if (command == 'M' || command == 'm') {
      int distance = readDistance();
      Serial.print(F("Distance: "));
      if (distance >= 0) {
        Serial.print(distance);
        Serial.println(F(" mm"));
      } else {
        Serial.println(F("OUT OF RANGE"));
      }
    }
  }
}
