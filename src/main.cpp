#include <M5Unified.h>
#include <driver/rmt.h>
constexpr gpio_num_t IR = GPIO_NUM_19;
constexpr rmt_channel_t CH = RMT_CHANNEL_0;
uint32_t shots=0;
bool irReady=false;
void screen(const char* status) {
 M5.Display.fillScreen(TFT_BLACK);
 M5.Display.setTextColor(TFT_WHITE);
 M5.Display.setTextSize(2);
 M5.Display.setCursor(8,8); M5.Display.println("M5 Remote Shutter");
 M5.Display.setCursor(8,35); M5.Display.printf("Battery: %d%%", M5.Power.getBatteryLevel());
 M5.Display.setCursor(8,60); M5.Display.printf("Triggers: %lu",(unsigned long)shots);
 M5.Display.setCursor(8,85); M5.Display.println(status);
 M5.Display.setTextSize(1);
 M5.Display.setCursor(8,115); M5.Display.print("A: Instant   B: 2 sec delay");
}
void shoot(bool delayed) {
 if(!irReady) return;
 rmt_item32_t pulse[2]={};
 pulse[0].level0=1; pulse[0].duration0=488;
 pulse[0].level1=0; pulse[0].duration1=delayed?27800:7330;
 pulse[1].level0=1; pulse[1].duration0=488;
 pulse[1].level1=0; pulse[1].duration1=1;
 if(rmt_write_items(CH,pulse,2,true)==ESP_OK) { shots++; screen("IR SENT"); }
 else screen("IR ERROR");
}
void setup(){
 auto cfg=M5.config(); M5.begin(cfg);
 M5.Display.setRotation(1);
 rmt_config_t c=RMT_DEFAULT_CONFIG_TX(IR,CH);
 c.clk_div=80;
 c.tx_config.carrier_en=true;
 c.tx_config.carrier_freq_hz=32700;
 c.tx_config.carrier_duty_percent=50;
 c.tx_config.carrier_level=RMT_CARRIER_LEVEL_HIGH;
 c.tx_config.idle_level=RMT_IDLE_LEVEL_LOW;
 irReady=rmt_config(&c)==ESP_OK && rmt_driver_install(CH,0,0)==ESP_OK;
 screen(irReady?"READY":"IR ERROR");
}
void loop(){
 M5.update();
 if(M5.BtnA.wasPressed()) shoot(false);
 if(M5.BtnB.wasPressed()) shoot(true);
 delay(10);
}
