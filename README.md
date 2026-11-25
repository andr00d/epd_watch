# EPD watch

<img alt="epaper watch example" src="watch.webp"> 

A low power epaper smartwatch running on an NRF52832.  
It has the basic functionalities like telling time, a stopwatch, and an alarm. But also has some fun features like snake.

## Hardware
The kicad files for both the charger and the watch are in the hardware folder. The components in the watch already include LCSC values to order from JLCPCB, but its good to check and make sure every component is still available. Several components will also need to be rotated or moved a bit to ensure correct placement. 

Several extra components are needed, for the display, the GDEW0154M09 is used. The cutout in the PCB is the perfect size for a 202040/202030 battery if you want the biggest batttery possible, but a smaller battery makes soldering easier.

The charger board is a simple PCB to easily connect 4 pogo pins to a pi pico which is flashed with [debugprobe](github.com/raspberrypi/debugprobe). Pogo pins of about 6mm should work best. 

In the 3D_models folder are all the stl files needed to print the cases for both the charger and the watch. To attach the buttons, stick a small bit of tape to the inside of the case and attach the buttons to that, use a bit of glue for a stronger connection. The case for the watch should be able to be made watertight if filled with silicon, but this has not been tested yet. 

## Setting up workspace
To set up the workspace, first install the NRF Connect SDK extension in VS code. Install both an SDK version and toolchain (the project is currently build using v3.4.1). 

You can then open a terminal with all environment variables set up by going to the NRF Connect tab and opening a terminal profile. This is done by clicking on the "manage toolchain" text.

After this you should also ensure that pyOCD is installed, and that the udev rules for both cmsis-dap and pico-probe are set up, which can be downloaded from [here](https://github.com/pyocd/pyOCD/tree/main/udev).

## Building and running on the watch
To build the watch, simply use ```make watch_build``` to create the firmware image. you can then use ```make watch_flash``` to flash the watch. This will also immediately start an RTT interface to make debugging easier. Make sure the watch is making good connection with the programmer.

## running on your pc
There is an option to test the watch locally, to make debugging screen output easier. To build the test program use ```make sim_build```. To then run this test program use ```make sim_run```. It's recommended to move the terminal into a new window, as it needs to be pretty big to see the entire screen at once.
