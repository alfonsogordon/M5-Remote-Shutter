#include <M5Unified.h>
#include <driver/rmt.h>
#ifndef KITTY_MODE
#define KITTY_MODE 1
#endif
constexpr gpio_num_t IR = GPIO_NUM_19;
constexpr rmt_channel_t CH = RMT_CHANNEL_0;
uint32_t shots=0, deadline=0, lastBattery=0;
bool irReady=false, counting=false;
int shown=-1;
uint32_t nextCat=0, catStart=0, lastFrame=0;
int catType=0, previousCat=-1;
bool catActive=false;
uint32_t lastActivity=0;
bool companion=false;
bool displaySleeping=false;
uint8_t awakeBrightness=128;
uint8_t uiFade=255;
M5Canvas digits(&M5.Display);
M5Canvas kitty(&M5.Display);
M5Canvas canvas(&M5.Display);
void scheduleCat(){catActive=false;nextCat=millis()+random(15000,45001);}
struct Guest {uint32_t start=0, duration=0, next=0; int type=0; int x=67,y=133; float scale=1.4f; bool active=false;};
Guest guests[3];
uint32_t mouseNext=0, mouseStart=0; bool mouseChase=false;
void updateMouse(uint32_t now){if(mouseChase&&now-mouseStart>=12000){mouseChase=false;mouseNext=now+random(240000,600001);}if(!mouseChase&&int32_t(now-mouseNext)>=0){mouseChase=true;mouseStart=now;}}
struct MousePoint {int x,y;};
MousePoint mousePosition(int32_t t){
 const MousePoint route[]={{-15,40},{105,45},{25,105},{110,180},{20,210},{15,75},{115,115},{55,25},{150,205}};
 if(t<0)return {-15+t/12,40};
 if(t>=12000)return {150+(t-12000)/12,205};
 int segment=t/1500, part=t%1500;
 return {route[segment].x+(route[segment+1].x-route[segment].x)*part/1500,route[segment].y+(route[segment+1].y-route[segment].y)*part/1500};
}
void drawMouse(){int32_t t=millis()-mouseStart;auto p=mousePosition(t);auto q=mousePosition(t+80);int x=p.x,y=p.y,d=q.x>=x?1:-1;canvas.drawLine(x-d*5,y,x-d*12,y-3,0xAD55);canvas.fillEllipse(x,y,6,4,0xAD55);canvas.fillCircle(x+d*5,y-2,3,0xBDF7);canvas.fillCircle(x+d*3,y-5,2,0xFBB5);canvas.drawPixel(x+d*6,y-3,TFT_BLACK);}

void resetGuests(uint32_t now){mouseChase=false;mouseNext=now+random(240000,600001);for(int i=0;i<3;i++){guests[i]=Guest();guests[i].next=now+(i==0?0:random(8000*i,18000*i));}}
void updateGuests(uint32_t now){for(int i=0;i<3;i++){auto &g=guests[i];if(g.active&&now-g.start>=g.duration){g.active=false;g.next=now+random(3000,18000);}if(!g.active&&int32_t(now-g.next)>=0){g.active=true;g.start=now;g.duration=random(25000,65000);g.scale=random(95,181)/100.0f; if(i==0){g.scale=random(150,201)/100.0f;} int best=-1; for(int k=0;k<24;k++){int px=random(38,91),py=random(57,221);int score=240;for(int j=0;j<3;j++)if(j!=i&&guests[j].active){int dist=abs(py-guests[j].y)+abs(px-guests[j].x)/2;if(dist<score)score=dist;}if(score>best){best=score;g.x=px;g.y=py;}if(score>=80)break;}bool duplicate;do{g.type=random(11);duplicate=false;for(int j=0;j<3;j++)if(j!=i&&guests[j].active&&guests[j].type==g.type)duplicate=true;}while(duplicate);}}}
void drawCat(int catType, uint32_t catStart, int lane=-1, uint32_t duration=12200, float groupScale=1.0f){
 uint32_t age=millis()-catStart; uint32_t t=age; if(companion)t=age<2200?age:2200+(age-2200)%27800; int x=t<2200?-28+int(t*95/2200):t<10000?67:67+int((t-10000)*95/2200);
 if(companion && t>=10000)x=67;
 if(lane>=0){int target=guests[lane].x;x=age<2200?-55+int(age*(target+55)/2200):age>=duration-2200?target+int((age-(duration-2200))*(190-target)/2200):target;}
 bool walking=lane>=0?(age<2200||age>=duration-2200):(t<2200||(!companion&&t>=10000)); int behavior=walking?0:1+int((catType+catStart/1000+(companion?age/6500:0))%5);
 if(lane>=0&&mouseChase){walking=true;behavior=0;}
 bool lying=behavior==2||behavior==3; bool grooming=behavior==4; bool meow=behavior==5;
 int y=lying?39:35; int step=walking?int(t/140)%2:0;
 // Ginger tabby, silver tabby, tuxedo, black, calico, Siamese, tortie, Bengal, Russian blue, ragdoll
 int screenX=x; x=32; kitty.fillScreen(TFT_BLACK);
 const uint16_t coats[]={0xF5A4,0xAD55,0x3186,0x3186,0xFFFF,0xEF19,0x6328,0xD4A7,0x8C92,0xEF5B,0x7BEF};
 uint16_t coat=coats[catType]; uint16_t patch=catType==0?0xA341:catType==1?0x632C:0x52AA;
 uint16_t paw=(catType==2||catType==9)?TFT_WHITE:catType==5?0x6328:coat;
 kitty.drawLine(x-12,y-4,x-21,y-9-(int(t/250)%3),coat);kitty.drawLine(x-12,y-3,x-21,y-8-(int(t/250)%3),coat);
 kitty.fillEllipse(x-4,y-3,lying?17:13,lying?6:8,coat);kitty.fillCircle(x+9,y-12,12,coat);
 kitty.fillTriangle(x-1,y-17,x-1,y-28,x+8,y-21,coat);kitty.fillTriangle(x+11,y-21,x+20,y-28,x+20,y-15,coat);
 kitty.fillTriangle(x+1,y-20,x+1,y-25,x+5,y-21,0xFBB5);kitty.fillTriangle(x+15,y-21,x+18,y-25,x+18,y-20,0xFBB5);
 if(catType==0||catType==1){for(int k=0;k<3;k++){kitty.drawLine(x-12+k*5,y-9,x-10+k*5,y-3,patch);kitty.drawLine(x+4+k*5,y-22,x+5+k*5,y-17,patch);}}
 if(catType==2){kitty.fillEllipse(x+1,y,6,5,TFT_WHITE);kitty.fillEllipse(x+9,y-6,7,4,TFT_WHITE);}
 if(catType==4||catType==6){kitty.fillEllipse(x-8,y-5,5,5,0xF5A4);kitty.fillCircle(x+4,y-17,5,0xF5A4);kitty.fillEllipse(x+14,y-17,5,5,0x3186);kitty.fillEllipse(x-1,y-1,4,4,0x3186);}
 if(catType==5||catType==9){kitty.fillEllipse(x+9,y-12,9,8,catType==5?0x6328:0x9C71);kitty.fillTriangle(x-1,y-17,x-1,y-28,x+8,y-21,0x6328);kitty.fillTriangle(x+11,y-21,x+20,y-28,x+20,y-15,0x6328);}
 if(catType==7){for(int k=0;k<5;k++){kitty.drawCircle(x-12+(k%3)*7,y-7+(k/3)*6,2,0x6328);}kitty.drawLine(x+6,y-22,x+8,y-17,0x6328);kitty.drawLine(x+13,y-22,x+11,y-17,0x6328);}
 kitty.fillRoundRect(x-12+step*3,y+2,lying?10:5,lying?3:7,2,paw);kitty.fillRoundRect(x+5-step*3,y+2,lying?10:5,lying?3:7,2,paw);
 bool blink=behavior==3||(grooming&&t%700<350)||t%2300>2130; if(blink){kitty.drawFastHLine(x+4,y-10,3,TFT_BLACK);kitty.drawFastHLine(x+12,y-10,3,TFT_BLACK);}else{uint16_t iris=(catType==5||catType==9)?0x5DFF:catType==10?0xCDE5:(catType==8||catType==1)?0x87E8:0xEDE4;kitty.fillCircle(x+4,y-12,3,iris);kitty.fillCircle(x+14,y-12,3,iris);kitty.fillCircle(x+4,y-12,2,TFT_BLACK);kitty.fillCircle(x+14,y-12,2,TFT_BLACK);kitty.drawPixel(x+3,y-13,TFT_WHITE);kitty.drawPixel(x+13,y-13,TFT_WHITE);}
 uint16_t whisker=(catType==2||catType==3||catType==5||catType==6)?0xDEFB:0x632C;
 kitty.drawLine(x+2,y-7,x-8,y-10,whisker);kitty.drawLine(x+2,y-5,x-8,y-4,whisker);kitty.drawLine(x+2,y-3,x-6,y+1,whisker);
 kitty.drawLine(x+16,y-7,x+26,y-10,whisker);kitty.drawLine(x+16,y-5,x+26,y-4,whisker);kitty.drawLine(x+16,y-3,x+24,y+1,whisker);
 kitty.fillTriangle(x+7,y-8,x+11,y-8,x+9,y-6,0xFBB5);
 kitty.drawLine(x+9,y-6,x+7,y-4,0x632C);kitty.drawLine(x+9,y-6,x+11,y-4,0x632C);
 if(grooming){int lift=(t/220)%3; kitty.drawLine(x+2,y+3,x+8,y-2-lift*3,paw);kitty.fillCircle(x+8,y-2-lift*3,3,paw);if(lift==2)kitty.fillEllipse(x+9,y-4,2,3,0xFBB5);}
 if(meow && t%3500<1700){kitty.fillCircle(x+9,y-4,2,TFT_BLACK);}
 float scale=lane>=0?1.0f+(groupScale-1.0f)*(255-uiFade)/255.0f:0.85f+0.05f*(catType%7);
 int centerY=lane>=0?guests[lane].y:54;
 bool flip=false;
 if(lane>=0&&mouseChase){int32_t mt=int32_t(millis()-mouseStart)-700-lane*450;auto p=mousePosition(mt);auto q=mousePosition(mt+80);screenX=p.x;centerY=p.y+12;scale=0.85f;flip=q.x<p.x;}
 for(int yy=0;yy<int(48*scale);yy++)for(int xx=0;xx<int(64*scale);xx++){
  uint16_t p=kitty.readPixel(flip?63-int(xx/scale):int(xx/scale),int(yy/scale));
  if(p)canvas.drawPixel(screenX-int(32*scale)+xx,centerY-int(35*scale)+yy,p);
 }
 if(meow && t%3500<1700){int bx=screenX-23, by=centerY-int(35*scale)-19; if(by<1)by=1; if(bx<2)bx=2;if(bx>87)bx=87;canvas.fillRoundRect(bx,by,46,17,5,TFT_WHITE);canvas.fillTriangle(bx+25,by+15,bx+32,by+15,bx+29,by+21,TFT_WHITE);canvas.setFont(&fonts::FreeSans9pt7b);canvas.setTextDatum(middle_center);canvas.setTextColor(TFT_BLACK);const char* calls[]={"Meow!","Mew?","Mrrp!","Prrr...","Miaow!"};canvas.drawString(calls[(catType+catStart/1000+age/6500)%5],bx+23,by+8);}

}

void screen(int seconds=0) {
 canvas.fillScreen(TFT_BLACK);
 canvas.setTextDatum(middle_center);
 canvas.setTextColor(0xBDF7);
 canvas.setFont(&fonts::FreeSans9pt7b);

 canvas.setTextColor(TFT_WHITE);
 canvas.setFont(&fonts::FreeSansBold24pt7b);
 if(KITTY_MODE&&catActive&&!seconds&&!companion)drawCat(catType,catStart);
 String number=String(seconds?uint32_t(seconds):shots);
 if(number.length()>4) canvas.setFont(&fonts::FreeSansBold12pt7b);
 else if(number.length()>2) canvas.setFont(&fonts::FreeSansBold18pt7b);
 digits.fillScreen(TFT_BLACK);
 digits.setTextDatum(middle_center);
 digits.setTextColor(TFT_WHITE);
 if(number.length()>4) digits.setFont(&fonts::FreeSansBold12pt7b);
 else if(number.length()>2) digits.setFont(&fonts::FreeSansBold18pt7b);
 else digits.setFont(&fonts::FreeSansBold24pt7b);
 float numberScale=number.length()<=2?1.35f:number.length()<=3?1.15f:1.0f;
 digits.drawString(number,67,35);
 for(int y=0;y<90;y++){
  uint16_t color=seconds?canvas.color565(255,85-y*45/89,65-y*35/89):KITTY_MODE?canvas.color565(224-y*100/89,190-y*130/89,255-y*20/89):TFT_WHITE;
  for(int x=0;x<135;x++){
   int sx=67+int((x-67)/numberScale), sy=35+int((y-45)/numberScale);
   if(sx>=0&&sx<135&&sy>=0&&sy<70&&digits.readPixel(sx,sy)!=TFT_BLACK)canvas.drawPixel(x,y+66,color);
  }
 }

 canvas.setFont(&fonts::FreeSans9pt7b);
 canvas.setTextColor(seconds?0xF986:0xBDF7);
 canvas.drawString(!irReady?"IR ERROR":seconds?"TIMER":"CLICKS",67,151);
 canvas.drawFastHLine(24,188,87,0x4208);
 canvas.setTextColor(TFT_WHITE);
 canvas.setFont(&fonts::FreeSans12pt7b);
 canvas.drawString(String(M5.Power.getBatteryLevel())+"%",67,212);
 if(uiFade<255 && !seconds){
  for(int y=0;y<240;y++)for(int x=0;x<135;x++){
   uint16_t p=canvas.readPixel(x,y);
   if(p)canvas.drawPixel(x,y,(((((p>>11)&31)*uiFade/255)<<11)|((((p>>5)&63)*uiFade/255)<<5)|((p&31)*uiFade/255)));
  }
 }
 if(KITTY_MODE&&catActive&&!seconds&&companion){int count=0;for(auto &g:guests)if(g.active)count++;for(int i=0;i<3;i++)if(guests[i].active)drawCat(guests[i].type,guests[i].start,i,guests[i].duration,guests[i].scale);if(mouseChase)drawMouse();}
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
 awakeBrightness=M5.Display.getBrightness();
 canvas.setColorDepth(16);
 canvas.createSprite(135,240);
 digits.setColorDepth(16); digits.createSprite(135,70);
 if(KITTY_MODE){kitty.setColorDepth(16); kitty.createSprite(64,48);}
 randomSeed(esp_random()); scheduleCat(); lastActivity=millis();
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
 if(displaySleeping){
  if(M5.BtnA.wasPressed()||M5.BtnB.wasPressed()){
   displaySleeping=false; M5.Display.setBrightness(awakeBrightness); lastActivity=millis(); companion=false; mouseChase=false; uiFade=255; scheduleCat(); screen();
  }
  delay(10);return;
 }
 if(M5.BtnA.wasPressed()||M5.BtnB.wasPressed()){
  lastActivity=millis(); if(companion){scheduleCat();} companion=false; uiFade=255;
 }
 if(M5.BtnA.wasPressed()){ counting=false; shoot(); }
 else if(M5.BtnB.wasPressed() && irReady && !counting){
  counting=true; deadline=millis()+3000; shown=3; screen(3);
 }
 if(counting){
  int32_t remaining=int32_t(deadline-millis());
  if(remaining<=0){counting=false;lastActivity=millis();shoot();}
  else {int seconds=(remaining+999)/1000;if(seconds!=shown){shown=seconds;screen(seconds);}}
 }else {
 uint32_t now=millis();
 if(now-lastActivity>=900000){displaySleeping=true;M5.Display.setBrightness(0);delay(10);return;}
 if(KITTY_MODE && now-lastActivity>=120000){
  if(!companion){companion=true;catActive=true;resetGuests(now);}
  uiFade=255-min(uint32_t(255),(now-lastActivity-120000)*255/3000);
  updateMouse(now);if(!mouseChase)updateGuests(now);
  if(now-lastFrame>=150){lastFrame=now;screen();}
  delay(5);return;
 }
 if(KITTY_MODE && !catActive && int32_t(now-nextCat)>=0){do{catType=random(11);}while(catType==previousCat);previousCat=catType;catActive=true;catStart=now;lastFrame=0;}
 if(catActive && now-catStart>=12200){scheduleCat();screen();}
 else if(catActive && now-lastFrame>=100){lastFrame=now;screen();}
 else if(!catActive && now-lastBattery>=15000)screen();
 }
 delay(5);
}
