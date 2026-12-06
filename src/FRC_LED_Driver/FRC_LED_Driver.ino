
/*
// LED driver designed specifically for Arduino Uno
//  other boards may be compatible
// based on original routine from AndyMark when they marketed a similar product
//
// Monitors the Serial port (USB) to accept input presumably from the robot controller (RoboRIO or SystemCord).
//  The status code string must be coordinated with the string sent from the robot controller
// Main loop
//  Check for incoming string and parse settings when available
//  Iterate each specific display (LED strip) based on millis for that display
//  Iterate main LED update - timing depends on hardware impact
//
// Use of "millis" allows independant control of each display timing and does not create excess waits for new status or LED displays
//
*/


#include "FastLED.h"
//#include "Wire.h"

#define COLOR_ORDER GRB
#define CHIPSET WS2812B

#define BRIGHTNESS 200

#define ALLIANCE_BLUE 1
#define ALLIANCE_RED 2
#define ALLIANCE_UNK 3
#define ALLIANCE_ERR 0

#define BORDER_LED_PIN 5
#define BORDER_LED_PIN2 6
// This is an array of leds. One item for each led in your strip.
#define BORDER_LEDS 24
CRGB borderLeds[BORDER_LEDS];
#define BORDER_AUTO_MILLIS 75
#define BORDER_TELE_MILLIS 60
#define BORDER_DISBLE_MILLIS 250
#define BORDER_UNK_MILLIS 300

#define MSSG_LED_PIN 9
#define MSSG_LEDS 24
#define MSSG_FLASH_MILLIS 1000
CRGB mssgLeds[MSSG_LEDS];

#define MAX_BRIGHTNESS 200

//variables:
int LEDRotationCurr = 0;
int LEDmode;
int AllianceColor;
int borderWait;
bool isMssgFlash = false;

unsigned long currentMillis = 0;

unsigned long prvBorderUpdateMillis = 500;
unsigned long prvMssgFlashMillis = 150;

const int LED_REFRESH_MILLIS = 15;
unsigned long prvLEDRefreshMillis = 0;

CRGB currColor;
uint32_t AllianceRGB;

//This function is used to setup things like pins, Serial ports etc.
//Here we specify which chipset our LEDs run off of by our choice of config function
void setup() {
	delay(1000);

	FastLED.addLeds<CHIPSET, BORDER_LED_PIN, COLOR_ORDER>(borderLeds, BORDER_LEDS).setCorrection(TypicalLEDStrip);
	FastLED.addLeds<CHIPSET, BORDER_LED_PIN2, COLOR_ORDER>(borderLeds, BORDER_LEDS).setCorrection(TypicalLEDStrip);
	FastLED.addLeds<CHIPSET, MSSG_LED_PIN, COLOR_ORDER>(mssgLeds, MSSG_LEDS).setCorrection(TypicalLEDStrip);
	//The brightness ranges from 0-255
	//Sets brightness for all LEDS at once
	FastLED.setBrightness(MAX_BRIGHTNESS);
	LEDRotationCurr = 0;
	AllianceRGB = 0x00FF00;
	borderWait = BORDER_UNK_MILLIS;
	prvBorderUpdateMillis = millis();
	prvMssgFlashMillis = millis();
	Serial.begin(9600);
	//Wire.begin(8);
	//Serial.println("thru setup");
}

void loop() {
	// Serial.println("loop");
	//Wire.onReceive(dataReceived);
	/*redState = digitalRead(redSwitch);
	blueState = digitalRead(blueSwitch);
	if (redState == LOW) {
		color_chase(CRGB::Red, 75);
	} else if (blueState == LOW) {
		color_chase(CRGB::DarkBlue, 75);
	} else {
		FastLED.setBrightness(0);
		FastLED.show();
	}*/

	currentMillis = millis();

	dataReceived();

	borderSetup();

	mssgSetup();

	if (currentMillis - LED_REFRESH_MILLIS >= prvLEDRefreshMillis) {
		FastLED.show();
		prvLEDRefreshMillis += LED_REFRESH_MILLIS;
	}

	delay(20);
}

//void dataReceived(int howMany){
void dataReceived() {
	//Serial.println("dataRecived");
	String LED = "";
	if (Serial.available() != 0) {
		// read the incoming byte:
		LED = Serial.readString();
		LED.trim();

		// say what you got:
		//Serial.print("I received: ");
		//Serial.println(LED);

		parmParse(LED);
	}
}

void parmParse(String LED) {

	//int iDelimPos = LED.indexOf(",");
	/*if (iDelimPos == 0) {
		ParmStatus = LED.substring(0);
	} else {
		ParmStatus = LED.substring(0,iDelimPos);
		ParmAlliance = LED.substring(iDelimPos+1);
	}
	Serial.println(ParmStatus);
	Serial.println(ParmAlliance);
	*/

	String ParmAlliance = LED.substring(0, 1);
	String ParmDisabled = LED.substring(1, 2);
	String ParmEnabled = LED.substring(2, 3);
	String ParmEstopped = LED.substring(3, 4);
	String ParmAutonomous = LED.substring(4, 5);
	String ParmTeleop = LED.substring(5, 6);
	String ParmTest = LED.substring(6);

	if (ParmDisabled == "T") {
		LEDmode = 1;
	}
	if (ParmEnabled == "T") {
		if (ParmAutonomous == "T") {
			LEDmode = 2;
		} else {
			if (ParmTeleop == "T") {
				LEDmode = 3;
			} else {
				LEDmode = 0;
			}
		}
	}
	if (ParmEstopped == "T") {
		LEDmode = 9;
	}
	
	switch (LEDmode) {
	case 0:  // BROKE
		borderWait = BORDER_UNK_MILLIS;
		break;
	case 1:  // DISABLED
		borderWait = BORDER_DISBLE_MILLIS;
		break;
	case 2:  // AUTO
		borderWait = BORDER_AUTO_MILLIS;
		break;
	case 3:  // TELEOP
		borderWait = BORDER_TELE_MILLIS;
		break;
	default:  // ANOTHER THING BROKE
		borderWait = BORDER_UNK_MILLIS;
		break;
	}

	if (ParmAlliance == "B") {
		AllianceColor = ALLIANCE_BLUE;
		AllianceRGB = CRGB::Blue;
	} else if (ParmAlliance == "R") {
		AllianceColor = ALLIANCE_RED;
		AllianceRGB = CRGB::Red;
	} else if (ParmAlliance == "U") {
		AllianceColor = ALLIANCE_UNK;
		AllianceRGB = CRGB::Green;
	} else {
		AllianceColor = ALLIANCE_ERR;
		AllianceRGB = 0x00FF00;
	}

	return;

}

void borderSetup() {

	if (currentMillis - borderWait >= prvBorderUpdateMillis) {
		color_chase(borderLeds, BORDER_LEDS, AllianceRGB);
		prvBorderUpdateMillis += borderWait;
	}

	return;

}

void mssgSetup() {
	
	if (currentMillis - MSSG_FLASH_MILLIS >= prvMssgFlashMillis) {
		uint32_t mssgColor = CRGB::Yellow;
		if (isMssgFlash) {
			mssgColor = CRGB::Green;
		}
		isMssgFlash = !isMssgFlash;
		color_set(mssgLeds, MSSG_LEDS, mssgColor);
		prvMssgFlashMillis += MSSG_FLASH_MILLIS;
	}

}

//These are the functions we have defined to do chase patterns.  They are actually called inside the  loop() above
//They are meant to demonstrate things such as setting LED colors, controlling brightness
void color_chase(CRGB leds[], int ledsSize, uint32_t color) {
	//clear() turns all LEDs off
	//	FastLED.clear();

	// Move a single led
	//for(int led_number = 0; led_number < NUM_LEDS; led_number++)
	for (int led_number = 0; led_number < ledsSize; led_number++) {
		// Turn our current led ON, then show the leds

		if (led_number % 4 != LEDRotationCurr) {
			leds[led_number] = color;
		} else {
			leds[led_number] = CRGB::DarkGreen;
		}
	}
	LEDRotationCurr = LEDRotationCurr + 1;
	LEDRotationCurr = LEDRotationCurr % 4;
	return;
}

void color_set(CRGB leds[], int ledsSize, uint32_t color) {

	for (int led_number = 0; led_number < ledsSize; led_number++) {
		leds[led_number] = color;
	}

	return;
}
