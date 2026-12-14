# SmartFlow — presentation and demo cheat sheet

## 30-second project explanation

“SmartFlow is an Arduino-based traffic-light prototype. Two ultrasonic sensors measure the distance to vehicles approaching two sides of a model intersection. The Arduino checks whether a vehicle is within 20 centimetres, confirms a request for 1.5 seconds, then changes the right-of-way using red and green LEDs. A one-second all-red interval separates phases, and a 10-second timer keeps the system cycling when no request is confirmed.”

## Live demonstration sequence

1. **Introduce the model.** Point out the two monitored approaches, the sensors, Arduino Uno, 74HC04 and four LEDs.
2. **Show the Serial Monitor.** Set it to 9600 baud. Identify the two distance readings and current traffic state.
3. **Trigger Side 2.** Place a toy car within 20 cm of Sensor 2 and keep it there. Show the request confirmation message.
4. **Show the transition.** Point out both-red clearance for one second, then Side 2 green / Side 1 red.
5. **Reverse the test.** Move the car to Sensor 1 and demonstrate the opposite change.
6. **Explain the fallback.** With no confirmed opposite-side request, the 10-second timer keeps alternating the phases.

Only describe a step as a completed test after you have shown it working on the physical build.

## Key features and originality

- Vehicle detection is based on measured distance rather than only a fixed schedule.
- A persistent-detection confirmation period helps ignore brief or accidental readings.
- A defined all-red clearance interval separates the two green phases.
- The 74HC04 inverter reduces the number of Arduino output pins needed by creating the complementary red signal for each side.
- The physical city intersection, roads and model vehicles make the embedded system easy to demonstrate visually.

## Challenges and solutions to explain

- **No echo / sensor timeout:** `pulseIn()` has a 25 ms timeout. A missing echo is represented as 999 cm so it is not interpreted as a nearby vehicle.
- **Ultrasonic cross-talk:** the sketch reads sensors sequentially and inserts a short gap between measurements.
- **False triggers:** a detected request must remain valid for 1.5 seconds.
- **Signal logic:** the 74HC04 creates the inverse red-light signal. Both Arduino control pins LOW should produce both-red only when the inverter/LED wiring matches the documented circuit.
- **Pin-map mismatch:** the latest circuit image shows Sensor 2 TRIG on D7, while the earlier pasted code said D5. The final sketch uses D7; make sure the actual wire matches.

## Likely instructor questions

**Q: What does the HC-SR04 measure?**  
A: It sends an ultrasonic trigger pulse and measures the time taken for the echo to return. The code converts round-trip time into distance in centimetres.

**Q: Why use 20 cm as the threshold?**  
A: It is the selected detection zone for this small physical model. It can be adjusted after observing the sensor placement and false-trigger behaviour.

**Q: Why wait 1.5 seconds before switching?**  
A: To make sure the request persists and is not caused by a brief measurement fluctuation.

**Q: What happens if both sensors detect a vehicle?**  
A: The current logic does not select either side from that reading. It lets the normal 10-second phase timer continue. A future version could add a tie-breaking or demand-scoring rule.

**Q: Why include the 74HC04?**  
A: Each inverter gate creates the opposite logic state, allowing the red LED to operate as the complement of its side's green signal. It must be wired and current-limited correctly.

**Q: How is the system tested or monitored?**  
A: The Serial Monitor displays the sensor distances and active signal state at 9600 baud. The live demo should show a car inside the detection zone, the confirmation, clearance and new phase.

**Q: What are the main limitations?**  
A: The current build monitors two approaches, does not include yellow lights, and uses a simple threshold-based decision. It is a classroom model, not a certified traffic-control system.

**Q: What would you improve next?**  
A: Add sensors to the remaining approaches, add yellow signals, record repeated distance/response-time results, improve wiring and mount sensors more securely, and collect waiting-time data to compare with a fixed timer.

**Q: What is the environmental consideration?**  
A: The model reuses cardboard, paper, buildings and toy vehicles. Electronic modules can be reused for future projects; damaged electronics should go to an approved e-waste collection point rather than household garbage. The prototype has not measured real-world fuel or emissions savings.
