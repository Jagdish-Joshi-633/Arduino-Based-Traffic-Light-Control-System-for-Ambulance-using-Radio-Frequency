# Arduino-Based Traffic Light Control System for Ambulance using Radio Frequency

An Arduino Mega 2560 traffic-signal controller that clears the way for emergency vehicles. An ambulance carries a 433 MHz RF transmitter; when its button is pressed near a junction, the signal on that lane turns green and every other lane turns red. When the ambulance has passed, the junction goes back to its normal cycle.

> First-year Project Based Learning (PBL) project, B.E., Sinhgad College of Engineering, Pune (academic year 2022-23). Savitribai Phule Pune University.

![Model top view](Images/model_top_view.jpg)

<!-- ADD: demo video saved as Project_Demonstration_Video.mp4, then uncomment the next line -->
<!-- **Demo video:** [Watch the demo video](/Project_Demonstration_Video.mp4) -->
<!-- ADD: Wokwi project link after you create the project, for example **Wokwi simulation:** https://wokwi.com/projects/XXXXXXXX -->

## Why this project
Delayed ambulances cost lives. The project report cites Times of India figures of about 146,133 road-accident deaths in India in 2016, with a large share linked to ambulance delay, and reports that many heart-attack patients reach hospital late because the ambulance is stuck in traffic. This system gives emergency vehicles a clear green path at signal junctions without any manual intervention.

<!-- ADD if true: Recognition, for example "Third prize, PBL project competition, SCOE Pune (Apr 2023)" -->

## Features
- Four-way junction with four signals (red, yellow, green) driven by an Arduino Mega 2560
- Wireless request from the ambulance over 433 MHz RF (HT12E encoder in the transmitter, HT12D decoder in the receiver)
- One transmitter button per lane: the requested lane goes green, the other three go red
- Green is held a few seconds after the signal stops, then the normal signal cycle resumes
- If two ambulances request different lanes at once, the one that asked first is served first
- Short RF noise bursts (under 50 ms) are ignored
- Low cost: about ₹2450 for the whole model

## How it works
1. The ambulance transmitter (HT12E + 433 MHz module, powered by a 9 V battery) sends a code when the lane button is pressed.
2. The receiver at the junction (433 MHz module + HT12D) decodes it and drives its data outputs D8 to D11.
3. These four outputs are read by the Arduino on pins A8 to A11, one per lane.
4. The Arduino sets that lane's signal to green and all others to red. When the request ends and the hold time passes, it returns to the normal cycle.

If no ambulance is present, the signals simply run in a loop: green, then yellow, then the next lane.

## Repository structure
```
├── firmware/
│   └── ambulance_traffic_controller/   Arduino Mega 2560 sketch
├── simulation/
│   └── wokwi/                          sketch.ino, diagram.json, libraries.txt
├── Docs/                               Project report, presentation and poster (PDF)
└── Images/                             Model photos, circuit diagrams, poster
```

## Hardware
| Component | Details |
|---|---|
| Arduino Mega 2560 | 5 V logic, 7 to 12 V input, 16 MHz, 54 digital I/O, 16 analog inputs, 256 KB flash |
| 433 MHz RF transmitter | HT12E encoder board with four push buttons (SW0 to SW3) |
| 433 MHz RF receiver | HT12D decoder board with data outputs D8 to D11 |
| LEDs | Red, yellow and green, 4 sets (one set per signal) |
| Resistors | 320 Ω (as in the report) |
| Switches | 2 power switches |
| Battery | 2 x 9 V |
| Jumper wires | Female-to-female and male-to-female |

### Pin mapping (Arduino Mega 2560)
| Signal | Red | Yellow | Green |
|---|---|---|---|
| Signal 1 (lane 1) | 4 | 3 | 2 |
| Signal 2 (lane 2) | 5 | 6 | 7 |
| Signal 3 (lane 3) | 13 | 12 | 11 |
| Signal 4 (lane 4) | 10 | 9 | 8 |

| RF receiver output | Arduino pin | Lane |
|---|---|---|
| D8 | A8 | 1 |
| D9 | A9 | 2 |
| D10 | A10 | 3 |
| D11 | A11 | 4 |

The report lists each signal's pins as three numbers, for example (4, 3, 2). The sketch reads them in the order red, yellow, green. If your wiring differs, change the `LIGHT_PINS` table at the top of the sketch.

### Circuit diagrams
Receiver and Arduino:

![Receiver and Arduino](Images/circuit_receiver_arduino.jpg)

Transmitter and battery:

![Transmitter](Images/circuit_transmitter.jpg)

## Setup
1. Install the Arduino IDE.
2. Open `firmware/ambulance_traffic_controller/ambulance_traffic_controller.ino`.
3. Select **Tools > Board > Arduino Mega or Mega 2560** and your port, then upload. No extra libraries are needed.
4. Open the Serial Monitor at 9600 baud to see which lane is being served.
5. Power the transmitter from its 9 V battery and press a lane button to test.

Timings (green, yellow, hold time) are constants at the top of the sketch.

## Simulation (Wokwi)
The `simulation/wokwi` folder holds the same sketch with a virtual Arduino Mega, four signals made of LEDs, and four push buttons that stand in for the RF receiver outputs. Hold a lane button to act as an ambulance request. To run it, create a new Arduino Mega project on [wokwi.com](https://wokwi.com) and paste in `sketch.ino` and `diagram.json`.

## Results
Tested as a small-scale model of a four-way junction. The transmitter and receiver worked reliably at about 10 m in the report's tests (the modules are rated for roughly 100 m in open space). For details see the report in the `Docs` folder.

## Future work
1. Replace the 433 MHz link with LoRa or multi-hop networks for longer range
2. Use GPS in emergency vehicles connected to a central server that knows the signal locations
3. Power the system from a solar battery instead of a 9 V battery
4. Try other microcontrollers to cut processing time
5. Work with the traffic authorities (RTO) to connect to real signal systems for large-scale use

## Team
Jagdish Joshi, Vaishnavi Shinde, Vikas Deshmukh, Vedant Kangune, Prathamesh Karpekar, Sushant Katkar, Tejas Kaware

Guide: N. M. Dharmadhikari, First Year Engineering Department, Sinhgad College of Engineering, Pune

## Author
**Jagdish Joshi**, B.E. Electronics & Telecommunication
[LinkedIn](https://linkedin.com/in/jagdish-joshi-4abb1a2a9) | jagdishmanishjoshi69@gmail.com
