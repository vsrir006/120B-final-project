
/*  Vinay Sriramineni vsrir007

 *  Discussion Section: 021

 *  final project 

 *        

 *  I acknowledge all content contained herein, excluding template or example code, is my own original work.

 *  Demo:   https://www.youtube.com/watch?v=f62q8m15iIo 
*/

#include <avr/interrupt.h>
#include <avr/io.h>
#include "serialATmega.h"
#include "timerISR.h"
#include "periph.h"
#include "LCD.h"
#include "helper.h"



#define NUM_TASKS 5 //TODO: Change to the number of tasks being used

volatile unsigned char joy_state= 0;
volatile unsigned char jox_state= 0;
int l = 2999;


unsigned char k=0;

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	signed 	 char state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;


//TODO: Define Periods for each task
const unsigned long Task_1 = 100;
const unsigned long Task_2 = 1;
const unsigned long Task_3 = 20;
const unsigned long Task_4 = 20;
const unsigned long Task_5 = 10;

// e.g. const unsined long TASK1_PERIOD = <PERIOD>
const unsigned  long GCD_PERIOD = findGCD(Task_2,Task_5);// dont need to calculate GCD of the other 2 since its multiple of 500

task tasks[NUM_TASKS]; // declared task array with 5 tasks
enum joystick{init2, wait1, right, left,};

enum motor_state{init3, move};
enum joystickx{init4, wait2, up, down};
enum LDC_positons{init1, wait, display};


int stages[8] = {0b0001, 0b0011, 0b0010, 0b0110, 0b0100, 0b1100, 0b1000, 0b1001};//Stepper motor phases

//TODO: Create your tick functions for each task


enum servo_state{init5,move2} servo_state;

int servo_tick(int state) {
  switch (state)
  {
  case init5:
    servo_state = move2;
    break;
  case move2:
  servo_state = move2;
  break;
  default:
    break;
  }
  switch (state)
  {
  case init5: break;
  case move2:
  if (state == move2) {
    int servo_position = ADC_read(PINC1);
    OCR1A = map_value(0, 1023, 999, 4999, servo_position);
  }
  break;
  default:
    break;
  }
  return servo_state;
}

char* msg1 = (char*)"Servo Active";
char* msg2 = (char*)"Stepper Active";
int LCD_States(int state) {


  switch (state)
  {
  case init2:
    state = wait;
       if (joy_state!=0 || jox_state != 0) {
      state = display;
    }
    break;
  case wait:
    state = display;
    break;
  case display:
    if (joy_state==0 && jox_state == 0) {
      state = wait;
    }
  break;
  default:
    break;
  }
  switch (state)
  {
  case init1: break;
  case wait: 
    lcd_clear(); 
    break;
  case display: 
    if (joy_state >0) {
      lcd_clear();
      lcd_goto_xy(1, 0);
      lcd_write_str(msg2);
    } 

    if (jox_state >0) {
      lcd_goto_xy(0,0);
      lcd_write_str(msg1);
    } 

  break;
    
    
  
  default:
    break;
  }
  return state;
}

int motor(int state) {
  switch (state)
  {
  case init3:
    state = move;
    break;
  case move:
  break;
  default:
    break;
  }
  switch (state)
  {
  case init3: break;
  case move: 
    if (joy_state ==1) {
        k = (k+1)%8;
        PORTC = (PORTC & 0xC3) | (stages[k] << 2);
        

      
    } else if (joy_state ==2) {
        if (k>0) {
          k--;
        } else {
          k=7;
        }
  
        PORTC = (PORTC & 0xC3) | (stages[k] << 2);
        
    } 
  break;
  default:
    break;
  }
  return state;
}

int joystick_Tick(int state) {
  switch(state){
    case init2:
      state = wait1;
    break;
    case wait1:
      if (ADC_read(PINC0)>600) {
        state = right;
      } else if (ADC_read(PINC0)<400) {
        state = left;
      }
    break;
    case right:
      if (ADC_read(PINC0)>600) {
        state = right;
      } else{
        state = wait1;
      }
    break;
    case left: 
      if (ADC_read(PINC0)<400) {
        state = left;
      } else{
        state = wait1;
      }


    break;
    default:
    break;
    
  }
  switch (state)
  {
    case init2:break;
    case wait1: 
      joy_state= 0;
    break;
    case right: 
      joy_state= 1;

    break;
    case left:
      joy_state= 2;
    break;

    
    

  default:
    break;
  }
  return state;
}
int joystick_TickX(int state) {
  switch(state){
    case init4:
      state = wait2;
    break;
    case wait2:
      if (ADC_read(PINC1)>600) {
        state = up;
      } else if (ADC_read(PINC1)<400) {
        state = down;
      }
    break;
    case up:
      if (ADC_read(PINC1)>600) {
        state = up;
      } else{
        state = wait2;
      }
    break;
    case down: 
      if (ADC_read(PINC1)<400) {
        state = down;
      } else{
        state = wait2;
      }
    break;


    default:
    break;
    
  }
  switch (state)
  {
    case init4:break;
    case wait2: 
      jox_state= 0;
    break;
    case up: 
      jox_state= 2;

    break;
    case down:
      jox_state= 1;
    break;
  default:
    break;
  }
  return state;
}


void TimerISR() {
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}





int main(void) {
    //TODO: initialize all your inputs and ouputs
      DDRC  = 0b00111100;
      PORTC = 0b00000000;

      DDRB = 0b00111110;
      PORTB = 0b00000001;

      DDRD = 0b00111100;
      PORTD = 0b11000000;
  

    ADC_init();   // initializes ADC


    //TODO: Initialize the buzzer timer/pwm(timer0)

    //TODO: Initialize the servo timer/pwm(timer1)
    TCCR1A |= (1 << WGM11) | (1 << COM1A1); //COM1A1 sets it to channel A
    TCCR1B |= (1 << WGM12) | (1 << WGM13) | (1 << CS11); //CS11 sets the prescaler to be 8
    //WGM11, WGM12, WGM13 set timer to fast pwm mode

    ICR1 = 39999; //20ms pwm period

    OCR1A = 2999;

    unsigned char j =0;
    //TODO: Initialize tasks here
    // e.g. 
    // tasks[0].period = ;
    // tasks[0].state = ;
    // tasks[0].elapsedTime = ;
    // tasks[0].TickFct = ;
    tasks[j].state = init2;
    tasks[j].period = Task_1;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &joystick_Tick;
    ++j;
    tasks[j].state = init3;
    tasks[j].period = Task_2;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &motor;
    ++j;
    tasks[j].state = init4;
    tasks[j].period = Task_3;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &joystick_TickX;
    ++j;
    tasks[j].state = init1;
    tasks[j].period = Task_4;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &LCD_States;
    ++j;
    tasks[j].state = init5;
    tasks[j].period = Task_5;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &servo_tick;
    ++j;
    lcd_init();
    lcd_clear();
    serial_init(9600);
    TimerSet(GCD_PERIOD);
    TimerOn();

    lcd_init();
    lcd_clear();
    while (1) {

    }

    return 0;
}