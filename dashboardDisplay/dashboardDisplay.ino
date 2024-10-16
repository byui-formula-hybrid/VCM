#include <SoftwareSerial.h>
#include <UTFT.h>
#include <URTouch.h>
#include <math.h>

// SoftwareSerial mySerial(10, 11); // RX, TX


fsdfs

UTFT myGLCD(SSD1289, 38, 39, 40, 41);
URTouch myTouch(6, 5, 4, 3, 2);

extern uint8_t SmallFont[];
extern uint8_t BigFont[];
extern uint8_t SevenSegNumFont[];

int x, y;

char currentPage, selectedUnit;

int speed = 0; // Speed in mph
int batteryCharge = 100; // Battery charge in percentage

// Global variables to keep track of the previous values
int prevSpeed = speed;
int prevBatteryCharge = batteryCharge;

// Define speedometer parameters
const int centerX = 160;
const int centerY = 60;
const int radius = 130;
const int maxSpeed = 120;
const int innerCircleRadius = 60;
const int markerRadius = radius + 20;

// Calculate the angle between each rectangle
float angleStep = 180.0 / 25; // Divide the half-circle into 25 segments

// Read the serial message
#define MAX_MESSAGE_LENGTH 64

char incomingMessage[MAX_MESSAGE_LENGTH];
int messageIndex = 0;
bool messageComplete = false;

void setup() {
  myGLCD.InitLCD();
  myGLCD.clrScr();
  // myTouch.InitTouch();
  // myTouch.setPrecision(PREC_MEDIUM);

  // Draw the home screen
  drawHomeScreen();
  currentPage = '0';
  selectedUnit = '0';
  Serial.begin(38400); // Initialize serial communication
  // mySerial.begin(9600); // Initialize software serial
}

void loop() {
  // Check if data is available to read
  if (Serial.available() > 0) {
    // Read the incoming byte
    char incomingByte = Serial.read();

    // Check if message buffer is not full
    if (messageIndex < MAX_MESSAGE_LENGTH - 1) {
      // Add the incoming character to the message buffer
      incomingMessage[messageIndex] = incomingByte;
      messageIndex++;
      
      // Check for end of message
      if (incomingByte == '>') {
        incomingMessage[messageIndex - 1] = '>'; // Null-terminate the string
        incomingMessage[messageIndex] = '\0'; // Null-terminate the string
        messageComplete = true;
        messageIndex = 0; // Reset message index for next message
      }
    }

    // If the message is complete, process it
    if (messageComplete) {
      // Extract speed and battery charge from the message
      sscanf(incomingMessage, "<%d,%d>", &batteryCharge, &speed);

      // Print the received message
      Serial.print("Received message: ");
      Serial.println(incomingMessage);
      Serial.print("Battery Charge: ");
      Serial.print(batteryCharge);
      Serial.print(", Speed: ");
      Serial.println(speed);

      // Reset messageComplete flag for next message
      messageComplete = false;

      if (currentPage == '0') {
        updateInformation();
      }
    }
  }
}

void updateInformation() {
  if (batteryCharge != prevBatteryCharge) {
    updateBattery();
    prevBatteryCharge = batteryCharge;
  }
  if (speed != prevSpeed) {
    updateSpeedometer();
    prevSpeed = speed;
  }
}

void updateBattery() {
  // Remove old
  myGLCD.setColor(0, 0, 0); // Set color to black
  myGLCD.fillRect(185, 10, 210, 20);    // Clear number
  myGLCD.fillRoundRect(60, 30, 260, 50); // Clear old battery bar

  // Draw New
  myGLCD.setColor(255, 255, 255); // Set color to white
  myGLCD.setFont(SmallFont);
  myGLCD.printNumI(batteryCharge, 185, 10);
  
  int barLength = batteryCharge * 2; // Simplified Map battery charge to bar length

  // Change color based on battery charge
  if (batteryCharge > 50) {
    myGLCD.setColor(0, 255, 0);
  } else if (batteryCharge > 15) {
    myGLCD.setColor(255, 255, 0);
  } else {
    myGLCD.setColor(255, 0, 0);
  }
  myGLCD.fillRoundRect(60, 30, 60 + barLength, 50); // Draw filled rectangle representing battery charge
}

void updateSpeedometer() {
  // Display the current speed inside the circle
  myGLCD.setColor(0, 0, 0); // Black
  myGLCD.setFont(SevenSegNumFont);
  myGLCD.fillRect(109, 95, 211, 145); // Clear old speed

  myGLCD.setColor(255, 255, 255); // White
  myGLCD.printNumI(speed, 110, 95);

  // Speedometer
  updateCircle();
}

void updateCircle() {
  // Map adjusted speed to the number of rectangles
  int numRectangles = speed * 0.2083;         // Map adjusted speed to the number of rectangles
  int prevNumRectangles = prevSpeed * 0.2083; // Map previous speed to the number of rectangles
  float angleStep = 7.2; // Precomputed angle step

  // If speed has increased, add rectangles
  if (numRectangles > prevNumRectangles) {
    myGLCD.setColor(0, 255, 0);
    float startAngle = radians(180 - (prevNumRectangles + 1) * angleStep);
    for (int i = prevNumRectangles; i < numRectangles; i++) {
      drawRectangleAtPosition(i, angleStep, startAngle);
    }
  } else if (numRectangles < prevNumRectangles) {
    myGLCD.setColor(0, 0, 0);
    float startAngle = radians(180 - (numRectangles + 1) * angleStep);
    for (int i = numRectangles; i < prevNumRectangles; i++) {
      drawRectangleAtPosition(i, angleStep, startAngle);
    }
  }
}

void drawRectangleAtPosition(int position, float angleStep, float startAngle) {
  // Calculate the angle of the rectangle
  float angle = radians(180 - (position + 1) * angleStep); // Adjust the angle as needed

  // Calculate the position of the rectangle
  int x = centerX + cos(angle) * radius;
  int y = centerY + sin(angle) * radius;
  int rectWidth = 10; // Adjust the width of the rectangles as needed
  int rectHeight = 10; // Adjust the height of the rectangles as needed

  // Draw a spaced FillRoundRect along the arc
  myGLCD.fillRoundRect(x - rectWidth / 2, y - rectHeight / 2, x + rectWidth / 2, y + rectHeight / 2);
}

void drawHomeScreen() {
  myGLCD.setBackColor(VGA_TRANSPARENT);

  // Display speed and battery charge
  displayInformation();
}

void displayInformation() {
  // Display battery
  drawBattery(batteryCharge);

  // Display speedometer
  drawSpeedometer(speed);
}

void drawBattery(int batteryCharge) {
  // Display battery charge
  int batX = 50;
  int batY = 30;
  myGLCD.setFont(SmallFont);
  myGLCD.print("Battery: ", 120, 10);
  myGLCD.print("%", 210, 10);
  
  myGLCD.setColor(255, 255, 255); // Set color back to white
  myGLCD.drawRoundRect(batX + 9, batY - 1, batX + 211, batY + 21); // Draw outline of the battery bar

  updateBattery();
}

void drawSpeedometer(float currentSpeed) {
  // Draw speedometer outline
  myGLCD.setColor(255, 255, 255);// Set color back to white
  myGLCD.drawLine(centerX - radius, centerY, centerX + radius, centerY); // Updated the angle

  // Draw speed markers
  for (int i = 0; i <= maxSpeed; i += 20) { // Change the increment to adjust the spacing of the speed markers
    float markerAngle = map(i, 0, maxSpeed, 180, 0); // Reverse the mapping
    int markerX = centerX + cos(radians(markerAngle)) * markerRadius;
    int markerY = centerY + sin(radians(markerAngle)) * markerRadius;
    myGLCD.printNumI(i, markerX, markerY);
  }

  myGLCD.drawCircle(centerX, centerY + 60, innerCircleRadius);

  updateSpeedometer();
}
