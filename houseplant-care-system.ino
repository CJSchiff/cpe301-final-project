// Group 20: David Craven, Gunnar Storey, Colin Schiff

// Library imports
#include <RTClib.h>
#include <LiquidCrystal.h>

// PIN/REGISTER DEFINITION
// Timer and Port B (Buzzer, etc)
volatile unsigned char *myTCCR1A = (unsigned char *) 0x80;
volatile unsigned char *myTCCR1B = (unsigned char *) 0x81;
volatile unsigned char *myTCCR1C = (unsigned char *) 0x82;
volatile unsigned char *myTIMSK1 = (unsigned char *) 0x6F;
volatile unsigned int *myTCNT1 = (unsigned int *) 0x84;
volatile unsigned char *myTIFR1 = (unsigned char *) 0x36;
volatile unsigned char *portDDRB = (unsigned char *) 0x24;
volatile unsigned char *portB = (unsigned char *) 0x25;
volatile unsigned int frequency = 440;
bool stopFlag = true;
// Sensor
volatile unsigned char* my_ADMUX = (unsigned char*) 0x7C;
volatile unsigned char* my_ADCSRB = (unsigned char*) 0x7B;
volatile unsigned char* my_ADCSRA = (unsigned char*) 0x7A;
volatile unsigned int* my_ADC_DATA = (unsigned int*) 0x78;
unsigned char* channel0 = (unsigned char*) 0b0000;
// Serial Monitor
 #define RDA 0x80
 #define TBE 0x20  
 volatile unsigned char *myUCSR0A = (unsigned char *)0x00C0;
 volatile unsigned char *myUCSR0B = (unsigned char *)0x00C1;
 volatile unsigned char *myUCSR0C = (unsigned char *)0x00C2;
 volatile unsigned int *myUBRR0  = (unsigned int *) 0x00C4;
 volatile unsigned char *myUDR0   = (unsigned char *)0x00C6;
// Ports A and E (Buttons)
volatile unsigned char *portDDRA = (unsigned char *) 0x21;
volatile unsigned char *portA = (unsigned char *) 0x22;
volatile unsigned char *pinA = (unsigned char *) 0x20;
volatile unsigned char *portDDRE = (unsigned char *) 0x2D;
volatile unsigned char *portE = (unsigned char *) 0x2E;
volatile unsigned char *pinE = (unsigned char *) 0x2C;
// Ports C and G (LEDs)
volatile unsigned char *portDDRC = (unsigned char *) 0x27;
volatile unsigned char *portC = (unsigned char *) 0x28;
volatile unsigned char *portDDRG = (unsigned char *) 0x33;
volatile unsigned char *portG = (unsigned char *) 0x34;

// OTHER DEFINITION
// global ticks counter
unsigned int currentTicks = 65535;
unsigned char timer_running = 0;
volatile int mode = 0; // 0 is OFF, 1 is IDLE, 2 is ACTIVE, 3 (or anything else) is ERROR
// RTC definition?
RTC_DS1307 rtc;
// Flags and Timers
volatile int countingFlag = 0; // at 0, it's not currently counting down.  at 1, it is.
volatile unsigned long extremeTimer = 4294967295; // for millis() purposes; initial value
//volatile int buzzerFlag = 0; // at 0, no noise.  at 1, noise.
 // unnecessary actually!  synonymous with mode being 2, if i'm looking at it right
// LCD definition
const int RS = 13, EN = 12, D4 = 6, D5 = 5, D6 = 4, D7 = 3; // affixed!
int right=0,up=0;
int dir1=0,dir2=0;
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);
// Misc
int pastLevel = 0;

// Easy-to-modify setting variables
int maxThreshold = 30; // for now!  ensures anything above covers most of it!  probably would want it higher in the proper
// build though
int minThreshold = 7; // making it large for demonstration purposes; will want to recalibrate when flashed onto system
int timerLength = 5000; //please note it would be 86.4 million under normal circumstances; it's only 5 seconds here for demonstration purposes

void setup() {
 // put your setup code here, to run once:
 attachInterrupt(digitalPinToInterrupt(2), startButton, RISING);
 rtc.begin();
 rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
 U0init(9600); //set up UART
 adc_init(); //set up ADC
 lcd.begin(16, 2); // number of coluns and rows
 
  lcd.clear();
  lcd.home();
  lcd.print("OFF");

 // PIN MODES
 // Buttons (all input: pins 2, 22, 24 - that's PE4, PA0, PA2).  going with DDR 0 PORT 1 for input pullup
 *portDDRA &= 0b11111010; //make PA0 and PA2 INPUTs
 *portA &= 0b11111010; //make PA0 and PA2 have PULLUP turned off
 *portDDRE &= 0b11101111; // PE4 is INPUT
 *portE &= 0b11101111; // PE4 has PULLUP turned off
 // LEDs (all output: pins 33, 35, 37, 39 - that's PC4, PC2, PC0, PG2)
 *portDDRC |= 0b00010101; //make PC4, PC2, PC0 outputs
 *portDDRG |= 0b00000100; //make PG2 output
 // Buzzer (output: pin 26 - that's PB7)
 *portDDRB |= 0b10000000; //make PB7 output
}

void loop() {
 // put your main code here, to run repeatedly:
 // check + sense
  int currentLevel = adc_read(channel0);
if(mode == 1) { // only happens in IDLE!
  if(currentLevel <= maxThreshold && currentLevel >= minThreshold) {
  //if the value is less than the threshold display the value on the Serial monitor
    //sayIt(currentLevel); //CUT OUT WHEN RTC + SERIAL REVAMP IS DONE
    countingFlag = 0;
  } else {
    // check if countingFlag is 0.  if so, set it to 1 and begin timer
   if(countingFlag == 0) {
    countingFlag = 1;
    extremeTimer = millis(); // begin timer
   }
  }
 // buzzer set if it's been long enough!
 if(millis() >= (extremeTimer + timerLength)) {
  // dear computer, please annoy the user into watering their plant
  mode = 2;
 }
}
if(currentLevel <= maxThreshold && currentLevel >= minThreshold && mode == 2) {
  //repeated again so as to have a way to re-enter mode 1!  probably awkward implementation
  mode = 1;
}
 
 // START button is already covered by interrupt; no need to double up
 // OFF button - if PA0 is HIGH, then go to OFF regardless of state
  if((0b00000001 & *pinA) != 0) {
    mode = 0;
    lcd.clear();
    lcd.home();
    lcd.print("OFF");
  }
 // RESET button - if PA2 is HIGH, then go to IDLE if in ERROR
 if((0b00000100 & *pinA) != 0) {
    if(mode >= 3) {
       mode = 1;
    }
 }
 
 // mode LED dictation
 if(mode == 0) {
  // 33 on, others off - OFF (blue)
  *portC &= 0b11101010; //33, 35, 37 off
  *portG |= 0b00000100; //39 on
 } else if(mode == 2) {
  // 35 on, others off - ACTIVE (green) 
  *portC |= 0b00000100; //35 on
  *portC &= 0b11101110; //33, 37 off
  *portG &= 0b11111011; //39 off
 } else if(mode == 1) {
   // 37 on, others off - IDLE (yellow)
  *portC |= 0b00000001; //37 on
  *portC &= 0b11101011; //33, 35 off
  *portG &= 0b11111011; //39 off
 } else {
  // 39 on, others off - ERROR (red)
  *portC |= 0b00010000; //33 on
  *portC &= 0b11111010; //35, 37 off
  *portG &= 0b11111011; //39 off
 }
 
 // making buzzer match its flag: mode 2
 // if(mode == 2) {
 // *portB |= 0b10000000; //26 on
 // Serial.print("!");
 //} else {
 // *portB &= 0b01111111; //26 off
 //}
 // (OBSOLETE!  We're just connecting it to the green LED anyway!)

 // LCD Records
  if(millis() % 60000 == 0 && mode != 0) {
    lcd.clear();
    lcd.home();
    lcd.print("HUMIDITY: ");
    lcd.print(currentLevel);
    if(currentLevel > maxThreshold || currentLevel < minThreshold) {
      lcd.setCursor(0,1);
      lcd.print("ISSUE!!!");
    }
  }

 // Regular Serial Monitor Report
 if(millis() % 60000 == 0) {
  DateTime currentTime = rtc.now();
  String toOutput = currentTime.toString("[hh:mm AP] - ");
  String stringLevel = String(currentLevel);
  toOutput = toOutput + "Humidity: " + currentLevel; 
  int bufferLength = 13 + 10 + stringLevel.length() + 1; //extending it by 1 works, but leaves a box
  char buffer[bufferLength];
  toOutput.toCharArray(buffer,bufferLength);
  
  for(int i=0; i < bufferLength; i++) {
    U0putchar(buffer[i]);
  }
  U0putchar('\n');
 }

 // Checks for dramatic fluctuation
 if(abs(currentLevel - pastLevel) > 75) {
  mode = 3;
 }
 pastLevel = currentLevel;
}

// All ADC/Analog Stuff
void adc_init() //write your code after each commented line and follow the instruction 
{
  // setup the A register
 // set bit 7 to 1 to enable the ADC 
 *my_ADCSRA |= 0b10000000;
 // clear bit 5 to 0 to disable the ADC trigger mode
 *my_ADCSRA &= 0b11011111;
 // clear bit 3 to 0 to disable the ADC interrupt 
 *my_ADCSRA &= 0b11110111;
 // clear bit 0-2 to 0 to set prescaler selection to slow reading
 *my_ADCSRA &= 0b11111000;

  // setup the B register
 // clear bit 3 to 0 to reset the channel and gain bits
 *my_ADCSRB &= 0b11110111;
 // clear bit 2-0 to 0 to set free running mode
 *my_ADCSRB &= 0b11111000;

  // setup the MUX Register
 // clear bit 7 to 0 for AVCC analog reference
 *my_ADMUX &= 0b01111111;
 // set bit 6 to 1 for AVCC analog reference
 *my_ADMUX |= 0b01000000;
  // clear bit 5 to 0 for right adjust result
 *my_ADMUX &= 0b11011111;
 // clear bit 4-0 to 0 to reset the channel and gain bits
 *my_ADMUX &= 0b11100000;
}

unsigned int adc_read(unsigned char adc_channel_num) //work with channel 0
{
  // clear the channel selection bits (MUX 4:0)
  *my_ADMUX &= 0b11110000;

  // clear the channel selection bits (MUX 5) hint: it's not in the ADMUX register
  *my_ADMUX &= 0b11011111; // the hint's a little worrying, and i supposedly can't write to it...
 
  // set the channel selection bits for channel 0
  *my_ADMUX |= adc_channel_num; //assuming i'm inputting it as binary?

  // set bit 6 of ADCSRA to 1 to start a conversion
  *my_ADCSRA |= 0b01000000;

  // wait for the conversion to complete
  while((*my_ADCSRA & 0x40) != 0);
  // return the result in the ADC data register and format the data based on right justification (check the lecture slide)

  unsigned int val = (*my_ADC_DATA & 0x03FF); //not sure if this takes care of the garbage data but
  return val;
}

// All Serial Stuff
void U0init(int U0baud)
{
 unsigned long FCPU = 16000000;
 unsigned int tbaud;
 tbaud = (FCPU / 16 / U0baud - 1);
 // Same as (FCPU / (16 * U0baud)) - 1;
 *myUCSR0A = 0x20;
 *myUCSR0B = 0x18;
 *myUCSR0C = 0x06;
 *myUBRR0  = tbaud;
}
unsigned char U0kbhit()
{
  return *myUCSR0A & RDA;
}
unsigned char U0getchar()
{
  return *myUDR0;
}
void U0putchar(unsigned char U0pdata)
{
  while((*myUCSR0A & TBE)==0);
  *myUDR0 = U0pdata;
}

//
// my super lazy way to turn int to hex, from Lab 6
//
unsigned char myHexConverter(unsigned char input)
{
  switch (input) {
    case 0:
      return '0';
    case 1:
      return '1';
    case 2:
      return '2';
    case 3:
      return '3';
    case 4:
      return '4';
    case 5:
      return '5';
    case 6:
      return '6';
    case 7:
      return '7';
    case 8:
      return '8';
    case 9:
      return '9';
    case 10:
      return 'A';
    case 11:
      return 'B';
    case 12:
      return 'C';
    case 13:
      return 'D';
    case 14:
      return 'E';
    case 15:
      return 'F';
    default:
      return '0';
  }
}

//
// also from Lab 6, here's my Serial output method!
//
void sayIt(unsigned char cs1) {
  //unsigned int leftSide = cs1 / 16;
  unsigned int rightSide = cs1 % 16;

  //U0putchar(myHexConverter(leftSide));
  U0putchar(myHexConverter(rightSide));

  //U0putchar('\n'); // the linebreak

  *myUDR0 = *myUDR0 & 0;
}

//
// Lab 5's provided delay function!
//
void MyDelay(unsigned int ticks)
{
 *myTCCR1B &= 0xF8; //makes sure timer is off
 *myTCNT1 = (unsigned int) (65536 - ticks); //loads counter
 *myTCCR1B |= 0b00000101; //Pre-scaler 1024, timer on (|= 0x05)?
 while((*myTIFR1 & 0x01)==0); //wait for TIFR overflow flag bit to be set
 *myTCCR1B &= 0xF8; //turn off the timer after getting delay
 *myTIFR1 |= 0x01; //clear the flag bit for next use
 // NOTE: Writing a 1 sets bit to 0!  Still not sure why.  Toggle?
}

// Start Button ISR
void startButton() {
  if(mode == 0) {
   mode = 1;
  }
}
