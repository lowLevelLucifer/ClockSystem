//headerfile to use the queues and queue functions. 
#include<cppQueue.h>

//a timer to start the for our ESP32
hw_timer_t *timer =NULL; 

//a variable to check if time is ticking on each sec
volatile bool tick = false; 

//variables to update time in seconds, minutes & hours
volatile int sec = 0;
volatile int mins = 0;
volatile int hrs = 0;

//variable to keep track of our last event occurance
unsigned long lastEventTime = 0;

//a incomingbyte variable to input the user events
volatile char incomingByte;

//defining a stucture to store the incoming events in queue
struct queueEvents{
  char upcommingEvent; 
};

//defining the type of states our clock is going to have
enum SystemState{
  CLOCK_MODE,
  PAUSE_MODE
};

//when the system is on this will be the default state
volatile SystemState currentState = CLOCK_MODE;

//a function to update the time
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

//a timer function to store the ISR in the instruction RAM to be used when the interrupts are triggered
void IRAM_ATTR onTimer(){
  tick = true;
}

//creating an instance of queue of size of the structure and has a space of 10 and is using FIFO method
cppQueue myEventQueue(sizeof(queueEvents),10,FIFO);

//a function to handle the events by also understanding which event should be executed for the type of event which is occuring 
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

// a function used to run the event this holds the behaviour of the event(what the event should perfrom when it is in this particular state)
void runEvent(){
  switch(currentState){
    case CLOCK_MODE:
      Serial.printf("%02d:%02d:%02d\n",hrs,mins,sec);
    break;
    case PAUSE_MODE:
      Serial.println("In PauseMode..");
    break;
  }
}

// a setup function consisting of baud rate,to begin the timer function, and to tell the interrupt to tell which function to trigger, an alarm to set the frequency
void setup(){
  Serial.begin(115200);
  timer = timerBegin(1000000);
  timerAttachInterrupt(timer,&onTimer);
  timerAlarm(timer,1000000,true,0);
  Serial.println("clock is starting..");
  delay(1000);
}

//loop function to take the event input from the user place them in the queue/even to decide if the queue older events should be dropped or not.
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
  //execute all the functions when 1 second is passed.
  if(tick){
    tick = false; 
    updateTime();
    handleEvent();
    runEvent();
  }
}
