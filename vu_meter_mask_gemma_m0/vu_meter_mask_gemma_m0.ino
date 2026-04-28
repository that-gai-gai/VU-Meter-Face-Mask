// SPDX-FileCopyrightText: 2017 Limor Fried for Adafruit Industries
//
// SPDX-License-Identifier: MIT

#include <Adafruit_NeoPixel.h>

#define N_PIXELS  45  // Number of pixels you are using
#define MIC_PIN   A1  // Microphone is attached to Trinket GPIO #2/Gemma D2 (A1)
#define LED_PIN_0    0  // NeoPixel LED strand is connected to GPIO #0 / D0 / A2
#define LED_PIN_1    1    // NeoPixel LED strand is connected to GPIO #1 / D1 (A0)
#define DC_OFFSET  0  // DC offset in mic signal - if unusure, leave 0
#define NOISE     100  // Noise/hum/interference in mic signal
#define SAMPLES   60  // Length of buffer for dynamic level adjustment
#define TOP       (N_PIXELS + 2 ) // Allow dot to go slightly off scale

byte
  peak      = 0,      // Used for falling dot
  dotCount  = 0,      // Frame counter for delaying dot-falling speed
  volCount  = 0;      // Frame counter for storing past volume data
  
int
  vol[SAMPLES],       // Collection of prior volume samples
  lvl       = 12,     // Current "dampened" audio level
  minLvlAvg = 0,      // For dynamic adjustment of graph low & high
  maxLvlAvg = 512;

Adafruit_NeoPixel  ring0 = Adafruit_NeoPixel(N_PIXELS, LED_PIN_0, NEO_GRB + NEO_KHZ800); // Ring 1
Adafruit_NeoPixel  ring1 = Adafruit_NeoPixel(N_PIXELS, LED_PIN_1, NEO_GRB + NEO_KHZ800); // Ring 2
 
uint32_t Wheel(byte WheelPos);

void setup() {
  memset(vol, 0,sizeof(vol));
  ring0.begin();
  ring0.setBrightness(25);
  ring0.show();
  ring1.begin();
  ring1.setBrightness(25);
  ring1.show();
}

void loop() {
  uint8_t  i;
  uint16_t minLvl, maxLvl;
  int      n, height;
  n   = analogRead(MIC_PIN);                 // Raw reading from mic 
  n   = abs(n - 512 - DC_OFFSET);            // Center on zero
  n   = (n <= NOISE) ? 0 : (n - NOISE);      // Remove noise/hum
  lvl = ((lvl * 7) + n) >> 3;    // "Dampened" reading (else looks twitchy)
  
  // Calculate bar height based on dynamic min/max levels (fixed point):
  height = TOP * (lvl - minLvlAvg) / (long)(maxLvlAvg - minLvlAvg);

  if(height < 0L)       height = 0;      // Clip output
  else if(height > TOP) height = TOP;
  if(height > peak)     peak   = height; // Keep 'peak' dot at top

  // Color pixels based on rainbow gradient
  for(i=0; i<N_PIXELS; i++) {  
    uint8_t mirroredIndex = (N_PIXELS - 1) - i;

    if(i >= height)           {
       ring0.setPixelColor(i,   0,   0, 0);
       ring1.setPixelColor(mirroredIndex,   0,   0, 0);
    } else {
       uint32_t color = Wheel(map(i, 0, N_PIXELS - 1, 30, 150));
       ring0.setPixelColor(i, color);
       ring1.setPixelColor(mirroredIndex, color);
    } 
  }
   ring0.show(); // Update Ring
   ring1.show(); // Update Ring

  vol[volCount] = n;                      // Save sample for dynamic leveling
  if(++volCount >= SAMPLES) volCount = 0; // Advance/rollover sample counter

  // Get volume range of prior frames
  minLvl = maxLvl = vol[0];
  for(i=1; i<SAMPLES; i++) {
    if(vol[i] < minLvl)      minLvl = vol[i];
    else if(vol[i] > maxLvl) maxLvl = vol[i];
  }
  // minLvl and maxLvl indicate the volume range over prior frames, used
  // for vertically scaling the output graph (so it looks interesting
  // regardless of volume level).  If they're too close together though
  // (e.g. at very low volume levels) the graph becomes super coarse
  // and 'jumpy'...so keep some minimum distance between them (this
  // also lets the graph go to zero when no sound is playing):
  if((maxLvl - minLvl) < TOP) maxLvl = minLvl + TOP;
  minLvlAvg = (minLvlAvg * 63 + minLvl) >> 6; // Dampen min/max levels
  maxLvlAvg = (maxLvlAvg * 63 + maxLvl) >> 6; // (fake rolling average)
}

// Input a value 0 to 255 to get a color value.
// The colors are a transition r - g - b - back to r.
uint32_t Wheel(byte WheelPos) {
  if(WheelPos < 85) {
   return ring0.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
   return ring1.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
  } else if(WheelPos < 170) {
   WheelPos -= 85;
   return ring0.Color(255 - WheelPos * 3, 0, WheelPos * 3);
   return ring1.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  } else {
   WheelPos -= 170;
   return ring0.Color(0, WheelPos * 3, 255 - WheelPos * 3);
   return ring1.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
}
