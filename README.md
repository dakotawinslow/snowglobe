Firmware for the 2026 Snowglobe cristmas ornament.

Basic blocks:
    - clock
        60 hz game clock to fire off each game step
    - Game Master
        - our "OS'. Chooses what game to play and orchestrates the main loop. 
    - Graphics lib
        - offers primitives for drawing points, lines, rects, fills, and sprites (chromakey, palletized, or solid). solid-color fills and solid sprites could use DMA. Owns both screenbuffers,
        writing to one while the other is getting clocked out.
    - Screen Driver
        - Owns the screen and DMA output system responsible for writing the framebuffer out to the screen.
    - Button Driver
        - polls the buttons at a much higher rate and shifts their state into a variable. The buffer is then used as a debounce.
    - accelerometer driver 
        - fetches the accelerometer vector. This is kinda slow, but not actually terrible. But if we get crunched foir time, this could shift odd to core 1.
    - LED Driver
        Library to drive the LEDs, ideally with some sweet PWM action
        

TODO:
- set energy based on accelerometer intesity [x]
- set flake speed based on energy [x]
- add santa animations [x]
- Write LED library [x]
- Add energy-based LED blinking [x]
- Impliment PID debounce
- sleep and shake-n-wake

Stretches:
- Filter on tilt angle
- Tiltris


