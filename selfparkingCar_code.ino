#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// DRV8833 Motor Driver
#define IN1 5
#define IN2 6
#define IN3 10
#define IN4 9
//---------------------------------------------------
// Ultrasonic Sensors 
//---------------------------------------------------
#define TRIG_FRONT_LEFT  A0   
#define ECHO_FRONT_LEFT  A1
#define TRIG_REAR_LEFT   A2   
#define ECHO_REAR_LEFT   A3
#define TRIG_BACK        4    
#define ECHO_BACK        11
#define TRIG_FRONT       12
#define ECHO_FRONT       13
// -----------------------------------------------------------
// IR Sensors 
// -----------------------------------------------------------
#define IR_REAR   3    
#define IR_FRONT  2    
// -----------------------------------------
// Button & Magntic Door
// -----------------------------------------
#define BTN_START   7 
#define DOOR_SENSOR 8  
// --------------------------
// car geometry
// --------------------------
#define CAR_LENGTH  27   
#define CAR_WIDTH   17   
#define SAFE_GAP    10   
// -----------------------
// MOTOR SPEED (RPM 0-255)
//------------------------

#define NORMAL_SPEED  160
#define SCAN_SPEED     90   
#define TURN_SPEED    160
// -----------------------
//Timing (ms)
//------------------------
#define DEG_45_MS        800
#define DEG_90_MS        770
#define REVERSE_NUDGE_MS 550

#define SCAN_TIMEOUT_MS  15000UL   
#define SLOT_TIMEOUT_MS   8000UL   

// ------------------------------

#define PARALLEL_MIN_LENGTH  (CAR_LENGTH + 10)   
#define PARALLEL_MIN_DEPTH   CAR_WIDTH            
#define VERTICAL_MIN_DEPTH   (CAR_LENGTH + 5)     
#define VERTICAL_MIN_LENGTH  CAR_WIDTH            


#define WALL_THRESHOLD  (CAR_WIDTH + 5)  
//------------------------------------------
// Function Prototype 
//-------------------------------------------

long getDistance(int trigPin, int echoPin);
void lcdPrint(const char* line1, const char* line2 = "");

void moveForward(int speed = NORMAL_SPEED);
void moveBackward(int speed = NORMAL_SPEED);
void stopCar();
void turnLeft(int speed = TURN_SPEED);
void turnRight(int speed = TURN_SPEED);
void turnLeft45();
void turnRight45();
void turnLeft90();
void turnRight90();

bool frontObstacle();
bool rearObstacle();
//--------------------------------------------------------------------------------------------------
struct SlotInfo {
  long length;   
  long depth;    
  bool valid;    
};

SlotInfo scanSlot();
void parallelPark();
void verticalPark();   


enum State {
  WAIT_DOOR,
  WAIT_BUTTON,
  SCANNING,
  PARALLEL_PARK,
  VERTICAL_PARK,
  PARKED
};

State currentState = WAIT_DOOR;
SlotInfo slot;

LiquidCrystal_I2C lcd(0x27, 16, 2);


void setup() {
  Serial.begin(9600);

  
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopCar();


  pinMode(TRIG_FRONT_LEFT, OUTPUT); pinMode(ECHO_FRONT_LEFT, INPUT);
  pinMode(TRIG_REAR_LEFT,  OUTPUT); pinMode(ECHO_REAR_LEFT,  INPUT);


  pinMode(TRIG_BACK,  OUTPUT); pinMode(ECHO_BACK,  INPUT);
  pinMode(TRIG_FRONT, OUTPUT); pinMode(ECHO_FRONT, INPUT);


  pinMode(IR_REAR,  INPUT);
  pinMode(IR_FRONT, INPUT);


  pinMode(BTN_START,   INPUT_PULLUP);
  pinMode(DOOR_SENSOR, INPUT_PULLUP);


  lcd.init();
  lcd.backlight();
  lcdPrint("Self-Park Car", "  Initializing");
  delay(1500);
  lcdPrint("Close the door", "to begin...");
}


void loop() {
  switch (currentState) {

    case WAIT_DOOR:
      if (digitalRead(DOOR_SENSOR) == LOW) {
        lcdPrint("Door closed!", "Press START btn");
        delay(500);
        currentState = WAIT_BUTTON;
      }
      break;

    case WAIT_BUTTON:
 
      if (digitalRead(BTN_START) == LOW) {
        delay(50);                              
        if (digitalRead(BTN_START) == LOW) {   
          lcdPrint("Parking started", "Scanning slot...");
          delay(800);
          currentState = SCANNING;
        }
      }
      break;

    case SCANNING:
      slot = scanSlot();

      if (!slot.valid) {
        lcdPrint("No slot found", "Try again...");
        delay(2000);
        currentState = WAIT_BUTTON;
        break;
      }

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("L:"); lcd.print(slot.length);
      lcd.print(" D:"); lcd.print(slot.depth);

  
      if (slot.length >= PARALLEL_MIN_LENGTH && slot.depth >= PARALLEL_MIN_DEPTH) {
        lcd.setCursor(0, 1); lcd.print("-> Parallel Park");
        delay(1200);
        currentState = PARALLEL_PARK;
      }
      
      else if (slot.depth >= VERTICAL_MIN_DEPTH && slot.length >= VERTICAL_MIN_LENGTH) {
        lcd.setCursor(0, 1); lcd.print("-> Vertical Park");
        delay(1200);
        currentState = VERTICAL_PARK;
      }
      else {
        lcd.setCursor(0, 1); lcd.print("Slot too small");
        delay(1500);
        currentState = WAIT_BUTTON;
      }
      break;

    case PARALLEL_PARK:
      parallelPark();
      currentState = PARKED;
      break;

    case VERTICAL_PARK:
      verticalPark();
      currentState = PARKED;
      break;

    case PARKED:
      stopCar();
      lcdPrint("** PARKED **", "System idle.");
      delay(3000);
      lcdPrint("Press btn retry", "");
      currentState = WAIT_BUTTON;
      break;
  }
}


void moveForward(int speed) {
  analogWrite(IN1, speed); analogWrite(IN2, 0);
  analogWrite(IN3, speed); analogWrite(IN4, 0);
}

void moveBackward(int speed) {
  analogWrite(IN1, 0); analogWrite(IN2, speed);
  analogWrite(IN3, 0); analogWrite(IN4, speed);
}

void stopCar() {
  analogWrite(IN1, 0); analogWrite(IN2, 0);
  analogWrite(IN3, 0); analogWrite(IN4, 0);
}

void turnLeft(int speed) {
  analogWrite(IN1, 0);      analogWrite(IN2, 0);
  analogWrite(IN3, speed);  analogWrite(IN4, 0);
}

void turnRight(int speed) {
  analogWrite(IN1, speed);  analogWrite(IN2, 0);
  analogWrite(IN3, 0);      analogWrite(IN4, speed);
}

void turnLeft45()  { turnLeft();   delay(DEG_45_MS); stopCar(); }
void turnRight45() { turnRight();  delay(DEG_45_MS); stopCar(); }
void turnLeft90()  { turnLeft();   delay(DEG_90_MS); stopCar(); }
void turnRight90() { turnRight();  delay(DEG_90_MS); stopCar(); }


void lcdPrint(const char* line1, const char* line2) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(line1);
  lcd.setCursor(0, 1); lcd.print(line2);
}


long getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 25000UL);  
  if (duration == 0) return 400;
  return duration * 0.034 / 2;
}

bool frontObstacle() { return digitalRead(IR_FRONT) == LOW; }
bool rearObstacle()  { return digitalRead(IR_REAR)  == LOW; }


SlotInfo scanSlot() {
  SlotInfo result = {0, 0, false};

  bool inSlot           = false;
  bool wasWall          = true;    
  unsigned long slotStartTime  = 0;
  unsigned long slotEnterTime  = 0;  
  long  maxDepth        = 0;
  long  depthSum        = 0;        
  int   depthCount      = 0;

  unsigned long scanStartTime = millis();

  moveForward(SCAN_SPEED);

  while (true) {

    if (!inSlot && (millis() - scanStartTime) > SCAN_TIMEOUT_MS) {
      stopCar();
      lcdPrint("Scan timeout", "No slot found");
      return result;
    }

    if (inSlot && (millis() - slotEnterTime) > SLOT_TIMEOUT_MS) {
      stopCar();
      lcdPrint("Open slot end?", "No close wall");
      return result;
    }

    long dFront = getDistance(TRIG_FRONT_LEFT, ECHO_FRONT_LEFT);
    long dRear  = getDistance(TRIG_REAR_LEFT,  ECHO_REAR_LEFT);

    Serial.print("FL:"); Serial.print(dFront);
    Serial.print(" RL:"); Serial.println(dRear);

    bool isWall = (dFront <= WALL_THRESHOLD && dRear <= WALL_THRESHOLD);
    if (!inSlot && wasWall && !isWall) {
      inSlot        = true;
      slotStartTime = millis();
      slotEnterTime = millis();   
      maxDepth      = 0;
      depthSum      = 0;
      depthCount    = 0;
    }

    
    if (inSlot) {
     
      long validSum   = 0;
      int  validCount = 0;
      if (dFront < 400) { validSum += dFront; validCount++; }
      if (dRear  < 400) { validSum += dRear;  validCount++; }

      if (validCount > 0) {
        long avgDepth = validSum / validCount;
        if (avgDepth > maxDepth) maxDepth = avgDepth;
        depthSum  += avgDepth;
        depthCount++;
      }
    }

    
    if (inSlot && !wasWall && isWall) {
      stopCar();
      float timeSec  = (millis() - slotStartTime) / 1000.0f;
      result.length  = (long)(timeSec * 19.0f);   
      result.depth   = maxDepth;
      result.valid   = (result.length > 0 && result.depth > 0);

      Serial.print("Slot L:"); Serial.print(result.length);
      Serial.print(" D:");     Serial.println(result.depth);
      return result;
    }

    wasWall = isWall;
    delay(50);
  }
}


void parallelPark() {
  lcdPrint("Parallel Park", "Starting...");
  delay(500);


  lcdPrint("PP: Nudge back", "");
  while(true){
    long dRear  = getDistance(TRIG_REAR_LEFT,  ECHO_REAR_LEFT);
    if(dRear>= 27){
      stopCar();
      break;
    }
    moveBackward(SCAN_SPEED);
    delay(REVERSE_NUDGE_MS);

  }
  delay(200);
  lcdPrint("PP: Turn R 45", "");
  turnRight45();
  delay(200);


  lcdPrint("PP: Reversing", "into slot...");
  while (true) {
    long dBack = getDistance(TRIG_BACK, ECHO_BACK);
    lcd.setCursor(0, 1);
    lcd.print("Back:"); lcd.print(dBack); lcd.print("cm  ");

    if (rearObstacle() || dBack <= SAFE_GAP) {
      stopCar();
      break;
    }
    moveBackward(SCAN_SPEED);
    delay(50);
  }
  delay(300);


  lcdPrint("PP: Straighten", "adjusting...");
  while (true) {
    long dFront = getDistance(TRIG_FRONT_LEFT, ECHO_FRONT_LEFT);
    long dRear  = getDistance(TRIG_REAR_LEFT,  ECHO_REAR_LEFT);

    lcd.setCursor(0, 1);
    lcd.print("F:"); lcd.print(dFront);
    lcd.print(" R:"); lcd.print(dRear);

    long diff = dFront - dRear;   
    Serial.print("Straighten diff: "); Serial.println(diff);

    if (abs(diff) <= 5) {         
      stopCar();
      break;
    }
    turnLeft();
    delay(450);
    stopCar();
    delay(50);

  }
  delay(300);

 
  lcdPrint("PP: Center fwd", "");
  while (true) {
    long dFront = getDistance(TRIG_FRONT, ECHO_FRONT);
    lcd.setCursor(0, 1);
    lcd.print("Front:"); lcd.print(dFront); lcd.print("cm  ");

    if (frontObstacle() || dFront <= SAFE_GAP) {
      stopCar();
      break;
    }
    moveForward(SCAN_SPEED);
    delay(50);
  }

  lcdPrint("Parallel Park", "COMPLETE!");
  delay(1000);
}


void verticalPark() {
  lcdPrint("Vertical Park", "Starting...");
  delay(500);
  lcdPrint("PP: Nudge back", "");
  while(true){
    long dFront = getDistance(TRIG_FRONT_LEFT, ECHO_FRONT_LEFT);
    long dRear  = getDistance(TRIG_REAR_LEFT,  ECHO_REAR_LEFT);
    if(dFront >=27 || dRear >= 27){
      stopCar();
      break;
    }
    moveBackward(SCAN_SPEED);
    delay(REVERSE_NUDGE_MS);
  }

  lcdPrint("VP: Turn R 90", "");  
  turnRight90();
  delay(200);

 
  lcdPrint("VP: Entering", "slot...");
  while (true) {
    long dRear = getDistance(TRIG_BACK, ECHO_BACK);
    lcd.setCursor(0, 1);
    lcd.print("Rear:"); lcd.print(dRear); lcd.print("cm  ");

    if (rearObstacle() || dRear <= SAFE_GAP) {
      stopCar();
      break;
    }
    moveBackward(SCAN_SPEED);   
    delay(50);
  }

  lcdPrint("Vertical Park", "COMPLETE!");
  delay(1000);
}