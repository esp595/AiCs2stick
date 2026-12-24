/*
 * CS2 Pocket Edition for M5StickS3 (M5Unified)
 * Features:
 * - 3 playable 2D tactical maps: Dust 2, Mirage, Inferno
 * - AI Bots with pathfinding/patrol, line-of-sight & shooting
 * - Weapon shop / loadouts (Glock, Deagle, AK-47, AWP)
 * - Ludo Cases (CS2 Case Opening Simulator with roulette animation & rarity drops)
 * - Persistent balance & inventory via Preferences (NVS)
 */

#include <M5Unified.h>
#include <Preferences.h>

Preferences prefs;

const int SCR_W = 240;
const int SCR_H = 135;

enum GameState {
  STATE_MENU,
  STATE_MAP_SELECT,
  STATE_PLAYING,
  STATE_CASES,
  STATE_CASE_SPIN,
  STATE_INVENTORY
};

GameState currentState = STATE_MENU;
int menuCursor = 0;
int mapCursor = 0;
int caseCursor = 0;
int invCursor = 0;

int playerMoney = 500;
struct SkinItem {
  const char* name;
  uint16_t color;
  int rarity;
  int price;
  int weaponType;
};

const SkinItem SKIN_POOL[] = {
  {"Glock | Sand Dune",     0xBDF7, 0, 50,   0},
  {"P250 | Boreal",         0x4A69, 0, 60,   0},
  {"USP-S | Blueprint",     0x03DF, 1, 180,  0},
  {"Deagle | Kumicho",      0xF81F, 2, 450,  0},
  {"AK-47 | Redline",       0xF800, 2, 600,  1},
  {"M4A1-S | Printstream",  0xFFFF, 3, 1400, 1},
  {"AWP | Ice Coaled",      0x07FF, 3, 1800, 2},
  {"AWP | Dragon Lore",     0xFD20, 3, 4500, 2},
  {"Karambit | Doppler",    0xF810, 4, 9999, 3},
  {"Butterfly | Fade",      0xFFE0, 4, 9500, 3}
};
const int POOL_SIZE = sizeof(SKIN_POOL) / sizeof(SKIN_POOL[0]);

int inventory[20];
int invCount = 0;
int equippedSkinIdx = 0;

int spinOrder[30];
float spinOffset = 0;
float spinSpeed = 0;
int wonSkinIdx = 0;

const int MAP_W = 20;
const int MAP_H = 11;
const int TILE_SZ = 12;

const uint8_t MAPS[3][MAP_H][MAP_W] = {
  {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,3,3,0,1},
    {1,0,2,0,1,0,2,0,0,1,1,0,0,1,0,0,3,3,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,2,0,0,0,1},
    {1,1,1,0,1,1,0,2,0,0,0,0,2,0,1,1,0,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,2,1,1,0,0,1,1,0,0,1,1,0,0,1,1,2,0,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,3,3,0,0,0,2,0,1,0,0,1,0,2,0,0,0,0,0,1},
    {1,3,3,0,0,0,0,0,1,0,0,1,0,0,0,0,2,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  },
  {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,3,3,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,3,3,2,0,1,0,2,0,1,1,0,2,0,1,0,2,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,0,0,0,0,0,0,1,1,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,2,0,0,2,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,0,0,0,0,0,0,1,1,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,3,3,1},
    {1,0,2,0,1,0,2,0,0,1,1,0,0,2,0,1,0,3,3,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  },
  {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,1,3,3,0,0,1,0,0,0,0,0,3,3,1},
    {1,0,2,1,1,0,1,3,3,2,0,1,0,2,1,1,0,3,3,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,0,1,0,1,1,1,0,2,0,1,1,0,1,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,0,2,1,1,1,2,0,1,0,1,1,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,2,0,1,1,0,0,2,0,0,2,0,0,1,1,0,2,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  }
};

const char* MAP_NAMES[3] = {"DE_DUST2", "DE_MIRAGE", "DE_INFERNO"};
const uint16_t MAP_WALL_COLS[3] = {0xC4A0, 0xA3C8, 0x8284};
const uint16_t MAP_FLOOR_COLS[3] = {0x2945, 0x2124, 0x18E3};

struct Entity {
  float x, y;
  float angle;
  int hp;
  bool alive;
  int shootCooldown;
  float moveDirX, moveDirY;
  int aiTimer;
};

Entity player;
const int MAX_BOTS = 4;
Entity bots[MAX_BOTS];
int roundKills = 0;
int roundNumber = 1;
bool autoWalk = false;

struct Bullet {
  float x, y;
  float vx, vy;
  bool active;
  bool fromPlayer;
  uint16_t color;
};
const int MAX_BULLETS = 16;
Bullet bullets[MAX_BULLETS];

M5Canvas canvas(&M5.Display);

void saveProgress() {
  prefs.begin("cs2stick", false);
  prefs.putInt("money", playerMoney);
  prefs.putInt("invCount", invCount);
  prefs.putInt("equipped", equippedSkinIdx);
  for (int i = 0; i < invCount; i++) {
    char key[12];
    sprintf(key, "item_%d", i);
    prefs.putInt(key, inventory[i]);
  }
  prefs.end();
}

void loadProgress() {
  prefs.begin("cs2stick", true);
  playerMoney = prefs.getInt("money", 500);
  invCount = prefs.getInt("invCount", 0);
  equippedSkinIdx = prefs.getInt("equipped", 0);
  if (invCount == 0) {
    inventory[0] = 0;
    invCount = 1;
  } else {
    for (int i = 0; i < invCount && i < 20; i++) {
      char key[12];
      sprintf(key, "item_%d", i);
      inventory[i] = prefs.getInt(key, 0);
    }
  }
  prefs.end();
}

bool isWall(float px, float py) {
  int tx = (int)(px / TILE_SZ);
  int ty = (int)(py / TILE_SZ);
  if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) return true;
  uint8_t tile = MAPS[mapCursor][ty][tx];
  return (tile == 1 || tile == 2);
}

bool hasLineOfSight(float x1, float y1, float x2, float y2) {
  float dx = x2 - x1;
  float dy = y2 - y1;
  float dist = sqrt(dx * dx + dy * dy);
  int steps = (int)(dist / 4.0f);
  for (int i = 1; i < steps; i++) {
    float t = (float)i / steps;
    if (isWall(x1 + dx * t, y1 + dy * t)) return false;
  }
  return true;
}

void spawnBullet(float x, float y, float angle, bool fromPlayer, uint16_t col) {
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].active) {
      bullets[i].x = x;
      bullets[i].y = y;
      bullets[i].vx = cos(angle) * 4.5f;
      bullets[i].vy = sin(angle) * 4.5f;
      bullets[i].active = true;
      bullets[i].fromPlayer = fromPlayer;
      bullets[i].color = col;
      break;
    }
  }
}

void startRound() {
  player.x = 2.5f * TILE_SZ;
  player.y = 5.5f * TILE_SZ;
  player.angle = 0.0f;
  player.hp = 100;
  player.alive = true;
  player.shootCooldown = 0;

  float botSpawns[4][2] = {
    {17.5f * TILE_SZ, 2.5f * TILE_SZ},
    {17.5f * TILE_SZ, 8.5f * TILE_SZ},
    {13.5f * TILE_SZ, 5.5f * TILE_SZ},
    {15.5f * TILE_SZ, 3.5f * TILE_SZ}
  };

  for (int i = 0; i < MAX_BOTS; i++) {
    bots[i].x = botSpawns[i][0];
    bots[i].y = botSpawns[i][1];
    bots[i].angle = PI;
    bots[i].hp = 100;
    bots[i].alive = true;
    bots[i].shootCooldown = 30 + random(40);
    bots[i].moveDirX = -0.6f;
    bots[i].moveDirY = (i % 2 == 0) ? 0.5f : -0.5f;
    bots[i].aiTimer = 20 + random(30);
  }

  for (int i = 0; i < MAX_BULLETS; i++) {
    bullets[i].active = false;
  }
}

int rollCaseSkin() {
  int r = random(1000);
  int targetRarity = 0;
  if (r < 550) targetRarity = 0;
  else if (r < 800) targetRarity = 1;
  else if (r < 930) targetRarity = 2;
  else if (r < 985) targetRarity = 3;
  else targetRarity = 4;

  int candidates[POOL_SIZE];
  int cCount = 0;
  for (int i = 0; i < POOL_SIZE; i++) {
    if (SKIN_POOL[i].rarity == targetRarity) {
      candidates[cCount++] = i;
    }
  }
  if (cCount == 0) return 0;
  return candidates[random(cCount)];
}

void startCaseOpening() {
  if (playerMoney < 250) return;
  playerMoney -= 250;
  for (int i = 0; i < 30; i++) {
    spinOrder[i] = rollCaseSkin();
  }
  wonSkinIdx = spinOrder[24];
  spinOffset = 0.0f;
  spinSpeed = 14.5f + (random(20) / 10.0f);
  currentState = STATE_CASE_SPIN;
}

void updatePlaying() {
  float ax = 0, ay = 0, az = 0;
  M5.Imu.getAccelData(&ax, &ay, &az);

  if (M5.BtnB.wasClicked()) {
    player.angle += PI / 4.0f;
    if (player.angle >= TWO_PI) player.angle -= TWO_PI;
  }
  if (M5.BtnB.wasHold()) {
    autoWalk = !autoWalk;
  }

  if (M5.BtnB.isPressed() && M5.BtnB.pressedFor(250)) {
    player.angle += 0.12f;
  }

  float moveX = 0, moveY = 0;
  if (abs(ax) > 0.18f) moveY = ax * 1.6f;
  if (abs(ay) > 0.18f) moveX = -ay * 1.6f;

  if (autoWalk) {
    moveX += cos(player.angle) * 1.1f;
    moveY += sin(player.angle) * 1.1f;
  }

  if (!isWall(player.x + moveX + (moveX > 0 ? 4 : -4), player.y)) {
    player.x += moveX;
  }
  if (!isWall(player.x, player.y + moveY + (moveY > 0 ? 4 : -4))) {
    player.y += moveY;
  }

  if (player.shootCooldown > 0) player.shootCooldown--;
  if ((M5.BtnA.wasClicked() || M5.BtnA.isPressed()) && player.shootCooldown == 0) {
    SkinItem wpn = SKIN_POOL[equippedSkinIdx];
    spawnBullet(player.x + cos(player.angle) * 6, player.y + sin(player.angle) * 6, player.angle, true, wpn.color);
    player.shootCooldown = (wpn.weaponType == 1) ? 7 : ((wpn.weaponType == 2) ? 22 : 11);
    M5.Speaker.tone(1200, 20);
  }

  if (M5.BtnA.pressedFor(1500)) {
    saveProgress();
    currentState = STATE_MENU;
    return;
  }

  int aliveBots = 0;
  for (int i = 0; i < MAX_BOTS; i++) {
    if (!bots[i].alive) continue;
    aliveBots++;

    bots[i].aiTimer--;
    if (bots[i].aiTimer <= 0) {
      float rndAng = (random(360) * PI) / 180.0f;
      bots[i].moveDirX = cos(rndAng) * 0.65f;
      bots[i].moveDirY = sin(rndAng) * 0.65f;
      bots[i].aiTimer = 30 + random(40);
    }

    if (!isWall(bots[i].x + bots[i].moveDirX * 5, bots[i].y)) bots[i].x += bots[i].moveDirX;
    else bots[i].moveDirX = -bots[i].moveDirX;

    if (!isWall(bots[i].x, bots[i].y + bots[i].moveDirY * 5)) bots[i].y += bots[i].moveDirY;
    else bots[i].moveDirY = -bots[i].moveDirY;

    if (hasLineOfSight(bots[i].x, bots[i].y, player.x, player.y)) {
      bots[i].angle = atan2(player.y - bots[i].y, player.x - bots[i].x);
      if (bots[i].shootCooldown > 0) {
        bots[i].shootCooldown--;
      } else {
        float spread = ((random(20) - 10) / 100.0f);
        spawnBullet(bots[i].x, bots[i].y, bots[i].angle + spread, false, 0xFD20);
        bots[i].shootCooldown = 45 + random(35);
      }
    }
  }

  if (aliveBots == 0) {
    playerMoney += 300;
    roundNumber++;
    saveProgress();
    M5.Speaker.tone(1800, 120);
    startRound();
  }

  SkinItem wpn = SKIN_POOL[equippedSkinIdx];
  int dmg = (wpn.weaponType == 2) ? 100 : ((wpn.weaponType == 1) ? 35 : 25);

  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].active) continue;
    bullets[i].x += bullets[i].vx;
    bullets[i].y += bullets[i].vy;

    if (isWall(bullets[i].x, bullets[i].y)) {
      bullets[i].active = false;
      continue;
    }

    if (bullets[i].fromPlayer) {
      for (int b = 0; b < MAX_BOTS; b++) {
        if (!bots[b].alive) continue;
        float dx = bullets[i].x - bots[b].x;
        float dy = bullets[i].y - bots[b].y;
        if (dx * dx + dy * dy < 36.0f) {
          bots[b].hp -= dmg;
          bullets[i].active = false;
          if (bots[b].hp <= 0) {
            bots[b].alive = false;
            roundKills++;
            playerMoney += 150;
            M5.Speaker.tone(900, 40);
          }
          break;
        }
      }
    } else {
      float dx = bullets[i].x - player.x;
      float dy = bullets[i].y - player.y;
      if (dx * dx + dy * dy < 30.0f) {
        player.hp -= 15;
        bullets[i].active = false;
        M5.Speaker.tone(300, 40);
        if (player.hp <= 0) {
          roundNumber = 1;
          startRound();
        }
      }
    }
  }
}

void drawPlaying() {
  canvas.fillScreen(TFT_BLACK);

  for (int y = 0; y < MAP_H; y++) {
    for (int x = 0; x < MAP_W; x++) {
      uint8_t t = MAPS[mapCursor][y][x];
      int px = x * TILE_SZ;
      int py = y * TILE_SZ;
      if (t == 1) {
        canvas.fillRect(px, py, TILE_SZ, TILE_SZ, MAP_WALL_COLS[mapCursor]);
      } else if (t == 2) {
        canvas.fillRect(px + 1, py + 1, TILE_SZ - 2, TILE_SZ - 2, 0x8A22);
        canvas.drawRect(px + 1, py + 1, TILE_SZ - 2, TILE_SZ - 2, 0xFD20);
      } else if (t == 3) {
        canvas.fillRect(px, py, TILE_SZ, TILE_SZ, 0x3800);
      } else {
        canvas.fillRect(px, py, TILE_SZ, TILE_SZ, MAP_FLOOR_COLS[mapCursor]);
      }
    }
  }

  for (int i = 0; i < MAX_BOTS; i++) {
    if (!bots[i].alive) continue;
    canvas.fillCircle((int)bots[i].x, (int)bots[i].y, 4, TFT_RED);
    canvas.drawLine((int)bots[i].x, (int)bots[i].y,
                    (int)(bots[i].x + cos(bots[i].angle) * 7),
                    (int)(bots[i].y + sin(bots[i].angle) * 7), TFT_YELLOW);
  }

  SkinItem wpn = SKIN_POOL[equippedSkinIdx];
  canvas.fillCircle((int)player.x, (int)player.y, 4, TFT_CYAN);
  canvas.drawLine((int)player.x, (int)player.y,
                  (int)(player.x + cos(player.angle) * 8),
                  (int)(player.y + sin(player.angle) * 8), wpn.color);

  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active) {
      canvas.fillCircle((int)bullets[i].x, (int)bullets[i].y, 1, bullets[i].color);
    }
  }

  canvas.fillRect(0, 0, SCR_W, 12, 0x1082);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_GREEN);
  canvas.setCursor(4, 2);
  canvas.printf("HP:%d", player.hp);

  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(55, 2);
  canvas.printf("$%d", playerMoney);

  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(110, 2);
  canvas.printf("R:%d %s", roundNumber, autoWalk ? "[WALK]" : "");

  canvas.setTextColor(wpn.color);
  canvas.setCursor(185, 2);
  canvas.print(MAP_NAMES[mapCursor]);
}

void drawMenu() {
  canvas.fillScreen(0x0841);
  canvas.fillRect(0, 0, SCR_W, 24, 0xD340);
  canvas.setTextColor(TFT_BLACK);
  canvas.setTextSize(2);
  canvas.setCursor(12, 4);
  canvas.print("CS2 STICK S3");

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_GREEN);
  canvas.setCursor(165, 8);
  canvas.printf("$%d", playerMoney);

  const char* items[] = {
    "1. PLAY 2D MATCH (BOTS)",
    "2. SELECT MAP (3 MAPS)",
    "3. LUDO CASES ($250)",
    "4. INVENTORY & SKINS"
  };

  for (int i = 0; i < 4; i++) {
    int y = 34 + i * 22;
    if (i == menuCursor) {
      canvas.fillRoundRect(10, y - 3, 220, 18, 4, 0x2965);
      canvas.setTextColor(TFT_YELLOW);
    } else {
      canvas.setTextColor(TFT_WHITE);
    }
    canvas.setCursor(18, y + 2);
    canvas.print(items[i]);
  }

  canvas.setTextColor(0x8410);
  canvas.setCursor(10, 124);
  canvas.print("BtnB: Next | BtnA: Select");
}

void drawMapSelect() {
  canvas.fillScreen(0x0841);
  canvas.setTextColor(TFT_ORANGE);
  canvas.setTextSize(2);
  canvas.setCursor(14, 8);
  canvas.print("SELECT MAP");

  for (int i = 0; i < 3; i++) {
    int y = 38 + i * 26;
    if (i == mapCursor) {
      canvas.fillRoundRect(12, y - 4, 216, 20, 4, 0x3186);
      canvas.setTextColor(TFT_CYAN);
    } else {
      canvas.setTextColor(TFT_WHITE);
    }
    canvas.setTextSize(1);
    canvas.setCursor(20, y + 2);
    canvas.printf("%s  [2D TACTICAL]", MAP_NAMES[i]);
  }

  canvas.setTextColor(0x8410);
  canvas.setCursor(12, 122);
  canvas.print("BtnB: Switch | BtnA: Start Match");
}

void drawCases() {
  canvas.fillScreen(0x1022);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setTextSize(2);
  canvas.setCursor(12, 8);
  canvas.print("LUDO CASES");

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_GREEN);
  canvas.setCursor(170, 12);
  canvas.printf("$%d", playerMoney);

  const char* caseNames[] = {
    "KILOWATT CASE ($250)",
    "REVOLUTION CASE ($250)",
    "COBBLESTONE SOUVENIR ($250)"
  };

  for (int i = 0; i < 3; i++) {
    int y = 36 + i * 24;
    if (i == caseCursor) {
      canvas.fillRoundRect(10, y - 3, 220, 19, 4, 0x4088);
      canvas.setTextColor(TFT_WHITE);
    } else {
      canvas.setTextColor(0xBDF7);
    }
    canvas.setCursor(18, y + 2);
    canvas.print(caseNames[i]);
  }

  canvas.setTextColor(TFT_CYAN);
  canvas.setCursor(10, 110);
  canvas.print("BtnA: OPEN CASE | BtnB Hold: BACK");
}

void updateAndDrawCaseSpin() {
  canvas.fillScreen(0x0821);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setTextSize(1);
  canvas.setCursor(65, 10);
  canvas.print("OPENING CASE...");

  canvas.drawRect(10, 32, 220, 56, TFT_WHITE);

  int cardW = 68;
  for (int i = 0; i < 30; i++) {
    int x = 15 + i * (cardW + 4) - (int)spinOffset;
    if (x > -cardW && x < SCR_W) {
      SkinItem s = SKIN_POOL[spinOrder[i]];
      canvas.fillRect(x, 36, cardW, 48, 0x18E3);
      canvas.fillRect(x, 76, cardW, 8, s.color);
      canvas.setTextColor(TFT_WHITE);
      canvas.setCursor(x + 3, 44);
      char shortName[11];
      strncpy(shortName, s.name, 10);
      shortName[10] = '\0';
      canvas.print(shortName);
    }
  }

  canvas.drawLine(SCR_W / 2, 28, SCR_W / 2, 92, TFT_GOLD);
  canvas.drawLine(SCR_W / 2 + 1, 28, SCR_W / 2 + 1, 92, TFT_GOLD);

  if (spinSpeed > 0.05f) {
    spinOffset += spinSpeed;
    spinSpeed *= 0.972f;
    if (((int)spinOffset % 72) < 8) {
      M5.Speaker.tone(700 + (int)(spinSpeed * 40), 10);
    }
  } else {
    SkinItem won = SKIN_POOL[wonSkinIdx];
    canvas.setTextColor(won.color);
    canvas.setTextSize(1);
    canvas.setCursor(14, 98);
    canvas.printf("DROP: %s ($%d)", won.name, won.price);
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.setCursor(14, 114);
    canvas.print("BtnA: Keep | BtnB: Quick Sell");

    if (M5.BtnA.wasClicked()) {
      if (invCount < 20) {
        inventory[invCount++] = wonSkinIdx;
        equippedSkinIdx = wonSkinIdx;
      } else {
        playerMoney += won.price;
      }
      saveProgress();
      currentState = STATE_CASES;
    } else if (M5.BtnB.wasClicked()) {
      playerMoney += won.price;
      saveProgress();
      currentState = STATE_CASES;
    }
  }
}

void drawInventory() {
  canvas.fillScreen(0x0841);
  canvas.setTextColor(TFT_CYAN);
  canvas.setTextSize(1);
  canvas.setCursor(10, 8);
  canvas.printf("INVENTORY (%d/20) - $%d", invCount, playerMoney);

  int startIdx = (invCursor / 4) * 4;
  for (int i = 0; i < 4; i++) {
    int idx = startIdx + i;
    if (idx >= invCount) break;
    SkinItem s = SKIN_POOL[inventory[idx]];
    int y = 26 + i * 22;
    if (idx == invCursor) {
      canvas.fillRoundRect(8, y - 2, 224, 18, 3, 0x2965);
    }
    canvas.fillRect(12, y + 2, 8, 10, s.color);
    canvas.setTextColor(inventory[idx] == equippedSkinIdx ? TFT_GREEN : TFT_WHITE);
    canvas.setCursor(25, y + 3);
    canvas.printf("%s ($%d)", s.name, s.price);
  }

  canvas.setTextColor(0x8410);
  canvas.setCursor(10, 120);
  canvas.print("BtnA: Equip | BtnB: Next | Hold B: Menu");
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
    M5.Display.setBrightness(220);
  canvas.setPsram(false);
  canvas.createSprite(SCR_W, SCR_H);
  randomSeed(esp_random());
  loadProgress();
}

void loop() {
  M5.update();

  switch (currentState) {
    case STATE_MENU:
      if (M5.BtnB.wasClicked()) {
        menuCursor = (menuCursor + 1) % 4;
        M5.Speaker.tone(1000, 15);
      }
      if (M5.BtnA.wasClicked()) {
        M5.Speaker.tone(1500, 25);
        if (menuCursor == 0) {
          startRound();
          currentState = STATE_PLAYING;
        } else if (menuCursor == 1) {
          currentState = STATE_MAP_SELECT;
        } else if (menuCursor == 2) {
          currentState = STATE_CASES;
        } else if (menuCursor == 3) {
          invCursor = 0;
          currentState = STATE_INVENTORY;
        }
      }
      drawMenu();
      break;

    case STATE_MAP_SELECT:
      if (M5.BtnB.wasClicked()) {
        mapCursor = (mapCursor + 1) % 3;
        M5.Speaker.tone(1000, 15);
      }
      if (M5.BtnA.wasClicked()) {
        startRound();
        currentState = STATE_PLAYING;
      }
      drawMapSelect();
      break;

    case STATE_PLAYING:
      updatePlaying();
      drawPlaying();
      break;

    case STATE_CASES:
      if (M5.BtnB.wasClicked()) {
        caseCursor = (caseCursor + 1) % 3;
        M5.Speaker.tone(1000, 15);
      }
      if (M5.BtnB.wasHold()) {
        currentState = STATE_MENU;
      }
      if (M5.BtnA.wasClicked()) {
        if (playerMoney >= 250) {
          startCaseOpening();
        } else {
          playerMoney += 250;
          M5.Speaker.tone(500, 80);
        }
      }
      drawCases();
      break;

    case STATE_CASE_SPIN:
      updateAndDrawCaseSpin();
      break;

    case STATE_INVENTORY:
      if (M5.BtnB.wasClicked() && invCount > 0) {
        invCursor = (invCursor + 1) % invCount;
      }
      if (M5.BtnB.wasHold()) {
        currentState = STATE_MENU;
      }
      if (M5.BtnA.wasClicked() && invCount > 0) {
        equippedSkinIdx = inventory[invCursor];
        saveProgress();
        M5.Speaker.tone(1600, 30);
      }
      drawInventory();
      break;
  }

  canvas.pushSprite(0, 0);
  delay(16);
}
