#include <p18cxxx.h>
#include <EEPROM.h>
#include <LCDmodified.h>
#include <delays.h>

#define StartPB   PORTBbits.RB0
#define ExtraPB   PORTBbits.RB1
#define ResetPB   PORTBbits.RB2
#define PauseSW   PORTBbits.RB3

#define GreenLED  PORTCbits.RC0
#define YellowLED PORTCbits.RC1
#define RedLED    PORTCbits.RC2
#define Buzzer    PORTEbits.RE0

// EEPROM addresses used to save timer status, state, and remaining time
#define EE_STATUS  0x00
#define EE_STATE   0x01
#define EE_TIME_H  0x02
#define EE_TIME_L  0x03

// EEPROM status values
#define POWER_OFF  0
#define POWER_CUT  1

typedef enum {
    IDLE,
    RUNNING,
    PAUSED,
    WARNING,
    FINISHED,
    EXTRA_TIME
} State_t;

State_t State;   // stores the current state
unsigned char intCount,minutes,seconds,lastLCDState,decrementFlag;
unsigned char powerCut;   // stores if the timer was interrupted by power cut
char digits[4];
unsigned int remainingSeconds;
char lcdTime[5];  // MM:SS for the LCD

void setup(void); //prototype
void UpdateDigits(void); //prototype
void StateMachine(void); //prototype
void InitLCD(void) ; //prototype
void DisplayTime(void); //prototype
void Beep(unsigned int cycles); //prototype
void SaveEEPROM(void); //prototype
void ReadEE(unsigned char, unsigned char *); // EEPROM read prototype
void Wrt2EE(unsigned char, unsigned char);   // EEPROM write prototype

void main(void){
    setup();

    while(1){
        StateMachine();
    }
}

void setup(void){

    unsigned char eeState, eeHigh, eeLow; // variables used to read saved EEPROM values

    TRISD = 0x00;      // PORTD output for 7-segment segments
    ANSELD = 0x00;     // PORTD digital

    TRISA &= 0xF0;     // RA0-RA3 outputs for digit selection
    ANSELA &= 0xF0;    // RA0-RA3 digital

    TRISB = 0x0F;   //RB0-RB3 input Start,Extra Time,Reset push buttons,Pause switch,4 5 6 7 output 
    ANSELB =0X00; //PORTB digital 

    INTCON2bits.RBPU = 0;   // Enable PORTB weak pull-ups
    WPUBbits.WPUB0 = 1;     // Pull-up for Start
    WPUBbits.WPUB1 = 1;     // Pull-up for Extra Time
    WPUBbits.WPUB2 = 1;     // Pull-up for Reset
    WPUBbits.WPUB3 = 1;     // Pull-up for Pause switch

    TRISC &= 0x00;     // RC0 Green, RC1 Yellow, RC2 Red outputs
    ANSELC &= 0x00;    // RC0-RC2 digital

    GreenLED = 0;
    YellowLED = 0;
    RedLED = 0;

    TRISEbits.TRISE0 = 0;    // RE0 output for buzzer
    ANSELEbits.ANSE0 = 0;    // RE0 digital
    Buzzer = 0;              // buzzer OFF

    intCount = 0;
    decrementFlag = 0;

    // Read EEPROM status first.
    // If powerCut was saved as 1, this means power was removed during operation.
    ReadEE(EE_STATUS, &powerCut);

    if(powerCut == POWER_CUT){
        // Restore the saved state and remaining time after power returns
        ReadEE(EE_STATE, &eeState);
        ReadEE(EE_TIME_H, &eeHigh);
        ReadEE(EE_TIME_L, &eeLow);

        State = eeState;
        remainingSeconds = ((unsigned int)eeHigh << 8) | eeLow;
      
    }
    else
    {
        remainingSeconds = 5400;   // 90:00
        State = IDLE;              // Start from idle state
    }

    UpdateDigits();            // Prepare digits[] before ISR starts

    InitLCD();
    lastLCDState=0;
    lastLCDState = 255;       // force first state entry to refresh LCD
    TMR0H = 0xFD;             // Load high byte first for 5 ms preload
    TMR0L = 0x8F;             // Load low byte second for 5 ms preload
    INTCONbits.TMR0IF = 0;    // Clear Timer0 flag before enabling interrupt
    INTCONbits.TMR0IE = 1;    // Enable Timer0 interrupt
    INTCONbits.GIE = 1;       // Enable global interrupts
    T0CON = 0b10000010;       // Timer0 ON, 16-bit, internal clock, prescaler 1:8
}

// Save current operation status, state, and remaining time to EEPROM
void SaveEEPROM(void)
{
    Wrt2EE(powerCut, EE_STATUS);
    Wrt2EE(State, EE_STATE);
    Wrt2EE((unsigned char)(remainingSeconds >> 8), EE_TIME_H);
    Wrt2EE((unsigned char)(remainingSeconds), EE_TIME_L);

    INTCONbits.GIE = 1; // EEPROM library disables interrupts, so enable them again
}

void UpdateDigits(void){
    minutes = remainingSeconds / 60;
    seconds = remainingSeconds % 60;

    digits[0] = minutes / 10;   // tens of minutes  -> leftmost
    digits[1] = minutes % 10;   // units of minutes
    digits[2] = seconds / 10;   // tens of seconds
    digits[3] = seconds % 10;   // units of seconds
    PORTD = (digits[0] << 4) | digits[1];        // minutes tens + minutes ones
    PORTB = (PORTB & 0x0F) | (digits[2] << 4);   // seconds tens
    PORTC = (PORTC & 0x0F) | (digits[3] << 4);   // seconds ones, preserve LEDs
}

void DisplayTime(void){
    lcdTime[0] = digits[0] + '0'; // convert digit value (0-9) to ASCII by adding '0' (0x30)
    lcdTime[1] = digits[1] + '0';
    lcdTime[2] = ':';
    lcdTime[3] = digits[2] + '0';
    lcdTime[4] = digits[3] + '0';

    DispVarStr(lcdTime, Ln1Ch0 + 11, 5);
}

// Toggles RE0 to generate a square wave the buzzer can produce a tone from.
// cycles = number of full on/off pulses
void Beep(unsigned int cycles)
{
    unsigned int i;
    for(i = 0; i < cycles; i++)
    {
        Buzzer = 1;
        Delay100TCYx(5);   // half period - high
        Buzzer = 0;
        Delay100TCYx(5);   // half period - low
    }
    Buzzer = 0;            // buzzer is off when done
}

void StateMachine(void){
    
    switch (State){
        
        case IDLE:
            GreenLED=0;
            YellowLED=0;
            RedLED =0;
            if(lastLCDState != State){
            DispBlanks(Ln1Ch0, 16); // clear display
            DispBlanks(Ln2Ch0, 16);

            DispRomStr(Ln1Ch0, (ROM *)"IDLE"); // display idle row 1
            DispRomStr(Ln2Ch0, (ROM *)"Press START"); // display press start row 2

            DisplayTime(); // display current time

            Beep(50);      // idle beep

            lastLCDState = State; // update laststate with current state
            }
            
            if(!StartPB){ // active low PB
                Delay10KTCYx(2);   // debounce press ~20 ms
                while(!StartPB);    // wait until Start PB is released
                Delay10KTCYx(2);   // debounce release
                State=RUNNING;
                powerCut = POWER_CUT; // indicate operation, restore if power is cut
                SaveEEPROM();
                break;
            }
            break;

        case RUNNING:
            GreenLED=1;
            YellowLED=0;
            RedLED =0;
            if(lastLCDState != State){
                DispBlanks(Ln1Ch0, 16);
                DispBlanks(Ln2Ch0, 16);

                DispRomStr(Ln1Ch0, (ROM *)"Remaining:");
                DispRomStr(Ln2Ch0, (ROM *)"Exam in progress");

                DisplayTime();

                // double beep - exam started
                Beep(50);
                Delay10KTCYx(5);
                Beep(50);

                lastLCDState = State;
            }
            if (!PauseSW){
                State = PAUSED;
                SaveEEPROM();
                break;
            }
            if(remainingSeconds<=300){
                State=WARNING;
                SaveEEPROM();
                break;
            }
            if(decrementFlag){
                remainingSeconds--; //decrement timer by 1 sec
                UpdateDigits();     //update the new remaining time
                DisplayTime();
                decrementFlag=0;

                // Save current time every second so it can be restored after power cut
                SaveEEPROM();
            }
            break;

        case PAUSED:
            YellowLED=1;
            GreenLED= 0;
            RedLED=0;
            if(lastLCDState != State){
                DispBlanks(Ln1Ch0, 16);
                DispBlanks(Ln2Ch0, 16);

                DispRomStr(Ln1Ch0, (ROM *)"PAUSED");
                DispRomStr(Ln2Ch0, (ROM *)"Reset/resume");

                DisplayTime();

                Beep(80);   // single beep for pause

                lastLCDState = State;
            }
            if(!ResetPB){
               Delay10KTCYx(2);   // debounce press ~20 ms
               while(!ResetPB);    // wait until Reset PB is released
               Delay10KTCYx(2);   // debounce release
               intCount = 0;
               decrementFlag = 0;
               remainingSeconds = 5400;
               UpdateDigits(); 
               State= IDLE;
               powerCut = POWER_OFF; // reset ended the operation, so do not restore after power on
               SaveEEPROM();
              break;
            }
            else if(PauseSW){
                if(remainingSeconds<=300){
                State= WARNING;
                 }
                else{
                State=RUNNING;
                }

                SaveEEPROM();
                break;
           }
         
            break;

        case WARNING:
            GreenLED=1;
            YellowLED=0;
             if(lastLCDState != State){
                DispBlanks(Ln1Ch0, 16);
                DispBlanks(Ln2Ch0, 16);

                DispRomStr(Ln1Ch0, (ROM *)"LAST 5 MIN");
                DispRomStr(Ln2Ch0, (ROM *)"Ending Soon");

                DisplayTime();

                // three short beeps for warning state
                Beep(40);
                Delay10KTCYx(4);
                Beep(40);
                Delay10KTCYx(4);
                Beep(40);

                lastLCDState = State;
            }
            
             if(!PauseSW){
                State= PAUSED;
                SaveEEPROM();
                break;
            }
            if(remainingSeconds==0){
                State=FINISHED;
                powerCut = POWER_OFF; // exam ended, so start fresh after power on
                SaveEEPROM();
                break;
            }
            if(decrementFlag){
                remainingSeconds--; //decrement timer by 1 sec
                UpdateDigits();     //update the new remaining time
                DisplayTime();      //update the new LCD time
                decrementFlag=0;
                RedLED = !RedLED;


                // Save current time every second so it can be restored after power cut
                SaveEEPROM();
            }
         
            break;

        case FINISHED:
            RedLED=1;
            GreenLED=0;
            YellowLED=0;
             if(lastLCDState != State){
            
                DispBlanks(Ln1Ch0, 16);
                DispBlanks(Ln2Ch0, 16);

                DispRomStr(Ln1Ch0, (ROM *)"Time is Up!");
                DispRomStr(Ln2Ch0, (ROM *)"Reset/Extra");

                DisplayTime();
                lastLCDState = State;
            }

            // repeating alarm pattern while time is up
            Beep(80);
            Delay10KTCYx(40);

            if(!ResetPB){
               Delay10KTCYx(2);   // debounce press ~20 ms
               while(!ResetPB);    // wait until Reset PB is released
               Delay10KTCYx(2);   // debounce release
               intCount = 0;
               decrementFlag = 0;
               remainingSeconds = 5400;       
               UpdateDigits(); 
               State= IDLE;
               powerCut = POWER_OFF; // reset ended the operation
               SaveEEPROM();
              break;
            }
            if(!ExtraPB){
            Delay10KTCYx(2);   // debounce press ~20 ms
            while(!ExtraPB);    // wait until Extra Time PB is released
            Delay10KTCYx(2);   // debounce release
            remainingSeconds=300;          // load 5 minutes for extra time
            intCount = 0;
            decrementFlag = 0;
            UpdateDigits();
            State=EXTRA_TIME;
            powerCut = POWER_CUT; // extra time is active, so restore after power cut
            SaveEEPROM();
            }
            
            break;

        case EXTRA_TIME:
             if(lastLCDState != State){
            
                DispBlanks(Ln1Ch0, 16);
                DispBlanks(Ln2Ch0, 16);

                DispRomStr(Ln1Ch0, (ROM *)"EXTRA TIME");
                DispRomStr(Ln2Ch0, (ROM *)"+5 min added");

                DisplayTime();

                // double beep to confirm extra time
                Beep(50);
                Delay10KTCYx(5);
                Beep(50);

                lastLCDState = State;
                Delay10KTCYx(100);   // hold the EXTRA message ~1 sec before going to WARNING
            }
            State=WARNING;
            SaveEEPROM();
           
            break;
        }
    }

#pragma code ISR=0x0008
#pragma interrupt ISR

void ISR(void){
    if (INTCONbits.TMR0IF){
        INTCONbits.TMR0IF = 0;   // Clear Timer0 interrupt flag
        TMR0H = 0xFD;            // Reload high byte for 5 ms
        TMR0L = 0x8F;            // Reload low byte for 5 ms

        // count 5ms ticks only while the timer should be running
        if (State == RUNNING || State == WARNING){
            intCount++;
            if(intCount==200){       // 200 * 5ms = 1 second elapsed
                intCount=0;
                decrementFlag = 1;   // signal for State to decrement
            }     
        }
    }
}
