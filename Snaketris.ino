#include <TFT_eSPI.h>
#include <SPI.h>
#include "tet.h"
#define BTN_DOWN 0
#define BTN_SELECT 35
#define BTN_LEFT 32
#define BACKLIGHT 4
#define BUZZER_PIN 25
TFT_eSPI tft = TFT_eSPI(); 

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

enum State { MENU, SNAKE, TETRIS, CREDITS };
State currentState = MENU;
static const unsigned char PROGMEM image_bluetooth_bits[] = {0x01,0x00,0x02,0x80,0x02,0x40,0x22,0x20,0x12,0x20,0x0a,0x40,0x06,0x80,0x03,0x00,0x06,0x80,0x0a,0x40,0x12,0x20,0x22,0x20,0x02,0x40,0x02,0x80,0x01,0x00,0x00,0x00};
int menuIndex = 0;

void setup() {
  tft.init();
  pinMode(BACKLIGHT, OUTPUT);
  digitalWrite(BACKLIGHT, HIGH);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SELECT, INPUT_PULLUP);
  pinMode(BTN_LEFT, INPUT_PULLUP);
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
      break;
  }
}

void drawMenu() {
  tft.fillScreen(0x0);
  tft.setTextColor(0xFFFF);
  tft.setTextSize(1);
  tft.drawString("SnakeTris", 42, 10);
  tft.drawLine(43, 20, 93, 20, 0xFFFF);
  tft.drawBitmap(119, 4, image_bluetooth_bits, 14, 16, 0xFFFF);

  tft.drawString((menuIndex == 0 ? "> " : "  ") + String("Play Snake"), 30, 62);
  tft.drawString((menuIndex == 1 ? "> " : "  ") + String("Play Blocks"), 30, 78);
  tft.drawString((menuIndex == 2 ? "> " : "  ") + String("Credits"), 30, 93);
}

void checkMenuButtons() {
  if (digitalRead(BTN_DOWN) == LOW) {
    menuIndex++;
    if (menuIndex > 2) menuIndex = 0;
    drawMenu(); 
    delay(200);
  }

  if (digitalRead(BTN_SELECT) == LOW) {
    if (menuIndex == 0) {
      currentState = SNAKE;
    }
    if (menuIndex == 1) {
      currentState = TETRIS;
      resetTetris();
      initTetris();
    }

    if (menuIndex == 2) {
      currentState = CREDITS;
    }
    tft.fillScreen(0x0);
    delay(200);
  }
}

void runSnake() {
if (digitalRead(BTN_DOWN) == LOW && digitalRead(BTN_SELECT) == LOW) {
    currentState = MENU;
    tft.fillScreen(0x0);
    delay(300);
    return;
  }

  tft.fillScreen(0x0);
  tft.drawRect(0, 0, 134, 239, 0xFFFF);
}

void runTetris() {
if (digitalRead(BTN_DOWN) == LOW && digitalRead(BTN_SELECT) == LOW) {
    currentState = MENU;
    tft.fillScreen(TFT_BLACK);
    drawMenu();
    delay(300);
    return;
  }
  tetrisLoop();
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

  // LEFT
  if (digitalRead(BTN_DOWN) == LOW) {
    if (pom == 0) {
      pom = 1;
      ClearKeys();
      but_LEFT = true;
      return true;
    }
  } else {
    pom = 0;
  }

  // RIGHT
  if (digitalRead(BTN_SELECT) == LOW) {
    if (pom2 == 0) {
      pom2 = 1;
      ClearKeys();
      but_RIGHT = true;
      return true;
    }
  } else {
    pom2 = 0;
  }

  // ROTATE
  if (digitalRead(BTN_LEFT) == LOW) {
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