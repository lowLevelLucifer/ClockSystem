# 🕐 ClockSystem — My ESP32 Real-Time Clock with State Machine

> *A project I built to understand hardware timers, ISRs, event queues, and finite state machines on the ESP32 using Arduino.*

---

## What Is This Project?

This is a **real-time clock system** I built and programmed for the **ESP32 microcontroller** using the Arduino framework. The clock ticks every second, displays the current time (`HH:MM:SS`) over the Serial Monitor, and responds to user commands to either **pause** or **resume** the clock — all without blocking the main loop.

What makes this project interesting to me isn't just "making a clock" — it's *how* I made the clock. I learned about hardware interrupts, ISRs, volatile variables, event queues (FIFO), and state machines while building this. It was a proper systems-level exercise.

---

## What I Learned Building This

When I started this project, I just wanted to display a ticking clock on the Serial Monitor. But as I dug deeper, I ended up learning a lot more than I expected:

### 1. Hardware Timers & ISRs (Interrupt Service Routines)
One of the first things I realised is that you can't just use `delay(1000)` to make a clock — that blocks everything. Instead, I used the **ESP32's hardware timer** to trigger an interrupt every second. The function `onTimer()` is the ISR — it gets called automatically by the hardware when the timer fires. I stored it in `IRAM_ATTR` (Instruction RAM) because ISRs need to be in fast-access memory on the ESP32, otherwise the chip can crash.

```cpp
void IRAM_ATTR onTimer() {
  tick = true;
}
```

All the ISR does is set a `volatile bool tick = true`. It doesn't do any heavy work — that would be unsafe inside an ISR. The actual time update and event handling happen in the main `loop()`.

### 2. The `volatile` Keyword
I learned why `volatile` matters here. Since variables like `tick`, `sec`, `mins`, `hrs`, and `currentState` can be modified by the ISR (which runs on a different execution context), the compiler shouldn't cache them in a register. Marking them `volatile` tells the compiler: *"always read this from memory, don't assume its value."* Without this, the main loop might never see the updated value of `tick`.

### 3. Event Queue (FIFO) with `cppQueue`
Instead of directly reacting to Serial input in the middle of the loop, I built a proper **event queue** using the `cppQueue` library. Every time a byte arrives on Serial, I wrap it in a `queueEvents` struct and push it into the queue.

```cpp
cppQueue myEventQueue(sizeof(queueEvents), 10, FIFO);
```

The queue holds up to **10 events** in FIFO order (First In, First Out — the oldest event gets processed first). If the queue is full when a new event arrives, I explicitly drop the oldest event before pushing the new one. This prevents overflow and keeps the system responsive to the most recent input.

### 4. State Machine
The clock has two states defined using an `enum`:

```cpp
enum SystemState {
  CLOCK_MODE,
  PAUSE_MODE
};
```

- **`CLOCK_MODE`** — the default. The clock ticks and prints the time every second.
- **`PAUSE_MODE`** — the clock stops updating and just prints "In PauseMode.." every second.

The state transitions are handled in `handleEvent()`: if I send `'p'` over Serial and the clock is running, it pauses. If I send `'c'` and it's paused, it resumes. This is a simple but real finite state machine — and understanding this pattern made me realize how much embedded systems rely on FSMs.

### 5. Separating "Handle" from "Run"
One thing I was deliberate about was separating two responsibilities:
- `handleEvent()` — reads from the queue and **changes the state**
- `runState()` — looks at the current state and **performs the action** (print time or print pause message)

This separation keeps the logic clean. The state machine decides *what mode we're in*, and `runState()` decides *what to do in that mode*.

---

## How the Code Works — Step by Step

### Setup (`setup()`)
```cpp
void setup() {
  Serial.begin(115200);           // Open serial at 115200 baud
  timer = timerBegin(1000000);    // Initialize timer at 1MHz base frequency
  timerAttachInterrupt(timer, &onTimer);  // Attach ISR
  timerAlarm(timer, 1000000, true, 0);   // Fire every 1,000,000 ticks = 1 second, auto-reload
  Serial.println("clock is starting..");
  delay(1000);
}
```

I initialize the hardware timer with a base frequency of 1 MHz. Then I set an alarm at 1,000,000 ticks — which equals exactly **1 second**. The `true` flag means the alarm auto-reloads, so it fires indefinitely every second.

### Main Loop (`loop()`)
```cpp
void loop() {
  // 1. Check for Serial input and queue it
  if (Serial.available()) {
    queueEvents incomingEvents;
    incomingEvents.upcommingEvent = Serial.read();
    if (myEventQueue.isFull()) {
      queueEvents droppedEvent;
      myEventQueue.pop(&droppedEvent); // Drop oldest if full
    }
    myEventQueue.push(&incomingEvents);
  }

  // 2. Every second (when ISR sets tick = true), process everything
  if (tick) {
    tick = false;
    updateTime();     // Increment seconds/minutes/hours
    handleEvent();    // Process queued commands, update state
    runEvent();       // Act based on current state
  }
}
```

The loop is non-blocking. It's always checking for Serial input and queuing events. Every second, when the ISR flips `tick` to `true`, the clock updates and processes any pending events.

### Time Update (`updateTime()`)
```cpp
void updateTime() {
  sec++;
  if (sec >= 60) { sec = 0; mins++; }
  if (mins >= 60) { mins = 0; hrs++; }
  if (hrs >= 24)  { hrs = 0; }
}
```

Simple cascading counter. Seconds roll over to minutes, minutes to hours, hours reset at 24. This mirrors how an actual clock works.

---

## How to Use It

### Hardware Required
| Component | Details |
|---|---|
| Microcontroller | ESP32 (any variant) |
| Connection | USB to PC (for Serial Monitor) |

### Software Required
- [Arduino IDE](https://www.arduino.cc/en/software) or [PlatformIO](https://platformio.org/)
- ESP32 board support package installed
- [`cppQueue`](https://github.com/SMFSW/Queue) library installed

### Installing the `cppQueue` Library
In Arduino IDE:
1. Go to **Sketch → Include Library → Manage Libraries**
2. Search for `cppQueue`
3. Install it

### Uploading the Code
1. Open `systemClock.ino` in Arduino IDE
2. Select your ESP32 board under **Tools → Board**
3. Select the correct COM port
4. Click **Upload**

### Interacting with the Clock
Once uploaded, open the **Serial Monitor** at **115200 baud**:

| Command | Action |
|---|---|
| `p` | Pause the clock |
| `c` | Resume (continue) the clock |

The clock will print `HH:MM:SS` every second when running, or `In PauseMode..` every second when paused.

**Example output:**
```
clock is starting..
00:00:01
00:00:02
00:00:03
In PauseMode..
In PauseMode..
00:00:04
00:00:05
```

---

## Project File Structure

```
ClockSystem-main/
└── systemClock.ino    # The main Arduino sketch — all the logic lives here
```

---

## Key Concepts at a Glance

| Concept | Where It's Used |
|---|---|
| Hardware Timer (ESP32) | `timerBegin()`, `timerAlarm()` in `setup()` |
| ISR / Interrupt | `onTimer()` with `IRAM_ATTR` |
| `volatile` variables | `tick`, `sec`, `mins`, `hrs`, `currentState` |
| FIFO Event Queue | `cppQueue myEventQueue(...)` |
| Finite State Machine | `enum SystemState` + `handleEvent()` + `runState()` |
| Non-blocking loop | `if(tick)` pattern instead of `delay()` |

---

## Why I Built This

I built this as a learning exercise while exploring **embedded systems programming on the ESP32**. My goal wasn't just to make a clock — I wanted to understand the right *patterns* for writing firmware: how to use hardware timers correctly, why ISRs need to be short, how to safely pass data between interrupt context and main context, and how to structure a program around a state machine.

This project gave me hands-on experience with all of those things, and I'm glad I wrote every comment in the `.ino` file as I was figuring it out — it helped me think through each decision clearly.

---

## Future Ideas

- Add an **RTC module** (e.g., DS3231) so the time persists across power cycles
- Display the time on an **OLED screen** instead of Serial Monitor
- Add a **set time** command so the user can configure the starting time over Serial
- Add more states: `ALARM_MODE`, `SET_MODE`

---

## Author

Built by me as a personal learning project while exploring ESP32 embedded systems programming.

---

*Feel free to use, fork, or learn from this code. Every comment in the `.ino` file reflects what I was thinking at that exact moment when I wrote it.*
