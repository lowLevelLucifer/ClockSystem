#include<cppQueue.h>
hw_timer_t *timer =NULL; 

volatile bool tick = false; 
volatile int sec = 0;
volatile int mins = 0;
volatile int hrs = 0;
unsigned long lastEventTime = 0;
volatile char incomingByte;

struct queueEvents{
  char upcommingEvent; 
};

enum SystemState{
  CLOCK_MODE,
  PAUSE_MODE
};

volatile SystemState currentState = CLOCK_MODE;
void updateTime(){
  sec++; 
  if(sec >=60){
    sec = 0; 
    mins++;
    if(mins >=60){
      mins = 0; 
      hrs++;
      if(hrs >=24){
        hrs = 0; 
      }
    }
  }
}

void IRAM_ATTR onTimer(){
  tick = true;
}

cppQueue myEventQueue(sizeof(queueEvents),10,FIFO);

void handleEvent(){
  if(!myEventQueue.isEmpty()){
    queueEvents receivedBytes; 
    if(myEventQueue.pop(&receivedBytes)){
      char cmd = receivedBytes.upcommingEvent;
      if(cmd == 'c' && currentState == PAUSE_MODE){
        currentState = CLOCK_MODE;
      } 
      if(cmd == 'p' && currentState == CLOCK_MODE) {
        currentState = PAUSE_MODE;
      } 
    }
  }
}

void runState(){
  switch(currentState){
    case CLOCK_MODE:
      Serial.printf("%02d:%02d:%02d\n",hrs,mins,sec);
    break;
    case PAUSE_MODE:
      Serial.println("In PauseMode..");
    break;
  }
}

void setup(){
  Serial.begin(115200);
  timer = timerBegin(1000000);
  timerAttachInterrupt(timer,&onTimer);
  timerAlarm(timer,1000000,true,0);
  Serial.println("clock is starting..");
  delay(1000);
}

void loop(){
  if(Serial.available()){
    queueEvents incomingEvents; 
    incomingEvents.upcommingEvent = Serial.read();
    if(myEventQueue.isFull()){
      queueEvents droppedEvent;
      myEventQueue.pop(&droppedEvent);
    }
    myEventQueue.push(&incomingEvents);
  }

  if(tick){
    tick = false; 
    updateTime();
    handleEvent();
    runEvent();
  }
}
