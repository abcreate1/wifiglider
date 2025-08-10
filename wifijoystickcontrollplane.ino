/*
   WiFi Motor Control for ESP8266
   - 2 Motor Control with Joystick and Slider
   - Stops motors if WiFi connection is lost
   - Includes torque balancing
*/

#define REMOTEXY_MODE__WIFI_POINT
#include <ESP8266WiFi.h>
#include <RemoteXY.h>

// RemoteXY connection settings 
#define REMOTEXY_WIFI_SSID "RemoteXY"
#define REMOTEXY_WIFI_PASSWORD "12345678"
#define REMOTEXY_SERVER_PORT 6377

// RemoteXY GUI configuration  
#pragma pack(push, 1)  
uint8_t RemoteXY_CONF[] =   // 68 bytes
  { 255,4,0,0,0,61,0,19,0,0,0,0,31,2,106,200,200,84,1,1,
  3,0,4,12,50,7,86,24,15,17,51,0,2,26,2,39,10,23,52,80,
  6,28,11,1,2,26,31,31,79,78,0,79,70,70,0,5,13,33,143,143,
  130,14,60,60,32,2,26,31 };
  
// Control interface structure 
struct {
    // input variables
  int8_t slider_01;    // from 0 to 100 (throttle)
  uint8_t switch_01;   // =1 if switch ON and =0 if OFF
  int8_t joystick_01_x; // from -100 to 100 (steering)
  int8_t joystick_01_y; // from -100 to 100 (unused)

    // status variable
  uint8_t connect_flag;  // =1 if connected, else =0
} RemoteXY;   
#pragma pack(pop)

// Motor control pins (adjust according to your wiring)
const int LEFT_MOTOR_PIN = D1;   // GPIO5
const int RIGHT_MOTOR_PIN = D2;  // GPIO4

// PWM settings
const int PWM_FREQ = 1000;  // 1kHz
const int PWM_RES = 8;       // 8-bit resolution (0-255)

void stopAllMotors() {
  analogWrite(LEFT_MOTOR_PIN, 0);
  analogWrite(RIGHT_MOTOR_PIN, 0);
}

void setup() {
  RemoteXY_Init();
  
  // Set motor pins as output
  pinMode(LEFT_MOTOR_PIN, OUTPUT);
  pinMode(RIGHT_MOTOR_PIN, OUTPUT);
  
  // Initialize PWM (not strictly needed on ESP8266 but good practice)
  analogWriteRange(255);  // Set PWM range to 0-255
  analogWriteFreq(PWM_FREQ);
  
  stopAllMotors();  // Ensure motors are stopped at startup
}

void loop() {
  RemoteXY_Handler();

  // Safety: Stop all motors if switch is off or disconnected
  if (RemoteXY.switch_01 == 0 || RemoteXY.connect_flag == 0) {
    stopAllMotors();
    return;
  }

  // Map throttle 0-100 → 0-255
  int throttle = map(RemoteXY.slider_01, 0, 100, 0, 255);

  // Steering offset ±40
  int steerOffset = map(RemoteXY.joystick_01_x, -100, 100, -40, 40);

  // Calculate motor PWMs
  int leftPWM = throttle - steerOffset;
  int rightPWM = throttle + steerOffset;

  // Balanced torque correction if any side exceeds 255
  int maxPWM = max(leftPWM, rightPWM);
  if (maxPWM > 255) {
    float scale = 255.0 / maxPWM;
    leftPWM = (int)(leftPWM * scale);
    rightPWM = (int)(rightPWM * scale);
  }

  // Clamp final values for safety
  leftPWM = constrain(leftPWM, 0, 255);
  rightPWM = constrain(rightPWM, 0, 255);

  // Send PWM to motors
  analogWrite(LEFT_MOTOR_PIN, leftPWM);
  analogWrite(RIGHT_MOTOR_PIN, rightPWM);

  // Small delay to prevent watchdog reset
  delay(10);
}