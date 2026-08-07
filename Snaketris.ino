#include <TFT_eSPI.h>
#include <SPI.h>
#include "tet.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#define BTN_DOWN 0
#define BTN_SELECT 35
#define BTN_LEFT 32
#define BACKLIGHT 4
#define BUZZER_PIN 25
TFT_eSPI tft = TFT_eSPI(); 

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

volatile char bleCommand = 0;
bool bleConnected = false;

uint16_t BlockImage[8][12][12];                            // Block
uint16_t backBuffer[220][110];                             // GAME AREA
const int Length = 11;     // the number of pixels for a side of a block
const int Width  = 10;     // the number of horizontal blocks
const int Height = 20;     // the number of vertical blocks
int screen[Width][Height] = {0}; //it shows color-numbers of all positions
struct Point {int X, Y;};
struct Block {Point square[4][4]; int numRotate, color;};
Point pos; Block block;
int rot, fall_cnt = 0;
bool started = false, gameover = false;
boolean but_A = false, but_LEFT = false, but_RIGHT = false;
int game_speed = 20; // 25msec
Block blocks[7] = {
  {{{{-1,0},{0,0},{1,0},{2,0}},{{0,-1},{0,0},{0,1},{0,2}},
  {{0,0},{0,0},{0,0},{0,0}},{{0,0},{0,0},{0,0},{0,0}}},2,1},
  {{{{0,-1},{1,-1},{0,0},{1,0}},{{0,0},{0,0},{0,0},{0,0}},
  {{0,0},{0,0},{0,0},{0,0}},{{0,0},{0,0},{0,0},{0,0}}},1,2},
  {{{{-1,-1},{-1,0},{0,0},{1,0}},{{-1,1},{0,1},{0,0},{0,-1}},
  {{-1,0},{0,0},{1,0},{1,1}},{{1,-1},{0,-1},{0,0},{0,1}}},4,3},
  {{{{-1,0},{0,0},{0,1},{1,1}},{{0,-1},{0,0},{-1,0},{-1,1}},
  {{0,0},{0,0},{0,0},{0,0}},{{0,0},{0,0},{0,0},{0,0}}},2,4},
  {{{{-1,0},{0,0},{1,0},{1,-1}},{{-1,-1},{0,-1},{0,0},{0,1}},
  {{-1,1},{-1,0},{0,0},{1,0}},{{0,-1},{0,0},{0,1},{1,1}}},4,5},
  {{{{-1,1},{0,1},{0,0},{1,0}},{{0,-1},{0,0},{1,0},{1,1}},
  {{0,0},{0,0},{0,0},{0,0}},{{0,0},{0,0},{0,0},{0,0}}},2,6},
  {{{{-1,0},{0,0},{1,0},{0,-1}},{{0,-1},{0,0},{0,1},{-1,0}},
  {{-1,0},{0,0},{1,0},{0,1}},{{0,-1},{0,0},{0,1},{1,0}}},4,7}
};
extern uint8_t tetris_img[];
#define GREY 0x5AEB
int pom=0;
int pom2=0;
int pom3=0;
int pom4=0;

int score=0;
int lvl=1;

const int SNAKE_CELL = 10;
const int SNAKE_COLS = 13;
const int SNAKE_ROWS = 20;
const int SNAKE_OFFSET_X = 2;
const int SNAKE_OFFSET_Y = 20;

int snakeX = 6;
int snakeY = 10;
int snakeDirX = 1;
int snakeDirY = 0;

unsigned long lastSnakeMove = 0;
const int snakeSpeed = 180;

bool snakeScreenDrawn = false;

enum State { MENU, SNAKE, TETRIS, CREDITS };
State currentState = MENU;
static const unsigned char PROGMEM image_bluetooth_bits[] = {0x01,0x00,0x02,0x80,0x02,0x40,0x22,0x20,0x12,0x20,0x0a,0x40,0x06,0x80,0x03,0x00,0x06,0x80,0x0a,0x40,0x12,0x20,0x22,0x20,0x02,0x40,0x02,0x80,0x01,0x00,0x00,0x00};
int menuIndex = 0;

int foodX = 3;
int foodY = 5;
bool foodDrawn = false;

const int MAX_SNAKE_LEN = SNAKE_COLS * SNAKE_ROWS;

int snakeBodyX[MAX_SNAKE_LEN];
int snakeBodyY[MAX_SNAKE_LEN];
int snakeLength = 1;

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String value = pCharacteristic->getValue();

    if (value.length() > 0) {
      bleCommand = value[0];
    }
  }
};

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    bleConnected = true;
  }

  void onDisconnect(BLEServer* pServer) {
    bleConnected = false;
    pServer->getAdvertising()->start();
  }
};

void setup() {
  tft.init();
  initBLE();
  pinMode(BACKLIGHT, OUTPUT);
  digitalWrite(BACKLIGHT, HIGH);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SELECT, INPUT_PULLUP);
  pinMode(BTN_LEFT, INPUT_PULLUP);
  randomSeed(micros());
  ledcAttach(BUZZER_PIN, 2000, 8);
  ledcWriteTone(BUZZER_PIN, 0);
  initTetris();
  tft.fillScreen(TFT_BLACK);
  drawMenu();
}

void loop() {
  switch (currentState) {
    case MENU:
      checkMenuButtons();
      break;

    case TETRIS:
      runTetris();
      break;

    case SNAKE:
      runSnake();
      break;
      
    case CREDITS:
      if (menuInput() || digitalRead(BTN_SELECT) == LOW || digitalRead(BTN_DOWN) == LOW) {
        currentState = MENU;
        drawMenu();
        delay(200);
      }
      break;
  }
}

void initBLE() {
  BLEDevice::init("SnakeTris-ESP32");

  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE
  );

  pCharacteristic->setCallbacks(new MyCallbacks());
  pCharacteristic->setValue("Ready");

  pService->start();
  pServer->getAdvertising()->start();
}

bool takeBLE(char cmd) {
  if (bleCommand == cmd) {
    bleCommand = 0;
    return true;
  }
  return false;
}

bool leftInput() {
  return digitalRead(BTN_DOWN) == LOW || takeBLE('L');
}

bool rightInput() {
  return digitalRead(BTN_SELECT) == LOW || takeBLE('R');
}

bool rotateInput() {
  return digitalRead(BTN_LEFT) == LOW || takeBLE('U');
}

bool selectInput() {
  return digitalRead(BTN_SELECT) == LOW || takeBLE('P');
}

bool menuInput() {
  return takeBLE('M');
}

void drawMenu() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  tft.setTextPadding(0);

  tft.drawString("SnakeTris", 42, 10);
  tft.drawLine(43, 20, 93, 20, TFT_WHITE);
  tft.drawBitmap(119, 4, image_bluetooth_bits, 14, 16, TFT_WHITE);

  tft.drawString((menuIndex == 0 ? "> " : "  ") + String("Play Snake"), 30, 62);
  tft.drawString((menuIndex == 1 ? "> " : "  ") + String("Play Blocks"), 30, 78);
  tft.drawString((menuIndex == 2 ? "> " : "  ") + String("Credits"), 30, 93);
}

void checkMenuButtons() {
  if (leftInput()) {
    menuIndex++;
    if (menuIndex > 2) menuIndex = 0;
    drawMenu();
    delay(200);
  }

  if (selectInput()) {
    if (menuIndex == 0) {
      tft.fillScreen(TFT_BLACK);
      initSnake();
      currentState = SNAKE;
    }
    else if (menuIndex == 1) {
      tft.fillScreen(TFT_BLACK);
      currentState = TETRIS;
      resetTetris();
      initTetris();
    }
    else if (menuIndex == 2) {
      currentState = CREDITS;
      drawCredits();
    }

    delay(200);
  }
}

void runSnake() {
  if (!snakeScreenDrawn) {
    drawSnakeGrid();
    drawFood();
    drawSnake();
    foodDrawn = true;
  }

  if ((digitalRead(BTN_DOWN) == LOW && digitalRead(BTN_SELECT) == LOW) || menuInput()) {
    currentState = MENU;
    tft.fillScreen(TFT_BLACK);
    drawMenu();
    snakeScreenDrawn = false;
    delay(300);
    return;
  }

  updateSnakeDirection();
  updateSnake();
}

void runTetris() {
if ((digitalRead(BTN_DOWN) == LOW && digitalRead(BTN_SELECT) == LOW) || menuInput()) {
    currentState = MENU;
    tft.fillScreen(TFT_BLACK);
    drawMenu();
    delay(300);
    return;
  }
  tetrisLoop();
}

void drawCredits() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);

  tft.drawString("Credits", 67, 40, 2);
  tft.drawLine(35, 55, 100, 55, TFT_WHITE);

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("Created by", 67, 95, 2);

  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawString("Raymond Lin", 67, 125, 2);

  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.drawString("Press Menu to return", 67, 200, 1);
}



void initTetris() {
  pinMode(37,INPUT_PULLUP);
  
  pinMode(BTN_DOWN,INPUT_PULLUP);
  pinMode(BTN_SELECT,INPUT_PULLUP);
   tft.init();
  tft.setRotation(0);
  tft.setSwapBytes(true);

  tft.fillScreen(TFT_BLACK);  
  tft.drawLine(11,19,122,19,GREY);

  tft.drawLine(11,19,11,240,GREY);
  tft.drawLine(122,19,122,240,GREY);
  
  drawHud();
  //----------------------------// Make Block ----------------------------
  make_block( 0, TFT_BLACK);        // Type No, Color
  make_block( 1, 0x00F0);       // DDDD     RED
  make_block( 2, 0xFBE4);       // DD,DD    PUPLE 
  make_block( 3, 0xFF00);       // D__,DDD  BLUE
  make_block( 4, 0xFF87);       // DD_,_DD  GREEN 
  make_block( 5, 0x87FF);       // __D,DDD  YELLO
  make_block( 6, 0xF00F);       // _DD,DD_  LIGHT GREEN
  make_block( 7, 0xF8FC);       // _D_,DDD  PINK
  //----------------------------------------------------------------------


  PutStartPos();                             // Start Position
  for (int i = 0; i < 4; ++i) screen[pos.X + 
   block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = block.color;
  Draw();                                    // Draw block
}

void tetrisLoop() {
    if (gameover){ 
    if(digitalRead(BTN_SELECT) == LOW)
    {
      for (int j = 0; j < Height; ++j)
      for (int i = 0; i < Width; ++i)
      screen[i][j] = 0;
      gameover=false;
      score=0;
      game_speed=20;
      lvl=1;
       PutStartPos();                             // Start Position
       for (int i = 0; i < 4; ++i) screen[pos.X + 
      block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = block.color;
      drawHud();
      Draw();  
      }
      return;
    }

    if(gameover==false){
  Point next_pos;
  int next_rot = rot;
  GetNextPosRot(&next_pos, &next_rot);
  ReviseScreen(next_pos, next_rot);
  //M5.update();
  delay(game_speed);    }                                  // SPEED ADJUST
}

bool KeyPadLoop() {
  if (digitalRead(BTN_DOWN) == LOW || takeBLE('L')) {
    if (pom == 0) {
      pom = 1;
      ClearKeys();
      but_LEFT = true;
      return true;
    }
  } else {
    pom = 0;
  }

  if (digitalRead(BTN_SELECT) == LOW || takeBLE('R')) {
    if (pom2 == 0) {
      pom2 = 1;
      ClearKeys();
      but_RIGHT = true;
      return true;
    }
  } else {
    pom2 = 0;
  }

  if (digitalRead(BTN_LEFT) == LOW || takeBLE('U')) {
    if (pom3 == 0) {
      pom3 = 1;
      ClearKeys();
      but_A = true;
      return true;
    }
  } else {
    pom3 = 0;
  }

  return false;
}

void resetTetris() {
    score = 0;
    lvl = 1;
    started = true;
    gameover = false;

    memset(screen, 0, sizeof(screen));

    PutStartPos();
    Draw();
}

void Draw() {                               // Draw 120x240 in the center
  for (int i = 0; i < Width; ++i) for (int j = 0; j < Height; ++j)
   for (int k = 0; k < Length; ++k) for (int l = 0; l < Length; ++l)
    backBuffer[j * Length + l][i * Length + k] = BlockImage[screen[i][j]][k][l];
    tft.pushImage(12, 20, 110, 220,*backBuffer);
}

void PutStartPos() {
  game_speed=20;
  pos.X = 4; pos.Y = 1;
  block = blocks[random(7)];
  rot = random(block.numRotate);
}

bool GetSquares(Block block, Point pos, int rot, Point* squares) {
  bool overlap = false;
  for (int i = 0; i < 4; ++i) {
    Point p;
    p.X = pos.X + block.square[rot][i].X;
    p.Y = pos.Y + block.square[rot][i].Y;
    overlap |= p.X < 0 || p.X >= Width || p.Y < 0 || p.Y >= 
      Height || screen[p.X][p.Y] != 0;
    squares[i] = p;
  }
  return !overlap;
}

void GameOver() {
  for (int i = 0; i < Width; ++i) for (int j = 0; j < Height; ++j)
  if (screen[i][j] != 0) screen[i][j] = 4;
  gameover = true;
 
}

void ClearKeys() { but_A=false; but_LEFT=false; but_RIGHT=false;}

void GetNextPosRot(Point* pnext_pos, int* pnext_rot) {
  bool received = KeyPadLoop();

  if (but_LEFT) started = true;
  if (!started) return;
  pnext_pos->X = pos.X;
  pnext_pos->Y = pos.Y;
  if ((fall_cnt = (fall_cnt + 1) % 10) == 0) pnext_pos->Y += 1;
  else if (1) {
    if (but_LEFT) { but_LEFT = false; pnext_pos->X -= 1;}
    else if (but_RIGHT) { but_RIGHT = false; pnext_pos->X += 1;}
    else if (but_A) { but_A = false;
      *pnext_rot = (*pnext_rot + block.numRotate - 1)%block.numRotate; 
    }
  }
}

void DeleteLine() {
  for (int j = 0; j < Height; ++j) {
    bool Delete = true;
    for (int i = 0; i < Width; ++i) if (screen[i][j] == 0) Delete = false;
    if (Delete)
    {
       score++;
       lineClearBeep();
        if(score%5==0)
        {
          lvl++;
          game_speed=game_speed-4;
        }
        drawHud();
          for (int k = j; k >= 1; --k) 
              {
      
    
    for (int i = 0; i < Width; ++i)
    {
      screen[i][k] = screen[i][k - 1];
    }
  }
}}}

void ReviseScreen(Point next_pos, int next_rot) {
  if (!started) return;
  Point next_squares[4];
  for (int i = 0; i < 4; ++i) screen[pos.X + 
    block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = 0;
  if (GetSquares(block, next_pos, next_rot, next_squares)) {
   for (int i = 0; i < 4; ++i){
     screen[next_squares[i].X][next_squares[i].Y] = block.color;
   }
   pos = next_pos; rot = next_rot;
  }
  else {
   for (int i = 0; i < 4; ++i) screen[pos.X + 
    block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = block.color;
   if (next_pos.Y == pos.Y + 1) {
    DeleteLine(); PutStartPos();
    if (!GetSquares(block, pos, rot, next_squares)) {
     for (int i = 0; i < 4; ++i) screen[pos.X + 
      block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = block.color;
      GameOver();
    }
   }
  }
  Draw();
}

void make_block( int n , uint16_t color ){            // Make Block color       
  for ( int i =0 ; i < 12; i++ ) for ( int j =0 ; j < 12; j++ ){
    BlockImage[n][i][j] = color;                           // Block color
    if ( i == 0 || j == 0 ) BlockImage[n][i][j] = 0;       // TFT_BLACK Line
  } 
}

void drawHud() {
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);

  tft.setTextPadding(60);
  tft.drawString("SCORE:" + String(score), 14, 8, 1);

  tft.setTextPadding(35);
  tft.drawString("LVL:" + String(lvl), 88, 8, 1);

  tft.setTextPadding(0);
}

void lineClearBeep() {
  ledcWriteTone(BUZZER_PIN, 1568);
  delay(35);
  ledcWriteTone(BUZZER_PIN, 2093);
  delay(45);
  ledcWriteTone(BUZZER_PIN, 0);
}

void initSnake() {
  snakeX = 6;
  snakeY = 10;
  snakeDirX = 1;
  snakeDirY = 0;
  snakeLength = 1;

  snakeBodyX[0] = snakeX;
  snakeBodyY[0] = snakeY;

  lastSnakeMove = millis();
  snakeScreenDrawn = false;
  spawnFood();
  foodDrawn = false;
}

void drawSnakeGrid() {
  tft.fillScreen(TFT_BLACK);
  tft.drawRect(0, 19, 135, 221, TFT_WHITE);

  for (int i = 0; i <= SNAKE_COLS; i++) {
    int x = SNAKE_OFFSET_X + i * SNAKE_CELL;
    tft.drawLine(x, SNAKE_OFFSET_Y, x, SNAKE_OFFSET_Y + SNAKE_ROWS * SNAKE_CELL, 0x39E7);
  }

  for (int j = 0; j <= SNAKE_ROWS; j++) {
    int y = SNAKE_OFFSET_Y + j * SNAKE_CELL;
    tft.drawLine(SNAKE_OFFSET_X, y, SNAKE_OFFSET_X + SNAKE_COLS * SNAKE_CELL, y, 0x39E7);
  }

  tft.drawString("SNAKE", 48, 6, 1);
  snakeScreenDrawn = true;
}

void drawSnakeBlock(int gx, int gy, uint16_t color) {
  int px = SNAKE_OFFSET_X + gx * SNAKE_CELL + 1;
  int py = SNAKE_OFFSET_Y + gy * SNAKE_CELL + 1;
  tft.fillRect(px, py, SNAKE_CELL - 1, SNAKE_CELL - 1, color);
}

void updateSnakeDirection() {
  static bool leftHeld = false;
  static bool rightHeld = false;

  bool leftPressed  = (digitalRead(BTN_DOWN) == LOW) || (bleCommand == 'L');
  bool rightPressed = (digitalRead(BTN_SELECT) == LOW) || (bleCommand == 'R');

  if (leftPressed && !leftHeld) {
    int oldX = snakeDirX;
    int oldY = snakeDirY;
    snakeDirX = oldY;
    snakeDirY = -oldX;
    leftHeld = true;
    if (bleCommand == 'L') bleCommand = 0;
  }
  if (digitalRead(BTN_DOWN) != LOW && bleCommand != 'L') {
    leftHeld = false;
  }

  if (rightPressed && !rightHeld) {
    int oldX = snakeDirX;
    int oldY = snakeDirY;
    snakeDirX = -oldY;
    snakeDirY = oldX;
    rightHeld = true;
    if (bleCommand == 'R') bleCommand = 0;
  }
  if (digitalRead(BTN_SELECT) != LOW && bleCommand != 'R') {
    rightHeld = false;
  }
}

void updateSnake() {
  if (millis() - lastSnakeMove < snakeSpeed) return;
  lastSnakeMove = millis();

  int newX = snakeBodyX[0] + snakeDirX;
  int newY = snakeBodyY[0] + snakeDirY;

  if (newX < 0) newX = SNAKE_COLS - 1;
  if (newX >= SNAKE_COLS) newX = 0;
  if (newY < 0) newY = SNAKE_ROWS - 1;
  if (newY >= SNAKE_ROWS) newY = 0;

  if (snakeHitsSelf(newX, newY)) {
    initSnake();
    drawSnakeGrid();
    drawFood();
    drawSnake();
    return;
  }

  bool ateFood = (newX == foodX && newY == foodY);

  int oldTailX = snakeBodyX[snakeLength - 1];
  int oldTailY = snakeBodyY[snakeLength - 1];

  if (ateFood && snakeLength < MAX_SNAKE_LEN) {
    snakeLength++;
  } else {
    drawSnakeBlock(oldTailX, oldTailY, TFT_BLACK);
  }

  for (int i = snakeLength - 1; i > 0; i--) {
    snakeBodyX[i] = snakeBodyX[i - 1];
    snakeBodyY[i] = snakeBodyY[i - 1];
  }

  snakeBodyX[0] = newX;
  snakeBodyY[0] = newY;

  snakeX = newX;
  snakeY = newY;

  if (ateFood) {
    spawnFood();
    drawFood();
  }

  drawSnake();
}

bool foodOnSnake(int x, int y) {
  for (int i = 0; i < snakeLength; i++) {
    if (snakeBodyX[i] == x && snakeBodyY[i] == y) {
      return true;
    }
  }
  return false;
}

void spawnFood() {
  do {
    foodX = random(0, SNAKE_COLS);
    foodY = random(0, SNAKE_ROWS);
  } while (foodOnSnake(foodX, foodY));
}

void drawFood() {
  drawSnakeBlock(foodX, foodY, TFT_RED);
}

void drawSnake() {
  for (int i = 0; i < snakeLength; i++) {
    drawSnakeBlock(snakeBodyX[i], snakeBodyY[i], TFT_GREEN);
  }
}

bool snakeHitsSelf(int x, int y) {
  for (int i = 1; i < snakeLength; i++) {
    if (snakeBodyX[i] == x && snakeBodyY[i] == y) {
      return true;
    }
  }
  return false;
}
