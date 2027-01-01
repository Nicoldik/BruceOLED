#include "core/display.h" // drawStatusBar(), requestCompactMenuRedraw()
#include "core/powerSave.h"
#include "core/utils.h"
#include "core/menu_items/compact_icons.h"
#include "core/main_menu.h"
#include "ok_button.h"
#include <Wire.h>
#include <driver/rtc_io.h>
#include <interface.h>

// ─────────────────────────────────────────────────────────────────────────────
// Flipper Zero–style main menu for 128×64 SH1106
//
// Layout (3 rows visible, row 1 = selected):
//   Row 0 (prev):  icon @ x=4, y= 3  label @ x=22, y=13
//   Row 1 (sel):   icon @ x=4, y=25  label @ x=22, y=35  + selection frame
//   Row 2 (next):  icon @ x=4, y=47  label @ x=22, y=57
//   Scrollbar: rightmost 3 px
//   Icon size: 14 px
// ─────────────────────────────────────────────────────────────────────────────

// Draw the asymmetric Flipper selection frame around the middle row.
// Matches elements_frame(canvas, 0, 21, 123, 21) from menu.c exactly.
static void drawFlipperFrame() {
    const uint16_t c = bruceConfig.priColor;
    // top line
    tft.drawFastHLine(2,  21, 121, c);
    // left edge
    tft.drawFastVLine(0,  23,  18, c);
    // corner dot
    tft.drawPixel(1, 22, c);
    // right inner edge
    tft.drawFastVLine(122, 22, 19, c);
    // right outer edge
    tft.drawFastVLine(123, 23, 18, c);
    // bottom inner line
    tft.drawFastHLine(1,  42, 122, c);
    // bottom outer line (shifted 1 px)
    tft.drawFastHLine(2,  43, 122, c);
}

// Draw one icon at (x,y) with top-left anchor, size 14.
static void drawMenuIcon(CompactMenuIcon icon, int x, int y, uint16_t fg, uint16_t bg) {
    // compact_icons uses center-based coords; offset by half icon size
    drawCompactMenuIcon(icon, x + 7, y + 7, fg, bg, 14);
}

// Draw 3-row Flipper menu for the given list of items and current index.
static void drawFlipperMenu(
    const std::vector<MenuItemInterface *> &items,
    int index)
{
    if (items.empty()) return;

    const int n   = static_cast<int>(items.size());
    const uint16_t fg = bruceConfig.priColor;
    const uint16_t bg = bruceConfig.bgColor;

    tft.fillRect(0, 0, tftWidth, tftHeight, bg);

    // Row positions: icon y, label baseline y
    struct Row { int iy; int ty; bool selected; };
    const Row rows[3] = {
        {  3, 13, false },  // prev
        { 25, 35, true  },  // selected
        { 47, 57, false },  // next
    };

    for (int slot = 0; slot < 3; ++slot) {
        // prev = index-1, selected = index, next = index+1 (wrap)
        int itemIdx = ((index - 1 + slot) % n + n) % n;
        MenuItemInterface *item = items[itemIdx];
        const Row &r = rows[slot];

        // icon
        drawMenuIcon(item->getCompactIcon(), 4, r.iy, fg, bg);

        // label — truncate to fit (128 - 22 - 3 scrollbar = 103 px / 6px per char ≈ 17 chars)
        tft.setTextSize(1);
        tft.setTextColor(fg, bg);
        tft.setTextDatum(TL_DATUM);
        String name = item->getName();
        if (name.length() > 17) name = name.substring(0, 17);
        tft.drawString(name, 22, r.ty - 7, 1);
    }

    // Selection frame around middle row
    drawFlipperFrame();

    // Scrollbar (3 px wide, right edge)
    // Dot line
    for (int y = 0; y < tftHeight; y += 2)
        tft.drawPixel(126, y, fg);
    // Position indicator: 3 px wide block, height proportional
    const int barH = max(4, tftHeight / n);
    const int barY = (tftHeight - barH) * index / max(1, n - 1);
    tft.fillRect(125, barY, 3, barH, fg);
}

// Override the global drawCompactMainGrid — only this board links this file,
// so the weak symbol in main_menu.cpp is replaced without touching shared code.
void drawCompactMainGrid(MenuItemInterface *hovered) {
    const auto &items = mainMenu.visibleItems();
    int index = 0;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        if (items[i] == hovered) { index = i; break; }
    }
    drawFlipperMenu(items, index);
}

/***************************************************************************************
** Function name: _setup_gpio()
** Description:   Initial hardware setup called before tft.init()
***************************************************************************************/
void _setup_gpio() {
    // Start I2C: shared bus for OLED (0x3C) + PN532 (0x24) + Si5351 (0x60)
    Wire.begin(GROVE_SDA, GROVE_SCL);
    // Fast-mode I2C (400kHz): speeds up OLED rendering. All devices on the
    // bus (SH1106, PN532, Si5351) support 400kHz.
    Wire.setClock(400000);

    // Hold SPI chip-select pins high to avoid bus contention
#ifdef USE_CC1101_VIA_SPI
    pinMode(CC1101_SS_PIN, OUTPUT);
    digitalWrite(CC1101_SS_PIN, HIGH);
#endif
    pinMode(NRF24_SS_PIN, OUTPUT);
    digitalWrite(NRF24_SS_PIN, HIGH);
#ifdef NRF24_2_SS_PIN
    // Radio 2 shares MISO: a floating/LOW CSN can corrupt radio 1's first probe.
    pinMode(NRF24_2_SS_PIN, OUTPUT);
    digitalWrite(NRF24_2_SS_PIN, HIGH);
#endif
    pinMode(NRF24_CE_PIN, OUTPUT);
    digitalWrite(NRF24_CE_PIN, LOW);
#ifdef NRF24_2_CE_PIN
    pinMode(NRF24_2_CE_PIN, OUTPUT);
    digitalWrite(NRF24_2_CE_PIN, LOW);
#endif
    pinMode(SDCARD_CS, OUTPUT);
    digitalWrite(SDCARD_CS, HIGH);

    // EXT0 wake-up leaves UP in RTC mode; return it to the digital GPIO driver.
    rtc_gpio_deinit(static_cast<gpio_num_t>(UP_BTN));
    // Buttons: active-LOW, internal pull-up
    pinMode(SEL_BTN, INPUT_PULLUP);
    pinMode(UP_BTN,  INPUT_PULLUP);
    pinMode(DW_BTN,  INPUT_PULLUP);
    pinMode(L_BTN,   INPUT_PULLUP);
    pinMode(R_BTN,   INPUT_PULLUP);
    pinMode(ESC_BTN, INPUT_PULLUP);

#ifdef USE_CC1101_VIA_SPI
    bruceConfigPins.rfModule = CC1101_SPI_MODULE;
#endif
    bruceConfigPins.irRx     = RXLED;
}

/***************************************************************************************
** Function name: getBattery()
** Description:   Читает напряжение батарейки через делитель 10кОм/10кОм на GPIO1.
**                Делитель даёт Vadc = Vbat / 2. ESP32-S3 ADC: 0–3.3В → 0–4095.
**                Li-ion: 4.2В = 100%, 3.0В = 0%.
***************************************************************************************/
int getBattery() {
    // Усредняем 8 замеров для стабильности
    long sum = 0;
    for (int i = 0; i < 8; i++) sum += analogRead(1);
    const int raw = sum / 8;

    // raw → напряжение на пине (мВ): 3300мВ / 4095
    const int vpin_mv = (raw * 3300) / 4095;

    // Восстанавливаем реальное напряжение батарейки (делитель x2)
    const int vbat_mv = vpin_mv * 2;

    // Li-ion: 4200мВ = 100%, 3000мВ = 0%
    int pct = (vbat_mv - 3000) * 100 / (4200 - 3000);
    if (pct > 100) pct = 100;
    if (pct < 0)   pct = 0;
    return pct;
}

/***************************************************************************************
** Function name: isCharging()
***************************************************************************************/
bool isCharging() { return false; }

/***************************************************************************************
** Function name: _setBrightness()
** Description:   OLED has no built-in brightness control
***************************************************************************************/
void _setBrightness(uint8_t brightval) { (void)brightval; }

/***************************************************************************************
** Function name: InputHandler()
** Description:   6 buttons: UP, DOWN, LEFT, RIGHT, OK(SEL), BACK(ESC)
**                Active-LOW - all buttons wired to GND, internal pull-up enabled
**                Tap OK to select; hold OK for 800 ms to go back once.
***************************************************************************************/
void InputHandler(void) {
    static unsigned long tm = 0;
    static OkButtonGesture ok;
    static bool okWasDown = false;
    static bool suppressOk = false;
    const uint32_t now = millis();

    const auto action = ok.update(digitalRead(SEL_BTN) == BTN_ACT, now);
    if (ok.pressed() && !okWasDown) suppressOk = wakeUpScreen();
    okWasDown = ok.pressed();
    if (action != OkButtonGesture::Action::None && !suppressOk && !wakeUpScreen()) {
        AnyKeyPress = true;
        if (action == OkButtonGesture::Action::Back) EscPress = true;
        else SelPress = true;
    }
    if (!ok.pressed()) suppressOk = false;

    bool _up  = digitalRead(UP_BTN)  == BTN_ACT;
    bool _dn  = digitalRead(DW_BTN)  == BTN_ACT;
    bool _l   = digitalRead(L_BTN)   == BTN_ACT;
    bool _r   = digitalRead(R_BTN)   == BTN_ACT;
    bool _esc = digitalRead(ESC_BTN) == BTN_ACT;

    if (!(_up || _dn || _l || _r || _esc)) return;
    if (now - tm < 150 && !LongPress) return;

    tm = now;
    if (wakeUpScreen()) return;

    AnyKeyPress = true;

    // UP/DOWN → PrevPress/NextPress (движение по одному пункту в Flipper-списке и в подменю).
    // UpPress/DownPress оставляем только для PrevPagePress/NextPagePress (листание страниц).
    if (_up)  { PrevPress = true; PrevPagePress = true; }
    if (_dn)  { NextPress = true; NextPagePress = true; }
    if (_l)   { PrevPress = true; }
    if (_r)   { NextPress = true; }
    if (_esc) { EscPress  = true; }
}

/***************************************************************************************
** Function name: powerOff()
** Description:   Deep sleep, wake up with the UP button (RTC GPIO).
***************************************************************************************/
void powerOff() {
    const gpio_num_t wakePin = static_cast<gpio_num_t>(UP_BTN);
    // The OLED keeps its last frame while the ESP32 sleeps, so blank it first.
    tft.fillScreen(TFT_BLACK);
    // Going to sleep with UP held would wake the chip again immediately.
    while (digitalRead(UP_BTN) == BTN_ACT) delay(10);
    if (esp_sleep_enable_ext0_wakeup(wakePin, 0) != ESP_OK) {
        Serial.printf("powerOff: UP (GPIO%d) cannot be set as wake-up pin\n", UP_BTN);
        requestCompactMenuRedraw();
        return;
    }
    // Keep UP pulled high in deep sleep; the button pulls it low to wake.
    rtc_gpio_pullup_en(wakePin);
    rtc_gpio_pulldown_dis(wakePin);
    esp_deep_sleep_start();
}

/***************************************************************************************
** Function name: checkReboot()
** Description:   Holding OK + BACK together for 3 seconds powers the device off
**                (deep sleep). Press UP to wake it again.
***************************************************************************************/
void checkReboot() {
    if (digitalRead(SEL_BTN) != BTN_ACT || digitalRead(ESC_BTN) != BTN_ACT) return;

    uint32_t holdStart = millis();
    int countDown = 0;

    while (digitalRead(SEL_BTN) == BTN_ACT && digitalRead(ESC_BTN) == BTN_ACT) {
        uint32_t elapsed = millis() - holdStart;
        if (elapsed > 500) {
            int step = elapsed / 1000 + 1;
            if (step != countDown) {
                countDown = step;
                tft.setTextSize(1);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.drawCentreString("OFF IN " + String(4 - countDown) + "...", tftWidth / 2, 10, 1);
            }
        }
        if (elapsed >= 3000) {
            tft.fillScreen(bruceConfig.bgColor);
            while (digitalRead(SEL_BTN) == BTN_ACT || digitalRead(ESC_BTN) == BTN_ACT) delay(10);
            delay(100);
            powerOff();
            return;
        }
        delay(20);
    }
    // Clear the countdown text if the buttons were released
    if (countDown > 0) {
        tft.fillRect(0, 5, tftWidth, 18, bruceConfig.bgColor);
        drawStatusBar();
#if defined(UI_COMPACT) && UI_COMPACT
        // The cleared strip also covers the top of the menu icon; redraw the whole menu.
        requestCompactMenuRedraw();
#endif
    }
}
