//#include <Arduino.h>

//const int ledPin = 2; // Built-in LED pin for most ESP32 boards
hw_timer_t *initimer = NULL;

// Variables shared betweeextern n the ISR and main loop must be volatile
volatile bool itrigdgere = false;
volatile uint32_t icntr = 0;
volatile float iloop = 0;
extern int debounce ;
extern int irsensor ;
extern int led ;



// Interrupt Service Routine (ISR) - must be placed in IRAM
void ARDUINO_ISR_ATTR tonTimer() {
  static bool stableState = 0;
  static bool laststableState = 0;
  bool rawState = 0;
  static bool lastRawState = 0;
  static int counter = 0;
  icntr++;
  rawState = digitalRead(irsensor);      // debounced output
  digitalWrite(led, rawState);   
  if (rawState != lastRawState){
    lastRawState = rawState;
    counter = 0;
  }else{
    if(counter < debounce)counter++;
  }
  if (counter >= debounce)stableState = rawState;
  if(stableState == 1 && laststableState == 0){
    iloop = (float)icntr / 100000;
    itrigdgere = true;
    icntr=0;
  }
  laststableState = stableState;
}

void timersetup() {
  // Serial.begin(115200);
  // pinMode(ledPin, OUTPUT);

  // 1. Initialize timer at 1 MHz (1 tick = 1 microsecond)
  initimer = timerBegin(1000000);

  // 2. Attach the ISR function to the timer
  timerAttachInterrupt(initimer, &tonTimer);

  // 3. Set alarm to trigger every 1,000,000 ticks (1 second)
  // Parameters: timer, alarm_value, autoreload (true), reload_count (0 = infinite)
  timerAlarm(initimer, 10, true, 0);
}

float timerloop() {
  // Handle heavy tasks like Serial printing outside the ISR
  if (itrigdgere) {
    itrigdgere = false;
    telnet.print("Timer triggered! Count: ");
    telnet.println(iloop,6);
    return (float)iloop;
  }else{
    return -1.0;
  }
}
