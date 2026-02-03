#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- SCREEN CONFIGURATION ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1 
// Common I2C Address: 0x3C. If it doesn't work, try 0x3D
#define SCREEN_ADDRESS 0x3C 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- PIN DEFINITIONS (RP2040 Zero) ---
const int PIN_SDA = 4;     // GP4
const int PIN_SCL = 5;     // GP5
const int POT1_PIN = 26;   // GP26 (A0) - Player 1
const int POT2_PIN = 27;   // GP27 (A1) - Player 2
const int BUZZER_PIN = 0;  // GP0 - Passive Buzzer

// --- GAME CONSTANTS ---
const int WINNING_SCORE = 5;

// --- GAME VARIABLES ---
// Paddles
int paddleHeight = 16;
int paddleWidth = 3;
int paddle1_Y = 0;
int paddle2_Y = 0;

// Ball (Using float for fluid movement)
float ball_X = SCREEN_WIDTH / 2;
float ball_Y = SCREEN_HEIGHT / 2;
int ballRadius = 2;

// Velocities
float speed_X = 2.0; 
float speed_Y = 1.5; 

// Scores
int score1 = 0;
int score2 = 0;

// --- SOUND FREQUENCIES (Notes) ---
#define NOTE_WALL   100  // Low pitch
#define NOTE_PADDLE 600  // High pitch
#define NOTE_POINT  150  // Error/Point sound

void setup() {
  Serial.begin(115200);

  // Configure Pins
  pinMode(BUZZER_PIN, OUTPUT);
  analogReadResolution(10); // 0-1023

  // Specific I2C Config for RP2040
  Wire.setSDA(PIN_SDA);
  Wire.setSCL(PIN_SCL);
  Wire.begin();

  // Initialize Screen
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  // Start Screen
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(30, 20);
  display.println("RP2040 PONG");
  display.setCursor(25, 35);
  display.println("First to 5!");
  display.display();
  
  // Startup Sound
  tone(BUZZER_PIN, 440, 100); delay(150);
  tone(BUZZER_PIN, 880, 200); delay(1000);
}

void loop() {
  // 1. READ CONTROLS
  int reading1 = analogRead(POT1_PIN);
  int reading2 = analogRead(POT2_PIN);
  
  // Map reading (0-1023) to usable screen height
  paddle1_Y = map(reading1, 0, 1023, 0, SCREEN_HEIGHT - paddleHeight);
  paddle2_Y = map(reading2, 0, 1023, 0, SCREEN_HEIGHT - paddleHeight);

  // 2. BALL PHYSICS
  ball_X += speed_X;
  ball_Y += speed_Y;

  // Top and Bottom bouncing (Walls)
  if (ball_Y <= 0 || ball_Y >= SCREEN_HEIGHT - ballRadius) {
    speed_Y = -speed_Y;
    tone(BUZZER_PIN, NOTE_WALL, 30); 
  }

  // 3. PADDLE COLLISIONS
  // Check Paddle 1 (Left)
  if (ball_X <= paddleWidth && 
      ball_Y >= paddle1_Y && 
      ball_Y <= paddle1_Y + paddleHeight) {
      
      speed_X = -speed_X; 
      ball_X = paddleWidth + 1; // Correction to prevent sticking
      
      // Increase speed slightly after every hit
      if(speed_X > 0) speed_X += 0.2; else speed_X -= 0.2;
      
      tone(BUZZER_PIN, NOTE_PADDLE, 50); 
  }

  // Check Paddle 2 (Right)
  if (ball_X >= SCREEN_WIDTH - paddleWidth - ballRadius && 
      ball_Y >= paddle2_Y && 
      ball_Y <= paddle2_Y + paddleHeight) {
      
      speed_X = -speed_X; 
      ball_X = SCREEN_WIDTH - paddleWidth - ballRadius - 1; // Correction
      
      // Increase speed slightly
      if(speed_X > 0) speed_X += 0.2; else speed_X -= 0.2;

      tone(BUZZER_PIN, NOTE_PADDLE, 50);
  }

  // 4. SCORING AND WIN CONDITION
  // Ball exits Left (Point for Player 2)
  if (ball_X < 0) {
    score2++;
    playPointSound();
    if (checkWinner()) {
       resetGame();
    } else {
       resetBall();
    }
  }
  
  // Ball exits Right (Point for Player 1)
  if (ball_X > SCREEN_WIDTH) {
    score1++;
    playPointSound();
    if (checkWinner()) {
       resetGame();
    } else {
       resetBall();
    }
  }

  // 5. DRAW EVERYTHING
  display.clearDisplay();

  // Center Net
  for(int i=0; i<SCREEN_HEIGHT; i+=4) {
    display.drawFastVLine(SCREEN_WIDTH/2, i, 2, SSD1306_WHITE);
  }

  // Paddles
  display.fillRect(0, paddle1_Y, paddleWidth, paddleHeight, SSD1306_WHITE);
  display.fillRect(SCREEN_WIDTH - paddleWidth, paddle2_Y, paddleWidth, paddleHeight, SSD1306_WHITE);

  // Ball
  display.fillCircle((int)ball_X, (int)ball_Y, ballRadius, SSD1306_WHITE);

  // Scoreboard
  display.setTextSize(1);
  display.setCursor(SCREEN_WIDTH/2 - 20, 5);
  display.print(score1);
  display.setCursor(SCREEN_WIDTH/2 + 15, 5);
  display.print(score2);

  display.display();
}

// --- HELPER FUNCTIONS ---

void resetBall() {
  ball_X = SCREEN_WIDTH / 2;
  ball_Y = SCREEN_HEIGHT / 2;
  // Reset speed to a manageable level
  speed_X = (speed_X > 0) ? -2.0 : 2.0; 
  speed_Y = 1.5;
  delay(500); // Short pause before serve
}

void playPointSound() {
  tone(BUZZER_PIN, NOTE_POINT, 400);
}

bool checkWinner() {
  if (score1 >= WINNING_SCORE || score2 >= WINNING_SCORE) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(10, 25);
    
    if (score1 >= WINNING_SCORE) {
      display.print("P1 WINS!");
    } else {
      display.print("P2 WINS!");
    }
    
    display.display();
    playVictoryMelody();
    return true; // We have a winner
  }
  return false; // No winner yet
}

void playVictoryMelody() {
  // Trumpet-style victory fanfare
  int notes[] = {523, 659, 784, 1046, 784, 1046}; // C, E, G, High C, G, High C
  int durations[] = {150, 150, 150, 400, 150, 600};

  for (int i = 0; i < 6; i++) {
    tone(BUZZER_PIN, notes[i], durations[i]);
    delay(durations[i] * 1.3);
  }
  delay(2000); // Wait for players to see the text
}

void resetGame() {
  score1 = 0;
  score2 = 0;
  resetBall();
}