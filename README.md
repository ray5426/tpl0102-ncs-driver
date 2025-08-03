# TPL0102 Digital Potentiometer Driver for nRF Connect SDK

This repository provides a driver for the TPL0102 digital potentiometer, implemented for the nRF Connect SDK (NCS) which is based on Zephyr Real-Time Operating System (RTOS). The TPL0102 is a dual-channel, 256-tap, I2C-controlled digital potentiometer with non-volatile memory.

## Features
- Initialize and configure the TPL0102 device
- Set and get wiper positions for both channels
- Increment and decrement wiper positions
- Save wiper settings to non-volatile memory
- Toggle volatile/non-volatile mode
- Shutdown mode support
- Logging for debugging and status monitoring

## Requirements
- nRF Connect SDK (tested with v3.0.2)
- I2C-capable hardware with TPL0102 connected
- NCS build environment set up

## Getting Started

### Prerequisites
1. Install the nRF Connect SDK and set up the development environment as described in the nRF Connect SDK Getting Started Guide.
2. Ensure your hardware has an I2C bus and the TPL0102 device is properly connected. The TPL0102's I2C address depends on the state of the A0, A1, and A2 pins:
   - A0, A1, and A2 are set via pull-up (VDD) or pull-down (GND) resistors.
   - The 7-bit I2C address is `0x50 | (A2 << 2) | (A1 << 1) | A0`. Possible addresses:
     - A2 = 0, A1 = 0, A0 = 0: 0x50
     - A2 = 0, A1 = 0, A0 = 1: 0x51
     - A2 = 0, A1 = 1, A0 = 0: 0x52
     - A2 = 0, A1 = 1, A0 = 1: 0x53
     - A2 = 1, A1 = 0, A0 = 0: 0x54
     - A2 = 1, A1 = 0, A0 = 1: 0x55
     - A2 = 1, A1 = 1, A0 = 0: 0x56
     - A2 = 1, A1 = 1, A0 = 1: 0x57
   - Verify your hardware's A0, A1, and A2 pin configuration to determine the correct I2C address.

### Device Tree Configuration
Add the following to your board's device tree overlay file (e.g., `app.overlay`):

```dts
&i2c0 {
    status = "okay";
    tpl0102@50 {
        compatible = "ti,tpl0102";
        reg = <0x50>; /* Update to match your A0/A1/A2 configuration (0x50 to 0x57) */
        label = "TPL0102";
    };
};
```

### Building and Running
1. Clone this repository:
   ```bash
   git clone https://github.com/ray5426/tpl0102-ncs-driver
   cd tpl0102-ncs-driver
   ```
2. Build the sample application:
   ```bash
   west build -b <your_board> samples/basic
   ```
3. Flash the application to your board:
   ```bash
   west flash
   ```

### Usage
The sample application in `samples/basic` demonstrates how to:
- Initialize the TPL0102
- Set wiper positions
- Increment wiper positions
- Save settings to non-volatile memory

Modify `samples/basic/src/main.c` to suit your application's needs.

## Contributing
Contributions are welcome! Please submit pull requests or open issues for bugs, feature requests, or improvements.

## License
This project is licensed under the MIT License - see the LICENSE file for details.