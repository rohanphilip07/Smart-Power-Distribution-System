# System Architecture

## Distributed Power Monitoring System

```mermaid
flowchart TD
    B1[Manual Control Button] --> M
    B2[Simulated Fault Button] --> M
    V[DC Voltage Input] --> M

    M[Main ESP32 Controller]

    M --> Z1[Zone 1 - Red LED]
    M --> Z2[Zone 2 - Yellow LED]
    M --> P[System Power Indicator]
    M --> O[OLED Monitoring Dashboard]

    R[Remote ESP32 Controller]
    R -->|ESP-NOW Status Telemetry| M
    M -.->|Planned Remote Commands| R

    R --> Z3[Zone 3 Load LED]
    R --> T[Transmission Indicator]
    R --> E[Error Indicator]
```

## System Operation

### Zone 1
Manual load switching using a tactile push button.

### Zone 2
Simulated fault detection and latched load isolation.

### Zone 3
Wireless remote load status monitoring using ESP-NOW.

### Monitoring Dashboard
Displays zone status, estimated DC voltage,
communication loss and simulated fault conditions.

## Communication Architecture

- Wireless protocol: ESP-NOW
- Local display protocol: I2C
- Remote telemetry interval: 1 second
- Communication timeout: 3.5 seconds

## Development Status

Remote shutdown and restoration commands are
currently under development.

The dashed connection represents planned
functionality rather than validated operation.
