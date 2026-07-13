#include <SoftwareSerial.h>

// --- Bluetooth Setup ---
SoftwareSerial bt(2, 3); // RX, TX

// --- Motor Pin Definitions ---
// Front Left (Motor 1)
#define FL_EN 5
#define FL_IN1 4
#define FL_IN2 7

// Front Right (Motor 2)
#define FR_EN 6
#define FR_IN3 8
#define FR_IN4 A0

// Rear Left (Motor 3)
#define RL_EN 9
#define RL_IN1 11
#define RL_IN2 12

// Rear Right (Motor 4)
#define RR_EN 10
#define RR_IN3 A1
#define RR_IN4 A2

// --- LED Pin Definitions ---
#define RED_LED A3
#define WHITE_LED A4

// --- State Tracking & Timing ---
enum RobotState { STOPPED, MOVING, BACKWARD };
RobotState currentState = STOPPED;

unsigned long previousMillis = 0;
const long blinkInterval = 250; // LED blink speed in milliseconds
bool ledState = false;

int motorSpeed = 180; // PWM Speed (0-255)

void setup() {
  Serial.begin(9600);   // For Serial Monitor / Debugging
  bt.begin(9600); // For HC-05

  // Initialize Motor Pins
  pinMode(FL_EN, OUTPUT); pinMode(FL_IN1, OUTPUT); pinMode(FL_IN2, OUTPUT);
  pinMode(FR_EN, OUTPUT); pinMode(FR_IN3, OUTPUT); pinMode(FR_IN4, OUTPUT);
  pinMode(RL_EN, OUTPUT); pinMode(RL_IN1, OUTPUT); pinMode(RL_IN2, OUTPUT);
  pinMode(RR_EN, OUTPUT); pinMode(RR_IN3, OUTPUT); pinMode(RR_IN4, OUTPUT);

  // Initialize LED Pins
  pinMode(RED_LED, OUTPUT);
  pinMode(WHITE_LED, OUTPUT);
  
  stopRobot();
  Serial.println("Mecanum Robot Initialized. Waiting for Bluetooth commands...");
}

void loop() {
  // 1. Check for Bluetooth Commands
  if (bt.available()) {
    char cmd = bt.read();
    Serial.println(cmd);
    executeCommand(cmd);
  }

  // 2. Handle LED Logic (Non-blocking)
  updateLEDs();
}

// --- Movement Logic ---
void executeCommand(char cmd) {
  switch (cmd) {
    case 'F': moveForward(); break;
    case 'B': moveBackward(); break;
    case 'L': strafeLeft(); break;
    case 'R': strafeRight(); break;
    case 'G': diagForwardLeft(); break;
    case 'I': diagForwardRight(); break;
    case 'H': diagBackwardLeft(); break;
    case 'J': diagBackwardRight(); break;
    case 'W': rotateLeft(); break;
    case 'U': rotateRight(); break;
    case 'S': stopRobot(); break;
  }
}

// --- Mecanum Kinematics ---
void setMotors(int fl, int fr, int rl, int rr) {
  // 1 means Forward, -1 means Backward, 0 means Stop
  controlMotor(FL_IN1, FL_IN2, FL_EN, fl);
  controlMotor(FR_IN3, FR_IN4, FR_EN, fr);
  controlMotor(RL_IN1, RL_IN2, RL_EN, rl);
  controlMotor(RR_IN3, RR_IN4, RR_EN, rr);
}

void controlMotor(int pinA, int pinB, int enPin, int dir) {
  if (dir == 1) {
    digitalWrite(pinA, HIGH);
    digitalWrite(pinB, LOW);
    analogWrite(enPin, motorSpeed);
  } else if (dir == -1) {
    digitalWrite(pinA, LOW);
    digitalWrite(pinB, HIGH);
    analogWrite(enPin, motorSpeed);
  } else {
    digitalWrite(pinA, LOW);
    digitalWrite(pinB, LOW);
    analogWrite(enPin, 0);
  }
}

// --- Movement Functions ---
void moveForward() {
  Serial.println("Moving: FORWARD");
  currentState = MOVING;
  setMotors(1, 1, 1, 1);
}

void moveBackward() {
  Serial.println("Moving: BACKWARD");
  currentState = BACKWARD;
  setMotors(-1, -1, -1, -1);
}

void strafeLeft() {
  Serial.println("Moving: STRAFE LEFT");
  currentState = MOVING;
  setMotors(-1, 1, 1, -1);
}

void strafeRight() {
  Serial.println("Moving: STRAFE RIGHT");
  currentState = MOVING;
  setMotors(1, -1, -1, 1);
}

void diagForwardLeft() {
  Serial.println("Moving: DIAG FL");
  currentState = MOVING;
  setMotors(0, 1, 1, 0);
}

void diagForwardRight() {
  Serial.println("Moving: DIAG FR");
  currentState = MOVING;
  setMotors(1, 0, 0, 1);
}

void diagBackwardLeft() {
  Serial.println("Moving: DIAG BL");
  currentState = BACKWARD; // Still moving backward diagonally
  setMotors(-1, 0, 0, -1);
}

void diagBackwardRight() {
  Serial.println("Moving: DIAG BR");
  currentState = BACKWARD;
  setMotors(0, -1, -1, 0);
}

void rotateLeft() {
  Serial.println("Moving: ROTATE LEFT");
  currentState = MOVING;
  setMotors(-1, 1, -1, 1);
}

void rotateRight() {
  Serial.println("Moving: ROTATE RIGHT");
  currentState = MOVING;
  setMotors(1, -1, 1, -1);
}

void stopRobot() {
  if (currentState != STOPPED) {
    Serial.println("Moving: STOPPED");
  }
  currentState = STOPPED;
  setMotors(0, 0, 0, 0);
}

// --- LED Control Logic ---
void updateLEDs() {
  unsigned long currentMillis = millis();
  
  // Manage the blink timer
  if (currentMillis - previousMillis >= blinkInterval) {
    previousMillis = currentMillis;
    ledState = !ledState; 
  }

  // Apply LED states based on robot state
  if (currentState == STOPPED) {
    digitalWrite(WHITE_LED, HIGH); // Solid White
    digitalWrite(RED_LED, LOW);    // Red Off
  } 
  else if (currentState == BACKWARD) {
    digitalWrite(WHITE_LED, LOW);           // White Off
    digitalWrite(RED_LED, ledState ? HIGH : LOW); // Blink Red
  } 
  else if (currentState == MOVING) {
    digitalWrite(WHITE_LED, ledState ? HIGH : LOW); // Blink White
    digitalWrite(RED_LED, LOW);             // Red Off
  }
}