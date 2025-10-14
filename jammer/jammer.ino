#include <SPI.h>
#include "RF24.h"
#include <ezButton.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <string>
#include "images.h"

// ****************************************************
// VARIABLES DE PANTALLA (I2C)
// ****************************************************

// SDA va al GPIO 21 || también puede ser 32
// SCL va al GPIO 22 || también puede ser 33
#define SDA_PIN 21
#define SCL_PIN 22
// Tamaño de pantalla
#define SCREEN_WIDTH 128    // Ancho de la pantalla OLED, en píxeles
#define SCREEN_HEIGHT 64   // Alto de la pantalla OLED, en píxeles
// Dirección I2C del OLED. Los valores comunes son 0x3C o 0x3D.
#define OLED_ADDR 0x3C

// ****************************************************
// VARIABLES DE RADIOS (DUAL-SPI)
// ****************************************************

// Pines de control para la RADIO 1 1 (VSPI, controlador 1)
#define CE1_PIN 4
#define CSN1_PIN 5
#define SCK1_PIN 18
#define MISO1_PIN 19
#define MOSI1_PIN 23

const long SERIAL_BAUD = 115200; // OLD 9600
const int BUTTON_PIN = 26;

// ****************************************************
// INICIO
// ****************************************************

//Im using nodemcu ESP32 - OLD ESP8266
RF24 radio(CE1_PIN, CSN1_PIN); // OLD 2, 4
ezButton button(BUTTON_PIN); // - OLD 3

byte byte_i = 45;
Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire);

const int wifiFrequencies[] = {
	2412,
	2417,
	2422,
	2427,
	2432,
	2437,
	2442,
	2447,
	2452,
	2457,
	2462
};


void displayMessage(const char* line, uint8_t x = 55, uint8_t y = 22, const unsigned char* bitmap = helpy_menu_image) {
	//Radio'yu kapatıp SPI'yi bırak
	radio.powerDown();
	SPI.end();
	delay(10);

	//Bitmapi yazdirma
	display.clearDisplay();
	if (bitmap != nullptr) {
		display.drawBitmap(0, 0, bitmap, 128, 64, WHITE);
	}
	display.setTextSize(1);
	String text = String(line);
	int16_t cursor_y = y;
	int16_t maxWidth = 128 - x;
	while (text.length() > 0) {
		int16_t charCount = 0;
		int16_t lineWidth = 0;
		while (charCount < text.length() && lineWidth < maxWidth) {
			charCount++;
			lineWidth = 6 * charCount;
		}
		if (charCount < text.length()) {
			int16_t lastSpace = text.substring(0, charCount).lastIndexOf(' ');
			if (lastSpace > 0) {
				charCount = lastSpace + 1;
			}
		}
		display.setCursor(x, cursor_y);
		display.println(text.substring(0, charCount));
		text = text.substring(charCount);
		cursor_y += 10;
		if (cursor_y > 64) break;
	}
	display.display();

	//Radyo işlemlerine devam etmek için SPI'yi yeniden başlat ve radio'yu aç
	SPI.begin(); // SPI.begin(sck, miso, mosi, ss) - Default (18,23,19)
	radio.powerUp();
	delay(5);
	// Jamming modunu yeniden başlat
	radio.startConstCarrier(RF24_PA_MAX, byte_i);
}

void addvertising() {
	// Addvertising
	for (size_t i = 0; i < 3; i++) {
		displayMessage("", 60, 22, helpy_big_image);
		delay(310);
		displayMessage("", 60, 22, nullptr);
		delay(300);
	}
	displayMessage("Jammer got up. Click the button and discover all modes!", 65, 6);
}

void setup() {
	Serial.begin(SERIAL_BAUD);
	Serial.println(F("Working")); // New
	button.setDebounceTime(100);
	pinMode(BUTTON_PIN, INPUT_PULLUP); // - OLD 3
	Wire.begin(SDA_PIN, SCL_PIN);  // OLD  14, 12
	if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
		Serial.println(F("OLED screen not found!"));
		exit(0);
	}
	display.clearDisplay();
	display.setTextSize(1);
	display.setTextColor(WHITE);
	display.setCursor(0, 0);
	display.print(feragatname);
	display.display();
	delay(900);
	if (radio.begin()) {
		delay(200);
		radio.setAutoAck(false); 
		radio.stopListening();
		radio.setRetries(0, 0);
		radio.setPayloadSize(5);
		radio.setAddressWidth(3);
		radio.setPALevel(RF24_PA_MAX);
		radio.setDataRate(RF24_2MBPS);
		radio.setCRCLength(RF24_CRC_DISABLED);
		radio.printPrettyDetails();
		radio.startConstCarrier(RF24_PA_MAX, byte_i);
		addvertising();
	} else {
		Serial.println("BLE Jammer couldn't be started!");
		displayMessage("Jammer Error!");
	}
}

void fullAttack() {
	for (size_t i = 0; i < 80; i++) {
		radio.setChannel(i);
	}
}
void wifiAttack() {
	for (int i = 0; i < sizeof(wifiFrequencies) / sizeof(wifiFrequencies[0]); i++) {
		radio.setChannel(wifiFrequencies[i] - 2400);
	}
}

const char* modes[] = {
	"BLE & All 2.4 GHz",
	"Just Wi-Fi",
	"Waiting Idly :("
};
uint8_t attack_type = 2;
void loop() {
	button.loop();
	if (button.isPressed()) {
		attack_type = (attack_type + 1) % 3;
		displayMessage((String(modes[attack_type])+" Mode").c_str());
	}
	switch (attack_type) {
		case 0:
			fullAttack();
			break;
		case 1:
			wifiAttack();
			break;
		case 2:
			break;
	}
}