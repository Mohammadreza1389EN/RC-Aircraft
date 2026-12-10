\# RC Aircraft Project



An experimental Radio-Controlled (RC) aircraft project focused on aircraft design, construction, embedded systems, wireless communication, and telemetry.



\## Overview



This project involves the design and construction of a fixed-wing RC aircraft. The aircraft combines a wooden airframe with an STM32-based control system and a LoRa wireless communication system.



The main goal is to develop an aircraft with reliable radio communication, responsive control surfaces, and real-time telemetry.



\## Aircraft Structure



The aircraft features a wooden wing structure consisting of 10 individual wooden airfoil sections connected together using balsa wood reinforcement rods to improve structural strength.



The wing incorporates a polyhedral design, with upward-angled outer wing sections.



\## Electronic Systems



\### 1. Radio Communication



The communication system uses two LoRa-02 modules operating at 433 MHz.



\- Frequency: 433 MHz

\- Maximum transmission power: 100 mW (20 dBm)

\- Theoretical communication range: Up to 6 km under ideal conditions

\- Communication interface: SPI



\### 2. Data Encryption



AES-128 encryption is used to encrypt control packets before wireless transmission. The receiver uses the same encryption key to decrypt the received data.



\### 3. Transmitter



The ground-based radio controller features two joysticks that provide control inputs, including:



\- Throttle

\- Roll

\- Pitch

\- Yaw



An STM32 microcontroller reads and filters the input signals, encrypts the control data using AES-128, and sends the encrypted packets to the LoRa module through SPI.



\### 4. Receiver and Processing System



The onboard STM32 microcontroller receives wireless packets through the LoRa module, decrypts the data, and processes the control commands.



The processed values are then used to control the aircraft's servos and other control systems.



\### 5. Telemetry System



The aircraft includes a bidirectional telemetry system that sends information back to the ground controller.



The transmitted telemetry data includes:



\- Received Signal Strength Indicator (RSSI)

\- Signal-to-Noise Ratio (SNR)

\- Battery voltage

\- Control system status and error information



Telemetry information is displayed on the radio controller's screen.



\## Current Challenges



Due to the aircraft's long tail and center-of-gravity imbalance, approximately 400 grams of lead ballast had to be installed in the nose. The battery was also moved as far forward as possible to improve balance.



During the first flight attempt, motor alignment caused the aircraft to deviate from a straight path, preventing a successful takeoff.



\## Future Improvements



Planned improvements include:



\- Introducing a dual-motor configuration with independently controlled motors.

\- Improving yaw control.

\- Refining the aircraft's balance and propulsion system.

\- Further testing and improving the telemetry and communication systems.



This project is still under development, and this repository will be updated as new improvements and test results become available.



\## Repository Contents



\- `Source-Code/` – Main project source code.

\- `Test-Code/` – Experimental and testing code.

\- `Aircraft-Blueprints/` – Aircraft drawings, dimensions, and design plans.

\- `Images/` – Aircraft photos and construction details.



\## Project Status



\*\*Experimental / Under Development\*\*



The aircraft has reached its initial construction and testing stage. Further development and testing are required before successful flight operation.



\---



\*\*Project:\*\* RC Aircraft Development  

\*\*Focus:\*\* Aerospace Engineering, Embedded Systems, Wireless Communication, and Aircraft Design

More Information

For more information about this project and my other works, visit my personal website:

🌐 Website: https://asadidev.ir/rc-aircraft.html
