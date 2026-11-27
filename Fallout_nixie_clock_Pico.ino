/*
   Zegar Nixie 4 x IN-12B
   Raspberry Pi Pico W
   4 x CD4028BE
   40 x MPSA42

   Lampy:
   L1 - dziesiątki godzin
   L2 - jedności godzin
   L3 - dziesiątki minut
   L4 - jedności minut

   CD4028:
   A = najmłodszy bit BCD
   D = najstarszy bit BCD
*/

#include <Arduino.h>

// ======================================================
// PINY CD4028
// ======================================================

// Lampa 1 - dziesiątki godzin
const uint8_t tube1Pins[4] = {
  0,  // A
  1,  // B
  2,  // C
  3   // D
};

// Lampa 2 - jedności godzin
const uint8_t tube2Pins[4] = {
  4,  // A
  5,  // B
  6,  // C
  7   // D
};

// Lampa 3 - dziesiątki minut
const uint8_t tube3Pins[4] = {
  8,   // A
  9,   // B
  10,  // C
  11   // D
};

// Lampa 4 - jedności minut
const uint8_t tube4Pins[4] = {
  12,  // A
  13,  // B
  14,  // C
  15   // D
};


// ======================================================
// PRZYCISKI
// ======================================================

const uint8_t BUTTON_HOUR   = 16;
const uint8_t BUTTON_MINUTE = 17;


// ======================================================
// CZAS
// ======================================================

uint8_t hours   = 18;
uint8_t minutes = 0;
uint8_t seconds = 0;

unsigned long previousSecondMillis = 0;


// ======================================================
// DEBOUNCE PRZYCISKÓW
// ======================================================

bool previousHourButton = HIGH;
bool previousMinuteButton = HIGH;

unsigned long lastHourPress = 0;
unsigned long lastMinutePress = 0;

const unsigned long debounceTime = 50;


// ======================================================
// USTAWIENIE CYFRY NA JEDNYM CD4028
// ======================================================

void setDigit(const uint8_t pins[4], uint8_t digit)
{
  // CD4028 przy kodach 10-15 nie aktywuje
  // żadnego z wyjść 0-9.
  // Dzięki temu można również wygasić lampę.

  digitalWrite(pins[0], bitRead(digit, 0)); // A
  digitalWrite(pins[1], bitRead(digit, 1)); // B
  digitalWrite(pins[2], bitRead(digit, 2)); // C
  digitalWrite(pins[3], bitRead(digit, 3)); // D
}


// ======================================================
// WYŚWIETLANIE CZTERECH CYFR
// ======================================================

void displayDigits(uint8_t d1,
                   uint8_t d2,
                   uint8_t d3,
                   uint8_t d4)
{
  setDigit(tube1Pins, d1);
  setDigit(tube2Pins, d2);
  setDigit(tube3Pins, d3);
  setDigit(tube4Pins, d4);
}


// ======================================================
// WYŚWIETLANIE GODZINY
// ======================================================

void displayTime()
{
  uint8_t hourTens   = hours / 10;
  uint8_t hourUnits  = hours % 10;

  uint8_t minuteTens  = minutes / 10;
  uint8_t minuteUnits = minutes % 10;

  displayDigits(
    hourTens,
    hourUnits,
    minuteTens,
    minuteUnits
  );
}


// ======================================================
// WYGASZENIE LAMP
// ======================================================

void blankDisplay()
{
  // Kod 10 = 1010
  // W CD4028 dla kodów 10-15 wszystkie
  // wyjścia 0-9 są nieaktywne.

  displayDigits(10, 10, 10, 10);
}


// ======================================================
// SELF TEST
// ======================================================

void selfTest()
{
  // Na początku cztery zera przez 1 sekundę
  displayDigits(0, 0, 0, 0);
  delay(1000);


  // 1...8 po 0,5 sekundy
  for (uint8_t digit = 1; digit <= 8; digit++)
  {
    displayDigits(
      digit,
      digit,
      digit,
      digit
    );

    delay(500);
  }


  // Cztery dziewiątki przez 1 sekundę
  displayDigits(9, 9, 9, 9);
  delay(1000);


  // Krótkie wygaszenie
  blankDisplay();
  delay(150);
}


// ======================================================
// OBSŁUGA ZEGARA
// ======================================================

void updateClock()
{
  unsigned long currentMillis = millis();

  while (currentMillis - previousSecondMillis >= 1000)
  {
    previousSecondMillis += 1000;

    seconds++;

    if (seconds >= 60)
    {
      seconds = 0;
      minutes++;

      if (minutes >= 60)
      {
        minutes = 0;
        hours++;

        if (hours >= 24)
        {
          hours = 0;
        }
      }
    }
  }
}


// ======================================================
// PRZYCISK GODZIN
// ======================================================

void checkHourButton()
{
  bool currentState = digitalRead(BUTTON_HOUR);

  if (previousHourButton == HIGH &&
      currentState == LOW &&
      millis() - lastHourPress > debounceTime)
  {
    lastHourPress = millis();

    hours++;

    if (hours >= 24)
    {
      hours = 0;
    }

    displayTime();
  }

  previousHourButton = currentState;
}


// ======================================================
// PRZYCISK MINUT
// ======================================================

void checkMinuteButton()
{
  bool currentState = digitalRead(BUTTON_MINUTE);

  if (previousMinuteButton == HIGH &&
      currentState == LOW &&
      millis() - lastMinutePress > debounceTime)
  {
    lastMinutePress = millis();

    minutes++;

    if (minutes >= 60)
    {
      minutes = 0;
    }

    // Ułatwia dokładne ustawienie zegara.
    seconds = 0;
    previousSecondMillis = millis();

    displayTime();
  }

  previousMinuteButton = currentState;
}


// ======================================================
// SETUP
// ======================================================

void setup()
{
  // --------------------------------------------------
  // GPIO CD4028
  // --------------------------------------------------

  for (uint8_t i = 0; i < 4; i++)
  {
    pinMode(tube1Pins[i], OUTPUT);
    pinMode(tube2Pins[i], OUTPUT);
    pinMode(tube3Pins[i], OUTPUT);
    pinMode(tube4Pins[i], OUTPUT);
  }


  // --------------------------------------------------
  // Na początku wygaszamy lampy
  // --------------------------------------------------

  blankDisplay();


  // --------------------------------------------------
  // Przyciski
  // --------------------------------------------------

  pinMode(BUTTON_HOUR, INPUT_PULLUP);
  pinMode(BUTTON_MINUTE, INPUT_PULLUP);


  delay(300);


  // --------------------------------------------------
  // SELF TEST
  // --------------------------------------------------

  selfTest();


  // --------------------------------------------------
  // Domyślna godzina
  // --------------------------------------------------

  hours   = 18;
  minutes = 0;
  seconds = 0;

  previousSecondMillis = millis();

  displayTime();
}


// ======================================================
// LOOP
// ======================================================

void loop()
{
  updateClock();

  checkHourButton();
  checkMinuteButton();

  displayTime();
}