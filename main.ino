#include <Keypad.h>
#include <Wire.h>
#include <Adafruit_VL53L1X.h>
#include <LiquidCrystal_I2C.h>

// ------------------- MOTOR PINS -------------------
#define dirPinX 2
#define stepPinX 3
#define dirPinY 4
#define stepPinY 5
#define dirPinZ 7
#define stepPinZ 6

#define limitPinX 18
#define limitPinY 19
#define limitPinZ 17

// ------------------- SENSOR -------------------
#define XSHUT_X 30
#define XSHUT_Y 31
#define XSHUT_Z 32

Adafruit_VL53L1X sensorX;
Adafruit_VL53L1X sensorY;
Adafruit_VL53L1X sensorZ;

// ------------------- LCD -------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ------------------- SETTINGS -------------------
#define stepsPerRevolution 1600
#define leadScrewPitch 2.0
int currentDelay =20;
int minDelay = 40;
int accel = 1;

// ------------------- MOTOR DIRECTION SETTINGS -------------------
bool dirXForward = HIGH;
bool dirYForward = HIGH;
bool dirZForward = HIGH;
bool dirYBackward = LOW;

// ------------------- KEYPAD -------------------
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {22,23,24,25};
byte colPins[COLS] = {26,27,28,29};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ------------------- VARIABLES -------------------
char activeAxis='X';
int activeDirPin=dirPinX;
int activeStepPin=stepPinX;

long positionX=0, positionY=0, positionZ=0;

bool moving=false;
bool direction=true;       
bool moveToTarget=false;
long stepsRemaining=0;

float sensorX_cm=0, sensorY_cm=0, sensorZ_cm=0;

// ------------------- SETUP -------------------
void setup() {
  pinMode(dirPinX,OUTPUT); pinMode(stepPinX,OUTPUT);
  pinMode(dirPinY,OUTPUT); pinMode(stepPinY,OUTPUT);
  pinMode(dirPinZ,OUTPUT); pinMode(stepPinZ,OUTPUT);

  pinMode(limitPinX,INPUT_PULLUP);
  pinMode(limitPinY,INPUT_PULLUP);
  pinMode(limitPinZ,INPUT_PULLUP);

  pinMode(XSHUT_X,OUTPUT);
  pinMode(XSHUT_Y,OUTPUT);
  pinMode(XSHUT_Z,OUTPUT);

  Wire.begin();
  Serial.begin(115200);

  lcd.init(); 
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Machine Starting");

  digitalWrite(XSHUT_X, LOW);
  digitalWrite(XSHUT_Y, LOW);
  digitalWrite(XSHUT_Z, LOW);

  homingSequence();
}

// ------------------- LOOP -------------------
void loop() {
  char key = keypad.getKey();
  if(key){
    if(key=='A'){ setAxis('X'); }
    else if(key=='B'){ setAxis('Y'); }
    else if(key=='C'){ setAxis('Z'); }
    else if(key=='1'){ moveAxis(true); }
    else if(key=='3'){ moveAxis(false); }
    else if(key=='2'){ stopAll(); }
    else if(key=='6'){ readSensor(); }
    else if(key=='0'){ homingSequence(); }
    else if(key=='9'){ goToSensor(); }
  }
  runMotor();
}

// ------------------- HOMING -------------------
void homingSequence(){
  lcd.setCursor(0,0); lcd.print("Homing...      ");
  digitalWrite(dirPinX,LOW); while(digitalRead(limitPinX)==HIGH){ stepMotorDirect(stepPinX); } positionX=0;
  digitalWrite(dirPinY,HIGH); while(digitalRead(limitPinY)==HIGH){ stepMotorDirect(stepPinY); } positionY=0;
  digitalWrite(dirPinZ,HIGH); while(digitalRead(limitPinZ)==HIGH){ stepMotorDirect(stepPinZ); } positionZ=0;
  lcd.setCursor(0,0); lcd.print("Homing Done   ");
  Serial.println("Homing complete");
}

// ------------------- AXIS -------------------
void setAxis(char axis){
  activeAxis=axis;
  if(axis=='X'){ activeDirPin=dirPinX; activeStepPin=stepPinX; }
  if(axis=='Y'){ activeDirPin=dirPinY; activeStepPin=stepPinY; }
  if(axis=='Z'){ activeDirPin=dirPinZ; activeStepPin=stepPinZ; }

  lcd.setCursor(0,0); lcd.print("Axis: "); lcd.print(axis); lcd.print("   ");
  Serial.print("Active Axis: "); Serial.println(axis);
}

// ------------------- MOVE -------------------
void moveAxis(bool forward){
  direction = forward; 

  bool dirSignal = HIGH;
  if(activeAxis=='X') dirSignal = forward ? dirXForward : !dirXForward;
  else if(activeAxis=='Y') dirSignal = forward ? dirYBackward : !dirYBackward;
  else if(activeAxis=='Z') dirSignal = forward ? dirZForward : !dirZForward;

  digitalWrite(activeDirPin, dirSignal);

  if(activeAxis=='X' && digitalRead(limitPinX)==LOW && !direction) return;
  if(activeAxis=='Y' && digitalRead(limitPinY)==LOW && !direction) return;
  if(activeAxis=='Z' && digitalRead(limitPinZ)==LOW && !direction) return;

  moving = true;
  moveToTarget = false;
  resetSpeed();

  lcd.setCursor(0,1); 
  lcd.print("Moving "); lcd.print(activeAxis); lcd.print("   ");
}

void stopAll(){ moving=false; moveToTarget=false; resetSpeed(); lcd.setCursor(0,1); lcd.print("Stopped        "); }
void resetSpeed(){ currentDelay=150; }

// ------------------- MOTOR -------------------
void runMotor(){
  if(activeAxis=='X' && digitalRead(limitPinX)==LOW && !direction){ stopAll(); return; }
  if(activeAxis=='Y' && digitalRead(limitPinY)==LOW && !direction){ stopAll(); return; }
  if(activeAxis=='Z' && digitalRead(limitPinZ)==LOW && !direction){ stopAll(); return; }

  if(moveToTarget && stepsRemaining>0){ stepMotor(); stepsRemaining--; } 
  else moveToTarget=false;

  if(moving) stepMotor();
}

void stepMotor(){
  digitalWrite(activeStepPin,HIGH); delayMicroseconds(currentDelay);
  digitalWrite(activeStepPin,LOW);  delayMicroseconds(currentDelay);

  if(currentDelay>minDelay) currentDelay-=accel;

  if(activeAxis=='X') positionX += direction ? 1 : -1;
  if(activeAxis=='Y') positionY += direction ? 1 : -1;
  if(activeAxis=='Z') positionZ += direction ? 1 : -1;
}

void stepMotorDirect(int stepPin){
  digitalWrite(stepPin,HIGH); delayMicroseconds(currentDelay);
  digitalWrite(stepPin,LOW);  delayMicroseconds(currentDelay);
}

// ------------------- HELPERS -------------------
long getPosition(){
  if(activeAxis=='X') return positionX;
  if(activeAxis=='Y') return positionY;
  return positionZ;
}

float getSensor(){
  if(activeAxis=='X') return sensorX_cm;
  if(activeAxis=='Y') return sensorY_cm;
  return sensorZ_cm;
}

// ------------------- SENSOR READ -------------------
void readSensor(){
  lcd.setCursor(0,1); lcd.print("Reading...     ");
  int mm = 0;

  if(activeAxis=='X'){ 
    digitalWrite(XSHUT_X,HIGH); delay(10);
    if(!sensorX.begin(0x30,&Wire)){ lcd.setCursor(0,1); lcd.print("X Sensor fail"); return; }
    sensorX.startRanging();
    mm = sensorX.distance();
    mm = mm - 40;
    
    if(mm>0) sensorX_cm = mm/10.0; 
    sensorX.clearInterrupt();
    digitalWrite(XSHUT_X,LOW);
  }
  else if(activeAxis=='Y'){ 
    digitalWrite(XSHUT_Y,HIGH); delay(10);
    if(!sensorY.begin(0x31,&Wire)){ lcd.setCursor(0,1); lcd.print("Y Sensor fail"); return; }
    sensorY.startRanging();
    mm = sensorY.distance();
    mm = 360-mm;
    if(mm>0) sensorY_cm = mm/10.0; 
    sensorY.clearInterrupt();
    digitalWrite(XSHUT_Y,LOW);
  }
  else if(activeAxis=='Z'){ 
    digitalWrite(XSHUT_Z,HIGH); delay(10);
    if(!sensorZ.begin(0x32,&Wire)){ lcd.setCursor(0,1); lcd.print("Z Sensor fail"); return; }
    sensorZ.startRanging();
    mm = sensorZ.distance();
    mm = mm - 122;
    if(mm>0) sensorZ_cm = mm/10.0; 
    sensorZ.clearInterrupt();
    digitalWrite(XSHUT_Z,LOW);
  }

  lcd.setCursor(0,1); lcd.print(activeAxis); lcd.print(": "); lcd.print(mm); lcd.print(" mm  ");
  Serial.print("Sensor "); Serial.print(activeAxis); Serial.print(": "); Serial.println(mm);
}

// ------------------- GOTO SENSOR -------------------
void goToSensor(){
  float cm = getSensor();
  if(cm <= 0) return;

  long current = getPosition();
  long targetSteps = (long)((cm * 10.0 / leadScrewPitch) * stepsPerRevolution);
  stepsRemaining = abs(current - targetSteps);

  direction = (current < targetSteps);

  if(activeAxis=='X') digitalWrite(activeDirPin, direction ? dirXForward : !dirXForward);
  else if(activeAxis=='Y') digitalWrite(activeDirPin, direction ? dirYBackward : !dirYForward);
  else if(activeAxis=='Z') digitalWrite(activeDirPin, direction ? dirYBackward: !dirYBackward);

  moveToTarget = true;
  moving = false;

  lcd.setCursor(0,1); lcd.print("Goto "); lcd.print(activeAxis); lcd.print("   ");
  Serial.print("Goto sensor "); Serial.print(activeAxis); Serial.print(": "); Serial.println(cm);
}
