# Project-third-eye-
wearable assistive tech for the visually impaired

A.  System Overview
System Concept: Scene Understanding for the Visually Impaired
This project is a Cognitive Assistive Device designed for the visually impaired to provide semantic environmental awareness. Unlike traditional ultrasonic canes that only detect the presence of an obstacle, this system performs Scene Understanding.
It uses Deep Learning to identify the "what" and "where" of objects and communicates this via a dual-mode feedback system (Spatial Audio and Variable Haptics).
B. System Architecture & Design
The hardware is designed to be lightweight and chest-mounted. It utilizes a Hybrid Sensing Approach combining active acoustics and passive optics.

1.	Processing Unit: ESP32-CAM (AI-Thinker)
○	Role: Acts as the primary Data Acquisition (DAQ) node. It captures image data using the 640OV2 2MP sensor and manages the local feedback peripherals.
○	Communication: Utilizes the onboard Wi-Fi chip to stream high-frequency MJPEG data to a local edge-server (laptop) for AI inference through TCP packets.
2.	Primary Sensors:
○	Optical Sensor (OV2640): Captures visual data. Optimized at QVGA (320x240) resolution to balance the signal-to-noise ratio and transmission latency.
○	Ultrasonic Sensor (HC-SR04): Provides a 40kHz acoustic pulse to measure physical distance. This serves as a "fail-safe" for the AI; if the model fails to detect an object due to poor lighting, the ultrasonic sensor provides a hardware-level override.
3.	Feedback Peripherals:
○	ERM Vibration Motor: Driven by a BC547 NPN Transistor in a PWM configuration. It provides "Haptic Gradients", i.e the vibration intensity increases linearly as the user approaches an obstacle.
○	Status Indicators: GPIO 33 (Red LED) for WiFi handshake confirmation and GPIO 4 (Flash LED) for visual warning alerts to bystanders.
System Design: The Hardware-Software Bridge
1.	ArchitectureFlow:
The system follows a Closed-Loop Feedback Design:
○	Perception: ESP32 captures frames and distance.
○	Cognition: YOLOv8 analyzes the frame for 80 distinct classes.
○	Action: Python generates a spatial audio string (e.g., "Chair, low on your left") while the ESP32 adjusts motor PWM.
2.	Tools and Technologies Used:
○	AI Framework: Ultralytics YOLOv8 (Nano version).
○	Interfacing: OpenCV for frame manipulation and requests for MJPEG stream parsing.
○	Firmware: C++ (Arduino Core 3.0) with non-blocking timing logic.
