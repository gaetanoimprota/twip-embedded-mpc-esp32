# Two-Wheeled Inverted Pendulum (TWIP) — Custom-Built Prototype with Embedded Implicit MPC on ESP32

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=flat-square&logo=espressif)
![Control](https://img.shields.io/badge/Control-Implicit_MPC_@_100Hz-success?style=flat-square)
![Codegen](https://img.shields.io/badge/Codegen-MATLAB_Coder_(C%2FC%2B%2B)-orange?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-lightgrey?style=flat-square)

**From raw off-the-shelf components to real-time optimal control:** this repository documents the end-to-end design, physical assembly, modeling, and deployment of a **100 Hz Implicit Model Predictive Controller (MPC)** running on an **ESP32** microcontroller via standalone C code generated with **MATLAB Coder**.

The entire mechatronic platform was **built completely from scratch**—from individual motors, sensors, power distribution, and chassis assembly up to dual-core firmware and online quadratic programming (QP) optimization.

https://github.com/user-attachments/assets/70e977c9-1e11-44e4-b226-4d1d59247898

## Achieved Results (MPC vs. Validated LQR Baseline)

To evaluate real-world performance beyond simulation, the Implicit MPC was benchmarked on the exact same physical robot against a previously tuned and validated **200 Hz state-feedback LQR** controller. While the cost function follows a quadratic LQR-like structure over a finite prediction horizon, the 100 Hz Implicit MPC improves transient safety and operating envelope over the 200 Hz unconstrained LQR baseline thanks to explicit constraint handling via real-time QP solving:

- **Extended Safe Operating Envelope:** Handles brisk forward/reverse commands and pushes closer to the physical speed limits of the 170 RPM gearmotors without abrupt saturation wind-up or loss of balance.
- **Constraint-Aware Tip-Over Prevention:** Enforces hard actuator bounds (±12 V) alongside a soft pitch constraint (±14°, `ECR = 1`), preserving QP feasibility under strong disturbances and aggressive braking where an unconstrained LQR relies solely on linear feedback gains.
- **Deterministic Embedded Loop (100 Hz):** Executes on ESP32 Core 1 in 32-bit `float` with zero dynamic memory allocation and a capped solver budget (`MaxIter = 40`), trading lower loop rate (100 Hz vs. 200 Hz) for constraint awareness.

| Metric | LQR Baseline (`200 Hz`) | Implicit MPC (`100 Hz`) |
| :--- | :--- | :--- |
| **Control Law** | Static state feedback ($u = -Kx$) | Online QP optimization (`H_p = 60, H_c = 6`) |
| **Actuator Saturation** | Post-hoc clamping ($\pm 12\text{ V}$) | Handled natively inside the QP |
| **Pitch Protection** | None (relies purely on gain tuning) | Soft constraint ($\pm 14^\circ$, `ECR = 1`) |
| **High-Speed Acceleration & Braking** | Prone to overshoot and pitch oscillation | Smooth deceleration with active pitch limiting |
| **Disturbance Rejection** | Sensitive to saturation windup | Fast, damped recovery within physical bounds |

## Built From Scratch: Hardware & Bill of Materials

Every subsystem—mechanical structure, motor mounting, wiring, power routing, and sensor alignment—was assembled from individual off-the-shelf components rather than a commercial robot kit.

| Component | Specification | Role in System |
| :--- | :--- | :--- |
| **Microcontroller** | ESP32 (Dual-Core, 240 MHz) | Real-time MPC solver (Core 1) + Wi-Fi WebApp (Core 0) |
| **IMU Sensor** | MPU-6050 (I2C @ 400 kHz) | Pitch ($\theta$) & angular rate ($\dot{\theta}$) via complementary filter |
| **Actuators** | 2× JGA25-370 12V DC Motors (170 RPM, 34:1) | Differential drive with quadrature Hall encoders (374 PPR) |
| **Motor Driver** | L298N Dual H-Bridge | 8-bit PWM actuation with deadband compensation (`MIN_PWM = 48`) |
| **Wheels** | 6.5 cm diameter ($R = 0.0325\text{ m}$) | Odometry resolution: ~0.55 mm/tick |
| **Power Supply** | 3× 18650 (3.7 V) Batteries in Series (~11.1 V nominal) | Motor power rail & logic supply via L298N 5 V regulator |

<p align="center">
  <img src="media/TWIP hardware.jpg" alt="Custom from-scratch TWIP prototype with ESP32, MPU-6050 IMU, L298N motor driver, 3x 18650 batteries, and JGA25-370 DC motors" width="75%">
</p>

### Wiring & ESP32 Pinout

| Peripheral | Pins (`Signal → ESP32 GPIO`) | Notes |
| :--- | :--- | :--- |
| **Left Motor (L298N)** | `ENA → 25`, `IN1 → 26`, `IN2 → 27` | LEDC Ch 0 (`1 kHz`, 8-bit) |
| **Right Motor (L298N)** | `ENB → 4`, `IN3 → 32`, `IN4 → 33` | LEDC Ch 1 (`1 kHz`, 8-bit) |
| **Encoders (SX / DX)** | `SX: A=16, B=17` \| `DX: A=18, B=19` | `INPUT_PULLUP`, `RISING` ISR on `Ch A` |
| **IMU (MPU-6050)** | `SDA → 21`, `SCL → 22` | Hardware I2C @ `400 kHz` |

* **Power & Grounding:** 3× 18650 (3.7 V) batteries in series feed the L298N power rail directly; the ESP32 and sensors are powered from the **L298N onboard 5 V regulator** (3.3 V logic rail from ESP32), sharing a **common ground (GND)**.

## System & Dual-Core Software Architecture

To guarantee strict real-time determinism while providing wireless teleoperation and live telemetry, the firmware splits workloads across both ESP32 cores using FreeRTOS tasks:

```mermaid
flowchart LR
    subgraph Core0 ["ESP32 Core 0 (Priority 1 — Comms)"]
        WP["Wi-Fi AP & WebServer<br/>Dual-Lever Joypad + Live Telemetry"]
    end

    subgraph Core1 ["ESP32 Core 1 (Priority 2 — 100 Hz Deterministic)"]
        SENS["MPU-6050 (400 kHz I2C)<br/>+ Encoder Interrupts"]
        EST["Complementary Filter<br/>& Velocity Filter"]
        REF["Reference Generator<br/>+ Position Anti-Windup"]
        MPC["Implicit MPC Solver<br/>(MATLAB Coder C, float32)"]
        ACT["Differential Mixer<br/>+ Deadband Comp. + PWM"]

        SENS --> EST --> MPC
        REF --> MPC
        MPC --> ACT
    end

    WP -- "target_vel, target_turn<br/>pitch_trim, E-STOP" --> REF
    EST -. "Live Telemetry<br/>(Pitch, Vel, Voltage)" .-> WP
```

* **Core 1 (100 Hz Control Task):** Dedicated **16 KB stack** (preventing stack overflow from static QP matrices), paced via `vTaskDelayUntil` with overrun protection, real `dt` measurement, hardware 32-bit FPU math (`atan2f`, `float`), and exclusive ownership of motor GPIOs/PWM.
* **Core 0 (Telemetry & Teleoperation Task):** Hosts a standalone Wi-Fi Access Point (`TWIP_Robot`) and responsive multi-touch Web Joypad (independent throttle and steering levers, max speed slider, live pitch trim, and Emergency Stop).

## Engineering Challenges Solved (Sim-to-Real)

Bridging the gap from Simulink to a low-cost physical prototype exposed several real-world control challenges that were diagnosed and solved systematically:

1. **Eliminating Estimator Conflict & Disturbance Windup:** MATLAB's default MPC internal Kalman filter and output disturbance integrators double-filtered the already estimated ESP32 states, introducing phase lag and causing voltage saturation within 90 ms under gearbox backlash and deadband. Disabling them (`setEstimator(mpcobj, 'custom')`, `setoutdist`) and feeding real filtered states directly into `stateData.Plant` immediately restored crisp, stable control.
2. **Suppressing Encoder Quantization Chattering Without Losing Speed:** Low-cost 374 PPR encoders introduce quantization noise that high position/velocity gains amplify into motor chattering. Shifting damping from absolute voltage penalty (`Weights.MV`) to rate-of-change penalty (`Weights.MVRate`) eliminated jitter while allowing the controller to apply sustained 8–9 V against motor back-EMF during high-speed cruising.
3. **Safe Auto-Arming & Dual-Core Concurrency:** Implemented hysteresis arming (auto-arms only within $\pm 2.5^\circ$, disarms beyond $\pm 30^\circ$ with full MPC state reset) and removed direct motor GPIO writes from Core 0 to eliminate race conditions on remote Emergency Stop.

## Repository Structure

```text
├── matlab/        # Linear TWIP state-space model, MPC weight tuning, and MATLAB Coder scripts
├── simulink/      # Closed-loop simulation models and block diagrams
└── firmware/      # ESP32 Arduino/FreeRTOS firmware of MPC
```

## Quick Start

1. **Tune & Generate C Code (Optional):** Open the scripts in `matlab/`, adjust `Weights.OV`, `Weights.MV`, `Weights.MVRate`, or pitch constraints, and run the `codegen` section to regenerate the standalone `.c`/`.h` files.
2. **Flash the ESP32:** Open the MPC sketch inside `firmware/` with Arduino IDE (ESP32 Core 2.x), verify motor/encoder direction flags (`INVERTI_MOTORI`, `INVERTI_ENCODER_SX/DX`), and upload.
3. **Drive:** Connect to the `TWIP_Robot` Wi-Fi Access Point (`12345678`) and open `http://192.168.4.1` on your smartphone to access the dual-lever Joypad, live telemetry, and pitch trim slider.

## Development Notes

The mechanical assembly, electronics integration, physical system modeling, MPC design/tuning, Simulink validation, and experimental benchmarking were designed and executed independently. An AI coding assistant (**Gemini**) was used as a support tool for scaffolding the ESP32 dual-core FreeRTOS task structure and the HTML/JS Web Joypad interface.

## License

This project is licensed under the MIT License.
