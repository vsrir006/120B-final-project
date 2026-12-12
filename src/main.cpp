/*  

 *  demo1: https://www.youtube.com/shorts/RqUKMX_YBxs 
    demo2: https://www.youtube.com/watch?v=Af9NLLdU4XY 

*/

#include <avr/interrupt.h>
#include <avr/io.h>
#include <math.h>
#include "serialATmega.h"
#include "timerISR.h"
#include "periph.h"
// #include "LCD.h"   // old character LCD driver: not used
#include "helper.h"
#include "Scope.h"
#include "st7735.h"
#include "spiAVR.h"



#define NUM_TASKS 9 //TODO: Change to the number of tasks being used

volatile unsigned char joy_state= 0;
volatile unsigned char jox_state= 0;
int l = 2999;
double servo_angle;
bool sensorFlag;
bool fireFlag;
bool resetFlag;
int reload = 30;
unsigned char user_health=100;
volatile float distance;
volatile unsigned char clickCount = 0;
unsigned char k=0;
unsigned char score;
unsigned char enemies = 3;
unsigned char enemies_copy =3;
bool blipActive = false;
bool hit = false;
unsigned char ticker = 0;
bool playing = false;
unsigned char lastHealth = 100;

\
long stepPos  = 0;
long pingStep = 0;
int  blipX = SC_CX, blipY = SC_CY;
bool blipDrawn = false;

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
const unsigned long Task_5 = 10;
const unsigned long Task_6 = 100;//button
const unsigned long Task_7 = 100;//sonar-read
const unsigned long Task_8 = 100;//fire logic
const unsigned long Task_9 = 50;//display blip
const unsigned long Task_10 = 100;//game screens

// e.g. const unsined long TASK1_PERIOD = <PERIOD>
const unsigned  long GCD_PERIOD = findGCD(Task_2,Task_5);// dont need to calculate GCD of the other 2 since its multiple of 1

task tasks[NUM_TASKS]; // declared task array with 5 tasks
enum joystick{init2, wait1, right, left,};

enum motor_state{init3, move};
enum joystickx{init4, wait2, up, down};
enum joystick_button{init6, off, pressed, sensor, fire,reset};
enum sensor_read{init7,idle};
enum fire_state{init8, wait8, check, reload_st};
enum display_move_state{init9, track};
enum game_state{init10, start_scr, start_release, play};

//Ballistics suvat equations to calculate max distance a projectile will fly assume
// Projectile: y = (v0 sin th) t - 1/2 g t^2,  x = (v0 cos th) t.
// Landing (y = 0): t = 2 v0 sin th / g  ->  x = v0^2 sin(2 th) / g.
// v0 is chosen so the longest shot (45 deg) lands at 48 cm = the last scope line.
#define G_CMS2       981.0
#define V0_CMS       217.0
#define HIT_TOL_CM   2.0
#define MAX_ELEV     45.0
#define HIT_TOL_PX   3


#define MSG_X  2
#define MSG_Y  120
void show_msg(const char *text, unsigned short color) {
  LCD_DrawString(MSG_X, MSG_Y, text, color, SC_BG);
}

double shot_distance(double angle_deg) {
  if (angle_deg <= 0) {
    return 0;
  }
  double th = angle_deg * M_PI / 180.0;
  double t  = 2.0 * V0_CMS * sin(th) / G_CMS2;
  return V0_CMS * cos(th) * t;
}

// Blip slight vraiation from the original plan I decided its easier to move the blip around the map than it is to move the whole crosshair.
  
#define STEPS_PER_PX 16

int blip_target_y() {
  if (servo_angle <= 0) {
    return SC_CY + (int)(2.0 * servo_angle);
  }
  return SC_CY + (int)((shot_distance(servo_angle) * SC_RET_NUM) / SC_RET_DEN);
}

int blip_target_x() {
  return SC_CX - (int)((stepPos - pingStep) / STEPS_PER_PX);
}

void draw_start_screen() {
  LCD_FillScreen(LCD_WHITE);
  LCD_DrawString(65, 50, "START", LCD_BLACK, LCD_WHITE);
  LCD_DrawString(56, 66, "SCORE:", LCD_BLACK, LCD_WHITE);
  LCD_DrawInt(92, 66, score, 0, LCD_BLACK, LCD_WHITE);
}

void start_game() {
  score = 0;
  user_health = 100;
  lastHealth = 100;
  enemies = 3;
  enemies_copy = 3;
  blipActive = false;
  blipDrawn = false;
  scope_draw_background();
  scope_set_hp(100);
  scope_set_enemies(enemies);
  scope_set_range(0);
}


int game_tick(int state) {
  switch (state) {
    case init10:
      draw_start_screen();
      state = start_scr;
      break;
    case start_scr:
      if (!(PINB & 0x01)) {
        state = start_release;
      }
      break;
    case start_release:
      if (PINB & 0x01) {
        sensorFlag = false;
        fireFlag = false;
        resetFlag = false;
        start_game();
        playing = true;
        state = play;
      }
      break;
    case play:
      if (user_health == 0) {
        playing = false;
        resetFlag = false;
        fireFlag = false;
        sensorFlag = false;
        blipActive = false;
        blipDrawn = false;
        draw_start_screen();
        state = start_scr;
      }
      break;
    default:
      state = init10;
      break;
  }
  switch (state) {
    case play:
      if (user_health != lastHealth) {
        lastHealth = user_health;
        scope_set_hp(user_health);
      }
      break;
    default:
      break;
  }
  return state;
}

int sensor_measure(int state) {
  if (!playing) {
    return state;
  }
  switch (state)
  {
  case init7:
    state = idle;
    break;
  case idle:
    break;


  default:
    break;

  }
  switch (state)
  {
  case init7:
    break;
  case idle:
    if (sensorFlag){
      sensorFlag = false;
      clickCount++;
      if(jox_state==0 && joy_state==0) {
        distance = sonar_read();
        scope_set_range((int)distance);   // range readout
        show_msg("scanned ", LCD_GREEN);
        pingStep   = stepPos;             // target is straight ahead right now
        blipActive = true;                // display_move draws it on its next tick
      }

    }
    break;

  default:
    break;
  }
  return state;
}

// Moves the blip when the turret moves. Only redraws when the position changes.
int display_move(int state) {
  if (!playing) {
    return state;
  }
  switch (state) {
    case init9:
      state = track;
      break;
    case track:
      break;
    default:
      state = init9;
      break;
  }
  switch (state) {
    case track: {
      if (!blipActive) {
        if (blipDrawn) {
          scope_erase_ping(blipX, blipY);
          blipDrawn = false;
        }
        break;
      }
      int nx = blip_target_x();
      int ny = blip_target_y();
      if (blipDrawn && nx == blipX && ny == blipY) {
        break;
      }
      if (blipDrawn) {
        scope_erase_ping(blipX, blipY);
      }
      blipX = nx;
      blipY = ny;
      scope_draw_ping(blipX, blipY);
      blipDrawn = true;
      break;
    }
    default:
      break;
  }
  return state;
}

int cnt=0;
int jobstick_tick(int state) {

  switch (state)
  {
  case init6:
    state = off;
    break;
  case off:
    if (!(PINB & 0x01)) {
      cnt=0;
      state = pressed;
    }
    break;
  case pressed:
    if ((PINB & 0x01)){
      if ( cnt < 10) {
        cnt=0;
        sensorFlag = true;
        if (playing) {
          show_msg("scan  ", LCD_GREEN);
        }
        state = sensor;
      } else if(cnt< 50) {
        fireFlag = true;
        cnt=0;
        state = fire;
      } else {
        cnt=0;
        state = off;
      }

    }
    break;
  case sensor:
    if (sensorFlag == false) {
      state = off;
    }
    break;
  case fire:
    if (fireFlag == false) {
      state = off;
    }
    break;
  case reset:
    if (cnt>10) {
      cnt=0;
      state = off;
    }
    break;

  default:
    break;
  }
   switch (state)
  {
    case init6: break;
    case off:
      sensorFlag=false;
      break;
    case pressed:

        cnt++;

        break;
    case sensor:
      break;
    case fire: break;
    case reset:
      cnt++;
      break;
  default:
    break;
  }
  return state;

}
int stages[8] = {0b0001, 0b0011, 0b0010, 0b0110, 0b0100, 0b1100, 0b1000, 0b1001};//Stepper motor phases


enum servo_state{init5,move2};

// Elevation: 0 to 45 deg up (l = 2999..3499), 10 counts = 0.9 deg per tick.
// Fine steps are needed so the blip can be put exactly on a line.
int servo_tick(int state) {
  switch (state) {
    case init5:
      state = move2;
    break;
    default:
    break;
  }
  switch (state)
  {
    case init5:break;
    case move2:
      if (jox_state == 1){
        l -= 10;
        if (l < 2999) {
          l = 2999;
        }
      }
      else if (jox_state == 2) {
        l += 10;
        if (l > 3499) {
          l = 3499;
        }
      }
      OCR1A = l;
      servo_angle = ((double)(l - 2999) * 90.0) / 1000.0;
      break;

    default:
    break;
  }

  return state;
}
char* msg1 = (char*)"Servo Active";
char* msg2 = (char*)"Stepper Active";

int fire_tick(int state) {
  if (!playing) {
    return state;
  }
  switch (state) {
    case init8:
      state = wait8;
      break;
    case wait8:
      if (fireFlag) {
        state = check;
      }
      break;
    case check:
      hit = false;
      ticker = 0;
      state = reload_st;
      break;
    case reload_st:
      if (ticker > reload) {
        fireFlag = false;
        show_msg("      ", SC_BG);
        state = wait8;
      }
      break;
    default:
      state = init8;
      break;
  }
  switch (state) {
    case check: {
      double x = shot_distance(servo_angle);
      int dx = blipX - SC_CX;
      if (dx < 0) {
        dx = -dx;
      }
      if (blipActive && fabs(x - distance) <= HIT_TOL_CM && dx <= HIT_TOL_PX) {
        hit = true;
        blipActive = false;
        if (enemies > 0){
          enemies--;
          score++;
        }
        if (enemies == 0) {
          enemies= enemies_copy*2;
          enemies_copy = enemies_copy*2;
        }
        scope_set_enemies(enemies);
        show_msg("HIT!  ", LCD_GREEN);
      } else {
        hit = false;
        show_msg("MISS  ", LCD_RED);
        user_health=user_health-20;
      }
      break;
    }
    case reload_st:
      ticker++;
      if (ticker == 10) {
        show_msg("RELOAD", LCD_YELLOW);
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
        stepPos++;
    } else if (joy_state ==2) {
        if (k>0) {
          k--;
        } else {
          k=7;
        }

        PORTC = (PORTC & 0xC3) | (stages[k] << 2);
        stepPos--;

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
    DDRB  = 0b00101110;
    PORTB = 0b00000101;

    DDRC  = 0b00111100;
    PORTC = 0b00000000;

    DDRD  = 0b01111100;
    PORTD = 0b00000100;


    ADC_init();   // initializes ADC
    //TODO: Initialize the sonar timer/pwm(timer0)
    init_sonar();



    //TODO: Initialize the servo timer/pwm(timer1)
    TCCR1A |= (1 << WGM11) | (1 << COM1A1); //COM1A1 sets it to channel A
    TCCR1B |= (1 << WGM12) | (1 << WGM13) | (1 << CS11); //CS11 sets the prescaler to be 8
    //WGM11, WGM12, WGM13 set timer to fast pwm mode

    ICR1 = 39999; //20ms pwm period

    OCR1A = 2999;

    unsigned char j =0;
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
    tasks[j].state = init5;
    tasks[j].period = Task_5;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &servo_tick;
    ++j;
    tasks[j].state = init6;
    tasks[j].period = Task_6;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &jobstick_tick;
    ++j;
    tasks[j].state = init7;
    tasks[j].period = Task_7;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &sensor_measure;
    ++j;
    tasks[j].state = init8;
    tasks[j].period = Task_8;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &fire_tick;
    ++j;
    tasks[j].state = init9;
    tasks[j].period = Task_9;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &display_move;
    ++j;
    tasks[j].state = init10;
    tasks[j].period = Task_10;
    tasks[j].elapsedTime = tasks[j].period;
    tasks[j].TickFct = &game_tick;
    ++j;
    serial_init(9600);
    serial_println(1);
    ST7735_init();
    serial_println(2);
    LCD_TestPattern();          
    _delay_ms(2000);
    serial_println(3);
    TimerSet(GCD_PERIOD);
    TimerOn();

    while (1) {

    }

    return 0;
}
