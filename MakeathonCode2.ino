#include <ESP32Servo.h> 
#include <Arduino.h>

Servo servoMotor;

#define SERVO_PIN 8 //ESP32 pin GPIO26 connected to servo motor
#define BUTTON_PIN 6 // Pin connected to button

const int frequency = 200; // Hz
//#define ledPin = 2;
bool lastButtonState = HIGH;
bool currentButtonState = HIGH;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  servoMotor.attach(SERVO_PIN); //Attatches the servo on ESP32 pin
  servoMotor.write(90); //Start at neutral position

  //button setup
  pinMode(BUTTON_PIN, INPUT_PULLUP); //Set the button to be input

}


void loop() {
  
  // put your main code here, to run repeatedly:
  currentButtonState = digitalRead(BUTTON_PIN);

  //Check the button state

  // Trigger the process when button goes from not pressed to pressed
  // Edge triggered on the falling edge. PULL UP resistor
  if (lastButtonState == HIGH && currentButtonState == LOW) {
    Serial.println("Button pressed - Triggering process");
    process();
    delay(300); //Simple debounce delat
  }
  // Save the current button state for the next loop iteration
  lastButtonState = currentButtonState;
}
 
  //servoMotor.write(90); //test to put the motor back at the orignal position
  
void process() {
  bool isRecyclable = recyclableDetermination();
  controlMotor(isRecyclable);

  //instead of delay, this is where we put interrupt for button to activate loop
  //maybe even before the bool isRecyclable
  delay(5000);

}  

bool recyclableDetermination(){
  //This is where logic goes to get the input from Gemini
  //char data is the best option
  return random(2) == 1; // Randomly returns true or false

}