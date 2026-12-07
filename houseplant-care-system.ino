// Group 20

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
// Serial Monitor
 #define RDA 0x80
 #define TBE 0x20  
 volatile unsigned char *myUCSR0A = (unsigned char *)0x00C0;
 volatile unsigned char *myUCSR0B = (unsigned char *)0x00C1;
 volatile unsigned char *myUCSR0C = (unsigned char *)0x00C2;
 volatile unsigned int  *myUBRR0  = (unsigned int *) 0x00C4;
 volatile unsigned char *myUDR0   = (unsigned char *)0x00C6;

// OTHER DEFINITION
// global ticks counter
unsigned int currentTicks = 65535;
unsigned char timer_running = 0;
volatile int mode = 0; // 0 is OFF, 1 is IDLE, 2 is ACTIVE, 3 (or anything else) is ERROR

// buzzes periodically rather than any melody; ergo, no frequencies needed

void setup() {
 // put your setup code here, to run once:
 attachInterrupt(INT0_vect, startButton, RISING)
}

void loop() {
 // put your main code here, to run repeatedly:
}

// Start Button ISR
void startButton() {
  if(mode == 0) {
   mode = 1;
  }
}
