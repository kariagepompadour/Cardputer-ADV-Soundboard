#ifndef SB_USB_ONLY
#include <WiFi.h>
#endif
#include <Preferences.h>
#include <esp_sntp.h>
#include <M5Cardputer.h>
#include "sound_pack.h"
static_assert(TOTAL_SOUNDS==36,"Export all 36 slots with Studio v8.1 or later");
#include "opening.h"

// ==========================================
// Cardputer ADV Soundboard (v8.1.7)
// ==========================================
static constexpr int SCREEN_W   = 240;
static constexpr int SCREEN_H   = 135;
static constexpr int GRID_SIZE  = 16;
static constexpr int DRAW_SCALE = 4;

LGFX_Sprite canvas(&M5Cardputer.Display);

const uint16_t PALETTE[8] = {
  TFT_BLACK, // 0: Transparent / Black
  0x2104,    // 1: Dark Gray
  TFT_WHITE, // 2: White
  0xF800,    // 3: Red
  0x03DF,    // 4: Blue
  0xFFE0,    // 5: Yellow
  0xA280,    // 6: Brown
  0x07E0     // 7: Green
};

// Physical 4-row staggered layout:
// Row 0: [1] [2] [3] [4] [5] [6] [7] [8] [9] [0]  (offset 0)
// Row 1: [Q] [W] [E] [R] [T] [Y] [U] [I] [O] [P]  (offset 0)
// Row 2:     [A] [S] [D] [F] [G] [H] [J] [K] [L]  (offset 1: A under W)
// Row 3:         [Z] [X] [C] [V] [B] [N] [M]      (offset 2: Z under S)
const char* KEY_ROWS[4]   = { "1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm" };
const int   ROW_OFFSET[4] = { 0, 0, 1, 2 };

bool overview = true;
uint32_t lastKeyTime = 0;
int currentIndex = 0;
int volumeLevel  = 4;
bool isPlaying   = false;
bool langJP      = false;
uint32_t playStartTime = 0;

void drawSprite16(LGFX_Sprite &dst, const SoundItem &item, int cx, int cy, bool playing, int frame) {
  int ox = cx - (GRID_SIZE * DRAW_SCALE) / 2;
  int oy = cy - (GRID_SIZE * DRAW_SCALE) / 2;
  if (playing && (frame % 2 == 1)) oy -= 3;

  // Animate only while playing; show static IDLE sprite when waiting
  bool usePlayFrame = playing ? (frame % 2 == 0) : false;
  const uint8_t* grid = usePlayFrame ? item.spritePlay : item.spriteIdle;

  for (int y = 0; y < GRID_SIZE; y++) {
    for (int x = 0; x < GRID_SIZE; x++) {
      uint8_t colIdx = pgm_read_byte(&grid[y * GRID_SIZE + x]);
      if (colIdx > 0 && colIdx < 8) {
        dst.fillRect(ox + x * DRAW_SCALE, oy + y * DRAW_SCALE, DRAW_SCALE, DRAW_SCALE, PALETTE[colIdx]);
      }
    }
  }
}

void navigationCue() {
  // Quiet cursor cue: 16/127 peak (-18 dB), same pitch and duration.
  // Static storage keeps the samples valid during asynchronous playback.
  static constexpr uint8_t cursorWave[] = {
    134,139,143,144,143,139,134,128,122,117,113,112,113,117,122,128
  };
  M5Cardputer.Speaker.tone(1200, 15, -1, true, cursorWave, sizeof(cursorWave));
}

void selectSound(int newIdx, bool cue) {
  if (TOTAL_SOUNDS <= 0) return;
  if (newIdx < 0) newIdx = TOTAL_SOUNDS - 1;
  if (newIdx >= TOTAL_SOUNDS) newIdx = 0;
  overview = true;
  currentIndex = newIdx;
  isPlaying = false;
  M5Cardputer.Speaker.stop();
  if (cue) navigationCue();
}

int findSoundByKey(char k) {
  for (int i = 0; i < TOTAL_SOUNDS; i++) {
    if (SOUND_LIST[i].shortcutKey == k) return i;
  }
  return -1;
}

// Follow the physical key positions even when the pack omits empty slots.
void moveCursor(int dx, int dy, bool cue) {
  if (!TOTAL_SOUNDS) return;
  overview = true;
  isPlaying = false;
  M5Cardputer.Speaker.stop();
  for (int r=0; r<4; ++r) {
    const char *pos = strchr(KEY_ROWS[r], SOUND_LIST[currentIndex].shortcutKey);
    if (!pos) continue;
    int col = int(pos - KEY_ROWS[r]) + ROW_OFFSET[r];
    for (int step=1; step<=(dx ? 10 : 4); ++step) {
      int row = (r + dy*step + 4) % 4;
      int target = (col + dx*step + 10) % 10;
      int best = -1, distance = 11;
      for (int k=0; KEY_ROWS[row][k]; ++k) {
        int delta = abs(k + ROW_OFFSET[row] - target);
        if ((dx && delta) || delta >= distance) continue;
        int idx = findSoundByKey(KEY_ROWS[row][k]);
        if (idx >= 0) { best = idx; distance = delta; }
      }
      if (best >= 0) { selectSound(best, cue); return; }
    }
    return;
  }
}

void drawOverview() {
  canvas.setTextSize(1);
  for (int row=0; row<4; ++row) {
    for (int k=0; KEY_ROWS[row][k]; ++k) {
      const char key = KEY_ROWS[row][k];
      const int i = findSoundByKey(key);
      const int x = 4 + 24*(k + ROW_OFFSET[row]);
      const int y = 19 + 29*row;
      const bool selected = i == currentIndex;
      if (selected) {
        canvas.fillRoundRect(x-3,y-2,22,28,3,TFT_CYAN);
        canvas.fillRect(x-1,y-1,18,18,TFT_BLACK);
      } else {
        canvas.drawRoundRect(x-3,y-2,22,28,3,i<0 ? 0x18E3 : 0x39E7);
      }
      if (i<0) {
        canvas.setCursor(x+5,y+4);
        canvas.setTextColor(0x528A);
        canvas.print("-");
      } else {
        const uint8_t *pixels = SOUND_LIST[i].spriteIdle;
        for (int n=0; n<256; ++n) {
          uint8_t color = pgm_read_byte(pixels+n);
          if (color && color<8) canvas.drawPixel(x+n%16,y+n/16,PALETTE[color]);
        }
      }
      canvas.setCursor(x+5,y+18);
      canvas.setTextColor(selected ? TFT_BLACK : (i<0 ? 0x528A : TFT_WHITE));
      canvas.printf("%c",toupper(key));
    }
  }
}

void triggerPlay() {
  if (TOTAL_SOUNDS <= 0) return;
  const SoundItem &item = SOUND_LIST[currentIndex];
  overview = false;
  isPlaying = true;
  playStartTime = millis();
  M5Cardputer.Speaker.stop();

  if (item.wavData != nullptr && item.wavLen > 0) {
    M5Cardputer.Speaker.playWav(item.wavData, item.wavLen);

  }
}

int codeProgress=0;
void renderUI() {
  if (TOTAL_SOUNDS <= 0) return;
  const SoundItem &item = SOUND_LIST[currentIndex];
  uint16_t interval = (item.animIntervalMs > 20) ? item.animIntervalMs : 130;
  int frame = (millis() - playStartTime) / interval;

  if (isPlaying && !M5Cardputer.Speaker.isPlaying() && (millis() - playStartTime > 300)) {
    isPlaying = false;
  }

  // Solid black background (no flicker)
  canvas.fillSprite(TFT_BLACK);

  canvas.fillRect(0, 0, SCREEN_W, overview ? 16 : 20, 0x2104);
  canvas.setTextColor(TFT_CYAN);
  canvas.setTextSize(1);
  canvas.setCursor(6, 6);
  canvas.printf("[%c]", toupper(item.shortcutKey));

  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(30, 6);
  canvas.print(langJP ? item.labelJP : item.labelEN);

  canvas.setCursor(176, 6);
  canvas.print("VOL:");
  for (int v = 1; v <= 5; v++) {
    canvas.fillRect(198 + (v * 6), 5, 4, 10, (v <= volumeLevel) ? TFT_GREEN : 0x4208);
  }

  if (overview) {
    drawOverview();
    if(codeProgress<2){
      canvas.fillRect(164,0,37,16,0x2104);
      canvas.setCursor(176,6);canvas.setTextColor(TFT_CYAN);canvas.print("TAB");
    }
    if(codeProgress>=2){
      canvas.fillRect(171,0,69,16,0x2104);
      canvas.setCursor(175,5); canvas.setTextColor(TFT_YELLOW);
      canvas.printf("%d/10",codeProgress);
    }
    canvas.pushSprite(0, 0);
    return;
  }

  canvas.setTextColor(0x7BEF);
  canvas.setTextSize(2);
  canvas.setCursor(10, 60);
  canvas.print("<");
  canvas.setCursor(SCREEN_W - 22, 60);
  canvas.print(">");

  canvas.setTextSize(1);
  canvas.setCursor(8, 28);
  canvas.setTextColor(0x7BEF);
  canvas.printf("Fn+-:%s  ESC:%s", langJP ? "JP" : "EN", langJP ? "ICHIRAN" : "GRID");

  canvas.setCursor(172, 28);
  canvas.setCursor(158,34);canvas.print("TAB: CLOCK");

  drawSprite16(canvas, item, SCREEN_W / 2, 68, isPlaying, frame);

  canvas.fillRect(0, SCREEN_H - 20, SCREEN_W, 20, isPlaying ? 0x8000 : 0x18E3);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(8, SCREEN_H - 14);
  if (isPlaying) {
    canvas.print(langJP ? "    >>> OTO GA NARU YO! <<<" : "    >>> PLAYING SOUND! <<<");
  } else {
    canvas.print(langJP ? "NARASU: ONAJI KEY / SPACE / OK" : "PLAY: SAME KEY / SPACE / OK");
  }

  canvas.pushSprite(0, 0);
}

// Ignore keys held through power-on. Consume the entire first key press.
enum class BootStage { WaitIdle, Title, WaitRelease, Ready };
BootStage bootStage = BootStage::WaitIdle;

static constexpr char FW_VERSION[] = "8.1.7";
static constexpr int ART_HEIGHT = 124;
void showOpening() {
  static_assert(sizeof(openingPixels)/sizeof(openingPixels[0]) == SCREEN_W*ART_HEIGHT, "Opening size");
  for (int y=0; y<ART_HEIGHT; ++y)
    for (int x=0; x<SCREEN_W; ++x)
      canvas.drawPixel(x, y, uint16_t(pgm_read_word(openingPixels + y*SCREEN_W + x)));
  // Keep version and start prompt separate from the artwork.
  canvas.fillRect(0, ART_HEIGHT, SCREEN_W, SCREEN_H-ART_HEIGHT, 0x0863);
  canvas.setTextSize(1);
  canvas.setTextColor(0xFEE8);
  canvas.setCursor(4, 126);
  canvas.print("PRESS ANY KEY TO START");
  canvas.setTextColor(0x7FFF);
  canvas.setCursor(SCREEN_W - 4 - 6 * sizeof(FW_VERSION), 126);
  canvas.printf("v%s", FW_VERSION);
  canvas.pushSprite(0, 0);
}

bool handleOpening(bool pressed, uint32_t now) {
  switch (bootStage) {
    case BootStage::WaitIdle:
      if (!pressed) bootStage = BootStage::Title;
      break;
    case BootStage::Title:
      if (pressed) {
        currentIndex = 0;
        overview = true;
        lastKeyTime = now;
        bootStage = BootStage::WaitRelease;
        renderUI();
      }
      break;
    case BootStage::WaitRelease:
      if (!pressed) {
        lastKeyTime = now;
        bootStage = BootStage::Ready;
      }
      break;
    case BootStage::Ready: return false;
  }
  return true;
}

#include "reels.h"
void directKey(int idx, bool wake) {
  if (!wake && !overview && idx == currentIndex) {
    triggerPlay();
    return;
  }
  selectSound(idx, false);
  overview = false;
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);

  M5Cardputer.Display.setRotation(0);
  M5Cardputer.Display.setBrightness(128);
  canvas.createSprite(SCREEN_W, SCREEN_H);

  auto spk_cfg = M5Cardputer.Speaker.config();
  M5Cardputer.Speaker.config(spk_cfg);
  M5Cardputer.Speaker.begin();
  M5Cardputer.Speaker.setVolume(volumeLevel * 45);

  showOpening();
  Reels::begin();
}

void loop() {
  M5Cardputer.update();
  Reels::usbClock(millis());
  if(!Reels::fever) Reels::tick(millis());

  const bool changed = M5Cardputer.Keyboard.isChange();
  const bool pressed = M5Cardputer.Keyboard.isPressed() != 0;
  if (handleOpening(pressed, millis())) { delay(10); return; }
  const auto &status = M5Cardputer.Keyboard.keysState();
  // The ADV top-left key is mapped to grave/tilde by M5Cardputer.
  bool esc = false;
  for (auto c : status.word) if (c == 27 || c == 96 || c == '~') esc = true;
  for (auto hid : status.hid_keys) if (hid == 0x29 || hid == 0x35) esc = true;
  const uint32_t now = millis();
  char typed=0;
  for(auto c:status.word)if(c>=32&&c<=126)typed=c;
  static uint64_t heldSlots = 0;
  static bool heldPlay = false;
  static char heldArrow = 0;
  char arrow = 0;
  for (auto hid : status.hid_keys) {
    if (hid == 0x50) arrow = ',';
    if (hid == 0x4F) arrow = '/';
    if (hid == 0x52) arrow = ';';
    if (hid == 0x51) arrow = '.';
  }
  if (!arrow && typed && strchr(",/;.", typed)) arrow = typed;
  if(Reels::slotInput(status.enter||typed==' ',esc||status.tab,now)){
    heldPlay=status.enter||typed==' ';delay(2);return;
  }
  if(Reels::fever){
    const uint32_t elapsed=now-Reels::began;
    if(elapsed>=Reels::finishTime && Reels::sounded && !M5Cardputer.Speaker.isPlaying()){
      Reels::fever=false;
      M5Cardputer.Speaker.stop();isPlaying=false;
      overview=true;lastKeyTime=now;
      Reels::go(Reels::base?Reels::Clock:Reels::Board);
      Reels::blocked=pressed;
      if(!Reels::base)renderUI();
    }else{
      if(Reels::countCue(elapsed))navigationCue();
      if(elapsed>=Reels::hitTime&&!Reels::sounded){
        Reels::sounded=true;
        const auto &sound=SOUND_LIST[Reels::winner];
        if(sound.wavData&&sound.wavLen)M5Cardputer.Speaker.playWav(sound.wavData,sound.wavLen,3);
      }
      Reels::draw(Reels::base+esp_timer_get_time()/1000+int64_t(Reels::offset)*60000,elapsed);
      canvas.pushSprite(0,0);
    }
    delay(15);return;
  }
  const bool wake = Reels::page == Reels::Clock && pressed && !Reels::blocked && !status.tab;
  if(Reels::page!=Reels::Board || esc || status.tab || status.enter || status.del){
    Reels::code.pos=codeProgress=0;Reels::code.previous=0;
  }
  // Consume the entire wake press, including HID-only arrows.
  if (wake && (arrow || typed || esc || status.enter || status.del)) {
    if(arrow){bool skip;Reels::code.scan(M5Cardputer.Keyboard,now,skip);}
    Reels::go(Reels::Board);
    Reels::blocked = true;
    lastKeyTime = now;
    if (esc) { overview = true; navigationCue(); }
    else if (arrow) moveCursor((arrow=='/')-(arrow==','), (arrow=='.')-(arrow==';'), false);
    else if (status.enter || typed==' ') overview = false;
    else if (isalnum((unsigned char)typed)) {
      int idx = findSoundByKey(tolower((unsigned char)typed));
      if (idx >= 0) directKey(idx, true);
    }
    renderUI();
    delay(8);
    return;
  }
  if (changed || pressed) lastKeyTime = now;
  const auto priorPage = Reels::page;
  if(Reels::handle(pressed,status.tab,status.enter,status.del,esc,typed,now)){
    if (pressed && (status.tab || esc) && priorPage != Reels::page) navigationCue();
    heldSlots = 0;
    heldPlay = false;
    heldArrow = 0;
    delay(8);return;
  }
  // With no automatic clock, restore the original silent grid timeout.
  if (overview && !(Reels::code.pos>=2 && uint32_t(now-Reels::code.last)<=8000) && !pressed && (!Reels::base || !Reels::enabled)
      && uint32_t(now - lastKeyTime) >= 3000U) {
    overview = false;
  }
  const bool newArrow = pressed && arrow && arrow != heldArrow;
  heldArrow = pressed ? arrow : 0;
  if (pressed && esc && !overview) {
    overview = true;
    navigationCue();
  }
  uint64_t slots = 0;
  bool play = pressed && status.enter;
  if (pressed) {
    for (auto c : status.word) {
      if (c == ' ') play = true;
      if (!isalnum((unsigned char)c)) continue;
      const int idx = findSoundByKey(tolower((unsigned char)c));
      if (idx >= 0 && idx < 64) slots |= 1ULL << idx;
    }
  }
  const uint64_t newSlots = slots & ~heldSlots;
  const bool newPlay = play && !heldPlay;
  heldSlots = slots;
  heldPlay = play;
  if (newSlots || newPlay) lastKeyTime = now;
  bool consume=false;
  const bool hit=Reels::code.scan(M5Cardputer.Keyboard,now,consume);
  codeProgress=Reels::code.pos;
  if(hit){
      M5Cardputer.Speaker.stop();isPlaying=false;
      Reels::winner=random(TOTAL_SOUNDS);
      Reels::began=now;Reels::fever=true;Reels::sounded=false;Reels::lastCue=0;
      heldArrow=0;heldSlots=0;heldPlay=false;
      return;
    }
  if(consume){renderUI();delay(3);return;}
  if ((changed || newSlots || newPlay || newArrow) && pressed && !esc) {

    if (play) {
      if (newPlay) triggerPlay();
    } else {
      if (arrow) {
        if (newArrow) moveCursor((arrow=='/')-(arrow==','), (arrow=='.')-(arrow==';'), true);
      } else {
        for (auto c : status.word) {
          char lowerC = tolower(c);
          if (status.fn && c == '-') {
            langJP = !langJP;
            M5Cardputer.Speaker.tone(1500, 15);
          } else if (c == '+' || c == '=') {
            volumeLevel = min(5, volumeLevel + 1);
            M5Cardputer.Speaker.setVolume(volumeLevel * 45);
          } else if (c == '-' || c == '_') {
            volumeLevel = max(1, volumeLevel - 1);
            M5Cardputer.Speaker.setVolume(volumeLevel * 45);
          } else if (isalnum(lowerC)) {
            int targetIdx = findSoundByKey(lowerC);
            if (targetIdx >= 0 && targetIdx < 64 && (newSlots & (1ULL << targetIdx))) {
              directKey(targetIdx, false);
              }
          }
        }
      }
    }
  }

  static bool gridPainted=false;
  static uint32_t refresh=0;
  if(!overview || !gridPainted || changed || newArrow || newSlots || newPlay || uint32_t(now-refresh)>=80){
    renderUI();refresh=now;gridPainted=overview;
  }
  delay(overview?3:20);
}
