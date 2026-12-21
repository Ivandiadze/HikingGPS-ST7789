#pragma once
constexpr int SDA_PIN=4,SCL_PIN=5,GPS_RX=6,MODE_PIN=1,ACTION_PIN=3,BAT_PIN=0;
constexpr int BAUD=9600, LIMIT=4096, DEBOUNCE=30, DOUBLE_MS=300, HOLD=800;
constexpr unsigned SAVE_MS=60000, FIX_MS=2600, STEP_MS=15000;
constexpr float STEP_M=10, MIN_SPEED=.55, MAX_SPEED=6, RADIUS=10, HOME_M=15;
constexpr float QNH=101325, BAT_GAIN=2, DECLINATION=0;
// Enclosed HW-290. Signed native channels in case order: antenna, ACT side, screen.
constexpr int AXIS[]={1,-2,-3}, MAG_AXIS[]={2,1,-3};
// Native MPU6050 endpoints in g, measured on opposite faces of this unit.
constexpr float ACC_MIN[]={-.96295f,-1.02754f,-1.19853f};
constexpr float ACC_MAX[]={1.05274f,.99321f,.84483f};
constexpr float ALT_STEP=3, FILTER_SEC=7;

// Factory ZJY-IPS130-V2.0. Dedicated write-only SPI, no CS pin. Leave BLK open.
// GPIO20/21 reuse UART0. USB CDC and the receiver on UART1 remain separate.
constexpr int TFT_SCLK=7,TFT_MOSI=10,TFT_DC=20,TFT_RST=21,TFT_CS=-1,TFT_BL=-1;
constexpr int TFT_ROTATION=2,TFT_X_OFFSET=0,TFT_Y_OFFSET=0;
constexpr unsigned TFT_HZ=20000000; // Pixel transfers after controller initialization.
static_assert(TFT_CS==-1 && TFT_BL==-1,"Factory panel has no CS and uses default backlight");
static_assert(TFT_RST!=TFT_DC && TFT_RST!=TFT_SCLK && TFT_RST!=TFT_MOSI,"RES needs its own pin");
