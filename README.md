# Psychic-FCS
Firmware source code for Elven Aerospace Industries model rocketry flight computer products

## Beep code meaning
1. Short rapid beeps: Boot in progress
2. Short beep followed by long beep: Both main the apogee continuity check failed
3. Short beeps with 100ms delay between: Apogee continuity check failed, main continuity passed
4. Long beeps with 100ms delay between: Apogee continuity check passed, main continuity failed
5. Alternating high and low: Ready to fly

## Development
1. Install the following libraries
```
https://docs.arduino.cc/libraries/bmp180mi/
https://docs.arduino.cc/libraries/mpu6050_light/
https://docs.arduino.cc/libraries/tinygpsplus/
https://docs.arduino.cc/libraries/lora/
```
2. Add the following paths to your includePath
```
"~/Arduino/libraries/**",
"~/.arduino15/packages/STMicroelectronics/hardware/stm32/2.10.1/cores/arduino/**",
"~/.arduino15/packages/STMicroelectronics/hardware/stm32/2.10.1/libraries/**"
```

## Flashing firmware
### Development setup
1. Install Arduino IDE https://www.arduino.cc/
2. Install STM32duino https://github.com/stm32duino/Arduino_Core_STM32
3. Install STM32CubeProgrammer https://www.st.com/en/development-tools/stm32cubeprog.html
### Flashing procedure
1. In Arduino IDE select "STM32H5" as board, 
2. Under the tools dropdown menu set "Generic H503CBTx" as board part number, then select DFU as upload method, lastly generic serial for USB support
3. Short the BOOT0 jumper located on the back of the product, and connect the product to the PC using a USB cable
4. Click upload in Arduino IDE

## Command line reference
Text in <> should be replaced based on the context of use\
Certain commands require space characters after the command, in that case, it will be indicated using underscore _\
To access the command line interface, short PB3 to ground, then connect the flight computer to a PC using a USB cable

1. write-flash: Write data to flash, used for configuring system parameters.
```
write-flash <filename> <content>
```

2. ls: List all files on the system
```
ls__
```
3. cat: Print the contents of the file to the terminal
```
cat <filename>_
```

4. rm: Delete a file from the system
``` 
rm <filename>_
```

5. test: Run hardware self test, disabled by default
```
test__
```

6. read-config: Read the active system parameters, and print it to the terminal
```
read-config__
```

7. reboot: Reboot the system
```
reboot
```

## Configuration reference
The system comes with a default set of configuration parameter values. However they can be overwritten by writing to the config file. To restore the default parameters, just delete the config file.\
### Available parameters and default value
```
launch_t_gee = 5     // Acceleration threshold for system to enter flight state.                          Unit: gee of gravitational acceleration
launch_t_alt = 20    // Altitude threshold for system to enter flight state.                              Unit: meters above launchpad
DC_1_delay   = 50    // How long to hold the apogee channel high to deploy the apogee parachute.          Unit: ms
DC_2_delay   = 50    // How long to hold the main parachute channel high to deploy the main parachute.    Unit: ms
DC_3_delay   = 50    // How long to hold DC_3 channel high when triggered (NOT USED IN DEFAULT FIRMWARE). Unit: ms
DC_4_delay   = 50    // How long to hold DC_4 channel high when triggered (NOT USED IN DEFAULT FIRMWARE). Unit: ms
radioFreq    = 433E6 // Telemetry radio frequency (set to 0 to disable telemetry).                        Unit: Hz
mainChuteAlt = 300   // Altitude to deploy the main parachute:                                            Unit: meters above launchpad
apogee_delay = 100   // Delay after reaching apogee to deploy the apogee parachute:                       Unit: ms
ctest        = 0     // Set to negative to disable continuity check                                       Unit: N/A
``` 
### Setting configurations
To modify a parameter, use the write-flash command.\
The general format of the command is as follows
```
write-flash config <parameter>=<value>
```
E.g. to change the launch_t_alt parameter to 30 type
```
write-flash config launch_t_alt=30
```
To enable ham radio mode, use
```
write-flash ham <Your callsign>
```