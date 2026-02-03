This project is a classic two-player Pong game built for the RP2040 Zero (or similar Raspberry Pi Pico-based boards). It utilizes a 128x64 SSD1306 OLED display for the visuals and two potentiometers as analog controllers for the players. The game features a ball with fluid physics, paddle-ball collision detection, and a scoring system that tracks progress until a player reaches five points.

Hardware Components

RP2040 Zero: The microcontroller acts as the brain, processing the game logic and reading analog inputs.

SSD1306 OLED Display (128x64): Connected via I2C (pins GP4 and GP5), it renders the paddles, ball, center line, and score.

Potentiometers (x2): Connected to GP26 and GP27, these allow players to move their paddles up and down by translating analog voltage into screen coordinates.

Passive Buzzer: Connected to GP0, it provides audio feedback with different tones for wall bounces, paddle hits, and scoring points.

Game Mechanics


Input Handling: The code reads the 10-bit analog values from the potentiometers and maps them to the vertical height of the screen.

Ball Physics: The ball moves using float-based coordinates for smooth motion. It includes logic to bounce off the top and bottom edges of the screen.

Collision and Speed: When the ball hits a paddle, its horizontal direction is reversed, and the velocity increases slightly to make the game progressively more difficult.

Scoring: If the ball passes a paddle and hits a side wall, the opposing player gets a point. The game resets the ball to the center and continues.

Win Condition: The first player to reach 5 points triggers a victory screen and a "victory fanfare" melody played through the buzzer before the game resets.
