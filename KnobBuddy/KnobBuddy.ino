/*
   Woz Supposedly (greasy conversation) put a wheel in a calculator
   but had to make it again be a calculator Dec 2018
   Arduino calculator with keypad and LCD, and quiz Tom Tobback Oct 2017
   keypad library Andrew Mascolo May 15, 2013
*/
#include <MIDIUSB.h>
#include <EEPROM.h>
#include <Keypad.h>
#include <Keyboard.h>
#include <Mouse.h>
#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>
#include <Wire.h>
U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R2);

char junk;
byte midichannel = 0;
int cc[20];
byte ccindex;
float mem[9][4];
bool theanswer;
bool skipanswer;
float last = 0;
float first = 0;
float second = 0;
float total = 0;
boolean mult = false;       // multiplication flag to avoid overflow
boolean first_decimal = false;  // does the first number have a decimal point
int first_decimal_pos = 0; // how many digits after decimal point
boolean second_decimal = false;  // does the second number have a decimal point
int second_decimal_pos = 0; // how many digits after decimal point
boolean last_decimal = false;  // does the second number have a decimal point
int last_decimal_pos = 0;
int digits_first = 0;
int digits_second = 0;
int digits_last = 0;
char customKey;
const byte ROWS = 3;
const byte COLS = 9;
char keys[ROWS][COLS] = {
  {'9', '1', '8', '7', '6', '5', '4', '3', '2'},
  {'C', 'a', 'r', 'b', 'd', 'c', '.', 'e', '0'},
  {'p', '=', 's', '/', '*', '-', '+', 'm', 'M'},
};
byte rowPins[ROWS] = {1, 4, 5}; //connect to the row pinouts of the keypad
byte colPins[COLS] = {6, 7, 8, 9, 10, 18, 19, 20, 21}; //connect to the column pinouts of the keypad

#define MIDI_CC MIDI_CC_GENERAL1

// Comment this line out to disable button debounce logic.
// See http://arduino.cc/en/Tutorial/Debounce on what debouncing is used for.
#define DEBOUNCE
// Debounce time length in milliseconds
#define DEBOUNCE_LENGTH 2

//initialize an instance of class NewKeypad
Keypad customKeypad = Keypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS);
byte outputA = 16;
byte outputB = 15;
byte pushpinF = 14;
byte mouse = 3;
byte scrl = 1;

int aState;
int aLastState;
int goC;
int bState;
int bLastState;
byte mode = 2;
bool swap;
bool mouserepeat;
bool pushskip;
bool onoff;
byte doo;

void setup() {
  /*  for (int i = 0 ; i < EEPROM.length() ; i++) {
     EEPROM.write(i, 0);
    }*/
  int keypad;
  Keyboard.begin();
  Mouse.begin();
  delay(2000);
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(0, 7);
  u8g2.print("woz");
  u8g2.setCursor(0, 14);
  u8g2.print("supposedly");
  u8g2.setFont(u8g2_font_logisoso16_tn);
  u8g2.setCursor(0, 15);
  splashmtn();

  // Serial.begin(9600);
  randomSeed(analogRead(A0));
  pinMode(0, INPUT_PULLUP);
  pinMode (outputA, INPUT_PULLUP);
  pinMode (outputB, INPUT_PULLUP);
  pinMode (pushpinF, INPUT_PULLUP);

  customKeypad.addEventListener(keypadEvent); //add an event listener for this keypad
  customKeypad.setHoldTime(1000);

}

void loop() {

  /* if(digitalRead(pushpinF) == HIGH && pushskip){
    pushskip=false;
    }*/

  //was 3000
  for (int x; x < 4000; x++) {
    mouseMode();
  }
  onoff = digitalRead(0);
  customKey = customKeypad.getKey();
  // normal calculator
  switch (customKey)
  {
    case '0' ... '9': // This keeps collecting the first value until a operator is pressed "+-*/"
      if (mode == 0) {
        int morenotes = customKey - '0' + 60 + (!onoff * 10);
        noteOn(0, morenotes, 64);   // Channel 0, middle C, normal velocity
        MidiUSB.flush();
        delay(100);
        noteOff(0, morenotes, 64);   // Channel 0, middle C, normal velocity
        MidiUSB.flush();
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x13_tr);
        u8g2.setCursor(0, 25);
        u8g2.print("note # ");
        u8g2.setFont(u8g2_font_logisoso16_tn);
        u8g2.print(morenotes);
        u8g2.setCursor(0, 15);
      } else {
        if (digits_first == 0) {
          u8g2.clearBuffer();
          u8g2.setCursor(0, 15);
        }
        if (digits_first < 6) {
          if (first_decimal) {
            first_decimal_pos++;
            float divider = pow(10, first_decimal_pos);
            first = first + (customKey - '0') / divider;
          } else {
            first = first * 10 + (customKey - '0'); // if integer (from ascii to numerical value)
          }
          u8g2.print(customKey);
          digits_first++;
          //  Serial.println(first, 6);
          last = first;
          last_decimal = first_decimal;
          digits_last = digits_first;
          last_decimal_pos = first_decimal_pos;
        } else { }
      }
      break;

    case '+':
      if (mode == 0) {
        ccindex++;
        if (ccindex > 9) {
          ccindex = 0;
        }
        cctext();
      } else {
        if (digits_first == 0) {
          first = last;
          first_decimal = last_decimal;
          digits_first = digits_last;
          first_decimal_pos = last_decimal_pos;
          u8g2.clearBuffer();
          u8g2.setCursor(0, 15);
          char buff[4];
          dtostrf(last, 1, last_decimal_pos, buff);
          u8g2.print(buff);
          u8g2.print("+");
          u8g2.sendBuffer();
          second = SecondNumber();
          u8g2.print("=");
          total = first + second;
          printTotal();
          break;
        }
        u8g2.print("+");
        u8g2.sendBuffer();
        second = SecondNumber(); // get the collected the second number
        if (!skipanswer) {
          u8g2.print("=");
          total = first + second;
          printTotal();
        }
        skipanswer = false;
      }
      break;

    case '-':
      if (mode == 0) {
        ccindex--;
        if (ccindex < 0) {
          ccindex = 9;
        }
        if (ccindex > 10) {
          ccindex = 9;
        }
        cctext();
      } else {
        if (digits_first == 0) {
          first = last;
          first_decimal = last_decimal;
          digits_first = digits_last;
          first_decimal_pos = last_decimal_pos;
          u8g2.clearBuffer();
          u8g2.setCursor(0, 15);
          char buff[4];
          dtostrf(last, 1, last_decimal_pos, buff);
          u8g2.print(buff);
          u8g2.print("-");
          u8g2.sendBuffer();
          second = SecondNumber();
          u8g2.print("=");
          total = first - second;
          printTotal();
          break;
        }
        u8g2.print("-");
        u8g2.sendBuffer();
        second = SecondNumber();
        if (!skipanswer) {
          u8g2.print("=");
          total = first - second;
          printTotal();
        }
        skipanswer = false;
      }
      break;

    case '*':
      if (digits_first == 0) {
        first = last;
        first_decimal = last_decimal;
        digits_first = digits_last;
        first_decimal_pos = last_decimal_pos;
        u8g2.clearBuffer();
        u8g2.setCursor(0, 15);
        char buff[4];
        dtostrf(last, 1, last_decimal_pos, buff);
        u8g2.print(buff);
        u8g2.print("*");
        u8g2.sendBuffer();
        second = SecondNumber();
        if (!skipanswer) {
          u8g2.print("=");
          total = first * second;
          printTotal();
        }
        skipanswer = false;
        break;
      }
      u8g2.print("*");
      u8g2.sendBuffer();
      mult = true;
      second = SecondNumber();
      if (!skipanswer) {
        u8g2.print("=");
        total = first * second;
        printTotal();
      }
      skipanswer = false;
      mult = false;
      break;

    case '/':
      if (digits_first == 0) {
        first = last;
        first_decimal = last_decimal;
        digits_first = digits_last;
        first_decimal_pos = last_decimal_pos;
        u8g2.clearBuffer();
        u8g2.setCursor(0, 15);
        char buff[4];
        dtostrf(last, 1, last_decimal_pos, buff);
        u8g2.print(buff);
        u8g2.print("/");
        u8g2.sendBuffer();
        second = SecondNumber();
        u8g2.print("=");
        second == 0 ? u8g2.print("0") : total = (float)first / (float)second;
        printTotal();
        break;
      }
      u8g2.print("/");
      u8g2.sendBuffer();
      second = SecondNumber();
      u8g2.print("=");
      second == 0 ? u8g2.print("0") : total = (float)first / (float)second;
      printTotal();
      break;

    case '.': if (digits_first == 0) {
        break;
      }
      if (first_decimal) { // already has decimal point
      } else {
        u8g2.setCursor(digits_first * 10, 15); // add decimal point
        u8g2.print(customKey); digits_first++; first_decimal = true;
      } break;
    case '=':
      resetC();
      break;

    case 's':
      //       keypadEvent(KeypadEvent customKey);
      mouseMode();
      break;

    case 'C':
      resetC();
      if (customKey == 'C')  {
        if (!swap) {
          swap = true;
        } else {
          swap = false;
        }
        mousetext();
      }
      break;
    case 'c':
      char buff[4];
      dtostrf(last, 1, last_decimal_pos, buff);
      Keyboard.print(buff);
      break;
    case 'p':
      if (mode != 2) {
        mode = 2;
      } else {
        mode = 1;
      }
      mousetext();
      delay(150);
      break;
    case 'r':
      memlook();
      memprint();
      break;
    case 'M':
      memlook();
      memadd();
      break;
    case 'm':
      memlook();
      memfirst();
      break;
  }


  u8g2.sendBuffer();

}

float SecondNumber() {
  while ( 1 ) {
    customKey = customKeypad.getKey();
    if (customKey >= '0' && customKey <= '9') {
      if (digits_second < 6) {
        if ((mult && (digits_first + digits_second) < 10) || !mult) {
          u8g2.print(customKey);
          u8g2.sendBuffer();
          if (second_decimal) {
            second_decimal_pos++;
            float divider = pow(10, second_decimal_pos);
            second = second + (customKey - '0') / divider;
          }
          else {
            second = second * 10 + (customKey - '0');  // if integer    (from ascii to numerical value)
          }
          digits_second++;
          //   Serial.println(second, 6);
          last = second;
          last_decimal = second_decimal;
          digits_last = digits_second;
          last_decimal_pos = second_decimal_pos;


        }
        else {
        }
      }
      else {
      }
    }
    if (customKey == '=') break; //return second;

    if (customKey == '.') {
      if (second_decimal) {                    // already has decimal point
      }
      else {
        u8g2.print(customKey);
        u8g2.sendBuffer();
        digits_second++;
        second_decimal = true;
      }

    }

    if (customKey == 's') {
      Mouse.click();
    }
    if (customKey == 'C') {
      resetC();
      skipanswer = true;
      if (!swap) {
        swap = true;
      } else {
        swap = false;
      }
      mousetext();
      break;
    }
    if (customKey == 'c') {
      // char buff[sizeof(last)+last_decimal_pos];
      char buff[4];
      dtostrf(last, 1, last_decimal_pos, buff);
      Keyboard.print(buff);
    }
    if (customKey == 'p') {
      resetC();
      if (mode != 2) {
        mode = 2;
      } else {
        mode = 1;
      }
      mousetext();
    }
    if (customKey == 'r') {
      memlook();
      memprint();
      theanswer = true;
      resetC();
      theanswer = false;
      skipanswer = true;
      break;
    }
    if (customKey == 'M') {
      memlook();
      memadd();
      theanswer = true;
      resetC();
      theanswer = false;
      skipanswer = true;
      break;
    }
    if (customKey == 'm') {
      memlook();
      memsecond();
    }

  }   // that while tho
  return second;
}   // end that crazy float sub

void resetC() {

  total = 0;
  digits_first = 0;
  digits_second = 0;
  first = 0,
  second = 0;  // reset values back to zero for next use
  first_decimal = false;
  first_decimal_pos = 0;
  second_decimal = false;
  second_decimal_pos = 0;
  if (!theanswer) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_logisoso16_tn);
    u8g2.setCursor(0, 15);
    last = 0;
    last_decimal_pos = 0;
    digits_last = 0;
    last_decimal = 0;
    // if (digitalRead(0)){
    splashmtn();
    //   }else{
    //  splash();
    // }
  }
}

void printTotal() {
  int decimalPlaces;
  float temp = total;
  for (decimalPlaces = 0; decimalPlaces < 7; decimalPlaces++) {
    if (temp == (long)temp) break; temp *= 10.0; // Shift left one decimal digit
  }
  //Serial.println(total, decimalPlaces);
  u8g2.setCursor(0, 33);
  u8g2.print(total, decimalPlaces);
  u8g2.sendBuffer();
  last = total;
  last_decimal_pos = decimalPlaces;
  theanswer = true;
  resetC();
  theanswer = false;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////

void mousetext() {

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(0, 15);
  if (mode == 0) {
    u8g2.print("m i d i");
    Mouse.release();
  } else if (mode == 1) {
    u8g2.print("a r r o w");
    Mouse.release();
  } else if (mode == 2) {
    u8g2.print("m o u s e");
    Keyboard.releaseAll();
  }
  else if (mode == 3) {
    u8g2.print("s c r o l l");
    Keyboard.releaseAll();
    Mouse.release();
  }

  if (!swap) {
    u8g2.print(" ");
    u8g2.print(char(94));
  } else {
    u8g2.print(" >");
  }

  u8g2.setFont(u8g2_font_6x13_tr);  // choose a suitable font at https://github.com/olikraus/u8g2/wiki/fntlistall
  u8g2.setCursor(80, 26);
  u8g2.print("m o d e");

  u8g2.sendBuffer();
  u8g2.setFont(u8g2_font_logisoso16_tn);
  u8g2.setCursor(0, 15);

  theanswer = true;
  resetC();
  theanswer = false;

}

void mouseMode() {
  mouserepeat = false;
  bool pushit;
  if (onoff) {
    pushit = digitalRead(pushpinF);
  } else {
    pushit = !digitalRead(pushpinF);
  }
  aState = digitalRead(outputA); // Reads the "current" state of the outputA
  // If the previous and the current state of the outputA are different, that means a Pulse has occured
  if (aState != aLastState) {
    // If the outputB state is different to the outputA state, that means the encoder is rotating clockwise
    if (digitalRead(outputB) != aState) {
      goC++;
      if (goC >= 2) {
        goC = 0;

        if (!pushit) {
          pushskip = true;
        }
        /// normal left rotation

        if (mode == 1) {
          if (!pushit) {
            Keyboard.press(0x85);
          }
          if (swap) {
            //left arrow
            Keyboard.press(0xD8);
          } else {
            //down arrow
            Keyboard.press(0xD9);
          }
          delay(2);
          Keyboard.releaseAll();
        }

        if (mode == 2) {
          if (!pushit) {
            mouse = 24;
          } else {
            mouse = 3;
          }
          if (swap) {
            Mouse.move(-mouse, 0, 0);
          } else {
            Mouse.move(0, mouse, 0);
          }
        }

        if (mode == 3) {
          if (!pushit) {
            scrl = 2;
          } else {
            scrl = 1;
          }
          if (swap) {
            Keyboard.press(0x81);
            Mouse.move(0, 0, -scrl);
            Keyboard.release(0x81);
          } else {
            Mouse.move(0, 0, -scrl);
          }
        }

        if (mode == 0) {
          //       if (!pushit){scrl = 2;  }else{scrl = 1;}
          doo = ccindex - !onoff * 10;
          if (pushit) {
            cc[doo] = cc[doo] - (1 + (swap * 9));
          } else {
            cc[doo] = cc[doo] - (1 + (!swap * 9));
          }
          if (cc[doo] < 0) {
            cc[doo] = 127;
          }
          controlChange(midichannel, doo + 30, cc[doo]);
          cctext();


        }

        //// end normal rotation check left

      }
    } else {
      goC--;
      if (goC <= -1) {
        goC = 1;

        /// normal right rotation

        if (mode == 1) {
          if (!pushit) {
            Keyboard.press(0x85);
          }
          if (swap) {
            //right arrow
            Keyboard.press(0xD7);
          } else {
            //up arrow
            Keyboard.press(0xDA);
          }
          delay(2);
          Keyboard.releaseAll();
        }

        if (mode == 2) {
          if (!pushit) {
            mouse = 24;
          } else {
            mouse = 3;
          }
          if (swap) {
            Mouse.move(mouse, 0, 0);
          } else {
            Mouse.move(0, -mouse, 0);
          }
        }

        if (mode == 3) {
          if (!pushit) {
            scrl = 2;
          } else {
            scrl = 1;
          }
          if (swap) {
            Keyboard.press(0x81);
            Mouse.move(0, 0, scrl);
            Keyboard.release(0x81);
          } else {
            Mouse.move(0, 0, scrl);
          }

        }

        if (mode == 0) {
          //   if (!pushit){scrl = 2;  }else{scrl = 1;}
          doo = ccindex + !onoff * 10;
          if (pushit) {
            cc[doo] = cc[doo] + 1 + (swap * 9);
          } else {
            cc[doo] = cc[doo] + 1 + (!swap * 9);
          }
          if (cc[doo] > 127) {
            cc[doo] = 0;
          }
          controlChange(midichannel, doo + 30, cc[doo]);
          cctext();

        }

      }  //// end normal rotation check right

    }

    mouserepeat = true;
    delay(4);
  }
  /*else      // check for push if no rotate pulse

      if ((!pushskip)&&(!pushit)) {
        delay(150);
    if(digitalRead(pushpinF) == LOW){
    if (!swap) {swap=true;}else{swap=false;}
    pushskip=false;
        mousetext();
          //  delay(10);
                mouserepeat = true;
    }
    }
  */
  aLastState = aState; // Updates the previous state of the outputA with the current state

  if (mouserepeat) {
    mouseMode();
  }

}

void splashmtn() {
  int y = random(16) + 16;
  int x = 0;
  int siz = random(3) + 6;
  while (x < 127) {
    x++;
    y = y + random(5) - 2;
    if (y < siz + 4) {
      y = siz + 4;
    }
    if (y > 32) {
      y = 32;
    }
    u8g2.drawPixel(x, y);
  }
  x = 0;
  u8g2.drawDisc(random(112) + 8, siz, siz, U8G2_DRAW_ALL);
  u8g2.sendBuffer();         // transfer internal memory to the display
}
/*
  void splash(){

    int x;
    int y;
    int z;

    x = random(128);
    y = random(32);
    z = random(10);
        u8g2.drawLine(x,y,x+z,y+z);
      u8g2.drawLine(x+z,y,x,y+z);

        u8g2.drawCircle(random(128),random(32),random(128), U8G2_DRAW_ALL);

        u8g2.drawFrame(random(128),random(32),random(32),random(16));

    x = random(118)+5;
    y = random(22)+5;
    z = random(5);
        u8g2.drawLine(x,y-z,x,y+z);
      u8g2.drawLine(x-z,y,x+z,y);

    x = random(100);
    y = random(32);
    for(int a=0;a<18;a=a+3){
        u8g2.drawLine(x+a+random(12),y+a,x+a,y+a+random(12));
    }

        u8g2.drawLine(random(128),random(32),random(128),random(32));

  //        u8g2.drawCircle(random(128),random(32),random(8), U8G2_DRAW_ALL);
  //        u8g2.drawDisc(random(128),random(32),random(6), U8G2_DRAW_ALL);

  u8g2.sendBuffer();         // transfer internal memory to the display

  }
*/

void memadd() {
  while ( 1 ) {
    u8g2.setFont(u8g2_font_6x13_tr);
    u8g2.setCursor(120, 10);
    u8g2.print("S");
    u8g2.setCursor(120, 17);
    u8g2.print("a");
    u8g2.setCursor(120, 24);
    u8g2.print("v");
    u8g2.setCursor(120, 31);
    u8g2.print("e");
    u8g2.sendBuffer();
    u8g2.setFont(u8g2_font_logisoso16_tn);
    u8g2.setCursor(0, 15);

    customKey = customKeypad.getKey();
    if (customKey >= '1' && customKey <= '9') {
      mem[(customKey - '0') - 1][0] = last;
      mem[(customKey - '0') - 1][1] = last_decimal_pos;
      mem[(customKey - '0') - 1][2] =  digits_last;
      mem[(customKey - '0') - 1][3] =  last_decimal;
      ewrite();
      break;
    }
    if (customKey == '=' || customKey == 'C')  {
      resetC();
      if (customKey == 'C')  {
        if (!swap) {
          swap = true;
        } else {
          swap = false;
        }
        mousetext();
      }
      break;
    }
    delay(2);
  }//
  if (customKey != '=' && customKey != 'C')  {
    theanswer = true;
    resetC();
    theanswer = false;
    memlook();
    u8g2.setFont(u8g2_font_logisoso16_tn);
    u8g2.setCursor(0, 15);
  }
}

void memlook() {
  eread();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(0, 32);
  for (int e = 0; e < 9; e++) {
    if (e == 3) {
      u8g2.setCursor(0, 21);
    }
    if (e == 6) {
      u8g2.setCursor(0, 10);
    }
    int decimalPlaces;
    float temp = mem[e][0];
    for (decimalPlaces = 0; decimalPlaces < 7; decimalPlaces++) {
      if (temp == (long)temp) break; temp *= 10.0; // Shift left one decimal digit
    }
    u8g2.print(mem[e][0], decimalPlaces);
    u8g2.print(" ");
  }
  u8g2.sendBuffer();
}

void memfirst() {
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(120, 8);
  u8g2.print("L");
  u8g2.setCursor(120, 15);
  u8g2.print("o");
  u8g2.setCursor(120, 22);
  u8g2.print("a");
  u8g2.setCursor(120, 32);
  u8g2.print("d");
  u8g2.sendBuffer();
  u8g2.setFont(u8g2_font_logisoso16_tn);
  u8g2.setCursor(0, 15);

  while ( 1 ) {
    customKey = customKeypad.getKey();
    if (customKey >= '1' && customKey <= '9') {
      last = mem[(customKey - '0') - 1][0];
      last_decimal_pos = mem[(customKey - '0') - 1][1];
      digits_last = mem[(customKey - '0') - 1][2];
      last_decimal = mem[(customKey - '0') - 1][3];
      u8g2.clearBuffer();

      int decimalPlaces;
      float temp = last;
      for (decimalPlaces = 0; decimalPlaces < 7; decimalPlaces++) {
        if (temp == (long)temp) break; temp *= 10.0; // Shift left one decimal digit
      }
      u8g2.print(last, decimalPlaces);
      u8g2.sendBuffer();
      break;
    }
    if (customKey == '=' || customKey == 'C')  {
      if (customKey == 'C')  {
        if (!swap) {
          swap = true;
        } else {
          swap = false;
        }
        mousetext();
      }
      resetC();
      break;
    }
    delay(2);
  }//
}

void memsecond() {
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(120, 8);
  u8g2.print("L");
  u8g2.setCursor(120, 15);
  u8g2.print("o");
  u8g2.setCursor(120, 22);
  u8g2.print("a");
  u8g2.setCursor(120, 32);
  u8g2.print("d");
  u8g2.sendBuffer();
  u8g2.setFont(u8g2_font_logisoso16_tn);
  u8g2.setCursor(0, 15);

  while ( 1 ) {
    customKey = customKeypad.getKey();
    if (customKey >= '1' && customKey <= '9') {
      second = mem[(customKey - '0') - 1][0];
      second_decimal_pos = mem[(customKey - '0') - 1][1];
      digits_second = mem[(customKey - '0') - 1][2];
      second_decimal = mem[(customKey - '0') - 1][3];

      break;
    }
    if (customKey == '=' || customKey == 'C')  {

      break;
    }
    delay(2);
  }//
  u8g2.clearBuffer();
  int decimalPlaces;
  float temp = second;
  for (decimalPlaces = 0; decimalPlaces < 7; decimalPlaces++) {
    if (temp == (long)temp) break; temp *= 10.0; // Shift left one decimal digit
  }

  u8g2.print(second, decimalPlaces);
  u8g2.sendBuffer();
}

void memprint() {
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(120, 9);
  u8g2.print("T");
  u8g2.setCursor(120, 14);
  u8g2.print("y");
  u8g2.setCursor(120, 23);
  u8g2.print("p");
  u8g2.setCursor(120, 32);
  u8g2.print("e");
  u8g2.sendBuffer();
  u8g2.setFont(u8g2_font_logisoso16_tn);
  u8g2.setCursor(0, 15);
  while ( 1 ) {
    customKey = customKeypad.getKey();
    if (customKey >= '1' && customKey <= '9') {
      char buff[4];
      dtostrf(mem[(customKey - '0') - 1][0], 1, mem[(customKey - '0') - 1][1], buff);
      Keyboard.print(buff);
    }
    if (customKey == '=' || customKey == 'C')  {
      resetC();
      if (customKey == 'C')  {
        if (!swap) {
          swap = true;
        } else {
          swap = false;
        }
        mousetext();
      }
      break;
    }
    delay(2);
  }//
}

void ewrite() {
  for (int r; r < 36; r++) {
    /*  if (r>EEPROM.length()){
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x13_tr);
        u8g2.setCursor(0, 15);
        u8g2.print("mem full");
            u8g2.sendBuffer();
        }*/
    if (r < 8) {
      EEPROM.put(r * 4, mem[r][0]);
    } else if (r < 18) {
      EEPROM.put(r * 4, mem[r - 9][1]);
    } else if (r < 18) {
      EEPROM.put(r * 4, mem[r - 18][2]);
    } else
    {
      EEPROM.put(r * 4, mem[r - 27][3]);
    }
  }
}

void eread() {
  for (int r; r < 36; r++) {
    if (r < 8) {
      EEPROM.get(r * 4, mem[r][0]);
    } else if (r < 18) {
      EEPROM.get(r * 4, mem[r - 9][1]);
    } else if (r < 18) {
      EEPROM.get(r * 4, mem[r - 18][2]);
    } else
    {
      EEPROM.get(r * 4, mem[r - 27][3]);
    }
  }
}

//take care of some special events
void keypadEvent(KeypadEvent customKey) {
  switch (customKeypad.getState()) {
    case PRESSED:
      switch (customKey) {
        case 's':
          if (mode == 2) {
            Mouse.click();
          } else {
            if (mode != 3) {
              mode = 3;
            } else {
              mode = 0;
            }
            mousetext();
          }
          break;
      }
      break;
    case RELEASED:
      switch (customKey) {
        case 's':
          //
          break;
      }
      break;
    case HOLD:
      switch (customKey) {
        case 's':      Mouse.click(MOUSE_RIGHT);
          break;
      }
      break;
  }
}

void cctext() {
  doo = ccindex + !onoff * 10;
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x13_tr);
  u8g2.setCursor(0, 25);
  u8g2.print("CC");
  u8g2.setFont(u8g2_font_logisoso16_tn);
  u8g2.print(doo + 30);
  u8g2.print(" : ");
  u8g2.print(cc[doo]);
  u8g2.setCursor(0, 15);
  u8g2.sendBuffer();
  MidiUSB.flush();
}

void noteOn(byte channel, byte pitch, byte velocity) {
  midiEventPacket_t noteOn = {0x09, 0x90 | channel, pitch, velocity};
  MidiUSB.sendMIDI(noteOn);
}
void noteOff(byte channel, byte pitch, byte velocity) {
  midiEventPacket_t noteOff = {0x08, 0x80 | channel, pitch, velocity};
  MidiUSB.sendMIDI(noteOff);
}
void controlChange(byte channel, byte control, byte value) {
  midiEventPacket_t event = {0x0B, 0xB0 | channel, control, value};
  MidiUSB.sendMIDI(event);
}
