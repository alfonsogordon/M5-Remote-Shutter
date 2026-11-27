#include <M5Unified.h>
#include <driver/rmt.h>
constexpr gpio_num_t IR = GPIO_NUM_19;
constexpr rmt_channel_t CH = RMT_CHANNEL_0;
uint32_t shots=0, deadline=0, lastBattery=0;
bool irReady=false, counting=false;
int shown=-1;
M5Canvas canvas(&M5.Display);
void screen(int seconds=0) {
 canvas.fillScreen(TFT_BLACK);
 canvas.setTextDatum(middle_center);
 canvas.setTextColor(0xBDF7);
 canvas.setFont(&fonts::FreeSans9pt7b);
 canvas.drawString("REMOTE",67,24);
 canvas.drawFastHLine(24,43,87,0x4208);
 canvas.setTextColor(TFT_WHITE);
 canvas.setFont(&fonts::FreeSansBold24pt7b);
 String number=String(seconds?uint32_t(seconds):shots);
 if(number.length()>4) canvas.setFont(&fonts::FreeSansBold12pt7b);
 else if(number.length()>2) canvas.setFont(&fonts::FreeSansBold18pt7b);
 canvas.drawString(number,67,111);
 canvas.setFont(&fonts::FreeSans9pt7b);
 canvas.setTextColor(0xBDF7);
 canvas.drawString(!irReady?"IR ERROR":seconds?"SECONDS":"CLICKS",67,151);
 canvas.drawFastHLine(24,188,87,0x4208);
 canvas.setTextColor(TFT_WHITE);
 canvas.setFont(&fonts::FreeSans12pt7b);
 canvas.drawString(String(M5.Power.getBatteryLevel())+"%",67,212);
 canvas.pushSprite(0,0);
 lastBattery=millis();
}
void shoot() {
 if(!irReady) return;
 rmt_item32_t pulse[2]={};
 pulse[0].level0=1; pulse[0].duration0=488;
 pulse[0].level1=0; pulse[0].duration1=7330;
 pulse[1].level0=1; pulse[1].duration0=488;
 pulse[1].level1=0; pulse[1].duration1=1;
 if(rmt_write_items(CH,pulse,2,true)==ESP_OK) shots++;
 else irReady=false;
 screen();
}
void setup(){
 auto cfg=M5.config(); M5.begin(cfg);
 M5.Display.setRotation(0);
 canvas.setColorDepth(16);
 canvas.createSprite(135,240);
 rmt_config_t c=RMT_DEFAULT_CONFIG_TX(IR,CH);
 c.clk_div=80;
 c.tx_config.carrier_en=true;
 c.tx_config.carrier_freq_hz=32700;
 c.tx_config.carrier_duty_percent=50;
 c.tx_config.carrier_level=RMT_CARRIER_LEVEL_HIGH;
 c.tx_config.idle_level=RMT_IDLE_LEVEL_LOW;
 irReady=rmt_config(&c)==ESP_OK && rmt_driver_install(CH,0,0)==ESP_OK;
 screen();
}
void loop(){
 M5.update();
 if(M5.BtnA.wasPressed()){ counting=false; shoot(); }
 else if(M5.BtnB.wasPressed() && irReady && !counting){
  counting=true; deadline=millis()+2000; shown=2; screen(2);
 }
 if(counting){
  int32_t remaining=int32_t(deadline-millis());
  if(remaining<=0){counting=false;shoot();}
  else {int seconds=(remaining+999)/1000;if(seconds!=shown){shown=seconds;screen(seconds);}}
 }else if(millis()-lastBattery>=15000)screen();
 delay(5);
}
