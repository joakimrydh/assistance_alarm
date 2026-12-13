# assistance_alarm

Small 2way "come help with the baby"-button with LED indicator.

Useful when all hands are stuck under a sleeping baby and the phone is too far away to
send a message.

The sending unit has one button and one normal LED. and the receiving unit has one
button, one normal LED and a neopixel ring with 16 LEDs, setup to imitate a rotating
beacon light when illuminated.

## How does it work?

Both unit connects to an MQTT server and subscribes to `/home/assistance/alarm`.
The alarm level is sent as a simple integer, 0-2 and both units react when the level
changes.

The alarm levels and the their actions are described in the table below:

| Alarm level | Trigger | Sending unit action | Receiving unit action |
|-|-|-|-|
|0|Press sending button 3 times /<br>Press receiving button any number of times|LED turns off|LED turn off<br>LED ring blinks green twice|
|1|Press sending button 1 time|LED blinks|LED blinks<br>LED ring "rotates" with red light|
|2|Press sending button 2 times|LED blinks|LED blinks<br>LED ring "rotates" with yellow light|

## How to use it

When the person with the sending unit needs help, press once or twice on the button
depending on how quick the help is needed. (Press 3 times to cancel the alarm.)

The sending unit LED begins blinking, and the receiving unit LEDs begin their pattern.
The person with the receiving unit can "answer" the alarm by pressing their button to
let the sender know that they are on their way.

## Parts needed

* Two ESP8266 boards (Lolin/Wemos D1 Minis are nice, but any with enough pins would work)
* Two buttons
* Two LEDs
* Neopixel strip with 16 LEDs

Power using any old phone charger or 5V supply.

## Circuits

Sending unit
```
                  ┌───────────────────────┐
                  │        ESP8266        │
                  │ -O RST      1 / TX O- │
                  │ -O A0       3 / RX O- │
                  │ -O D0 / 16  5 / D1 O- │
┌─────────────────│ -O D5 / 14  4 / D2 O- │
│    ┌────────────│ -O D6 / 12  0 / D3 O- │                Neopixels x 16
│    │     ┌──────│ -O D7 / 13  2 / D4 O- │         ┌───────┐         ┌───────┐
│    │     │    ┌─│ -O D8 / 15     GND O- │─────────│o┌───┐o│── ... ──│o┌───┐o│
│    │    ┌─┐   │ │ -O 3.3V         5V O- │─┐   ┌───│o│ O │o│── ... ──│o│ O │o│
│   \  330│ │   │ │                       │ └───────│o└───┘o│── ... ──│o└───┘o│
│ SW \    └─┘   │ └───────────────────────┘     │   └───────┘         └───────┘
│    │     │    │                               │
│    │ LED V=>  └───────────────────────────────┘
│    │     ┬
│    │     │
└────┴─────┤
           │
          GND
```

Receiving unit
```
                  ┌───────────────────────┐
                  │        ESP8266        │
                  │ -O RST      1 / TX O- │
                  │ -O A0       3 / RX O- │
                  │ -O D0 / 16  5 / D1 O- │
                  │ -O D5 / 14  4 / D2 O- │
     ┌────────────│ -O D6 / 12  0 / D3 O- │
     │     ┌──────│ -O D7 / 13  2 / D4 O- │
     │     │      │ -O D8 / 15     GND O- │
     │    ┌─┐     │ -O 3.3V         5V O- │
    \  330│ │     │                       │
  SW \    └─┘     └───────────────────────┘
     │     │
     │ LED V=>
     │     ┬
     │     │
     └─────┤
           │
          GND
```
