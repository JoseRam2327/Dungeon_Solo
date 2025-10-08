// Lab9HMain.cpp
// Runs on MSPM0G3507
// Lab 9 ECE319H
// Your name
// Last Modified: 1/1/2024

//#include "StringConversion.h"



#include <stdio.h>
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/ST7735.h"
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../inc/TExaS.h"
#include "../inc/Timer.h"
#include "../inc/SlidePot.h"
#include "../inc/DAC5.h"
#include "SmallFont.h"
#include "LED.h"
#include "Switch.h"
#include "Sound.h"
#include "images/images.h"
#include "Sprites.h"
#include "GameStuff.h"
#include <vector>
#include <cmath>

#define ADCVREF_VDDA 0x000
#define ADCVREF_INT  0x200
extern "C" void __disable_irq(void);
extern "C" void __enable_irq(void);
extern "C" void TIMG12_IRQHandler(void);
extern "C" void TIMG8_IRQHandler(void);
extern "C" void TIMG6_IRQHandler(void);
volatile bool timerDone = false, timerDone1 = false; // Global flag to indicate timer expiration
volatile uint16_t time1 = 0, time2 =0, enemyStopTime = 0;       // Global variable to track elapsed time

// ****note to ECE319K students****
// the data sheet says the ADC does not work when clock is 80 MHz
// however, the ADC seems to work on my boards at 80 MHz
// I suggest you try 80MHz, but if it doesn't work, switch to 40MHz
void PLL_Init(void){ // set phase lock loop (PLL)
  // Clock_Init40MHz(); // run this line for 40MHz
  Clock_Init80MHz(0);   // run this line for 80MHz
}

uint32_t M=1;
uint32_t Random32(void){
  M = 1664525*M+1013904223;
  return M;
}
uint32_t Random(uint32_t n){
  return (Random32()>>16)%n;
}

SlidePot Sensor(1500,0); // copy calibration from Lab 7
_player PLAYER(50,128-16-21,3,2,15,17,15,18,pwalk1,pwalk2, Sword1);
_enemy enemy1(2,64,80,33,11,16,12,17,SmallOrc1,SmallOrc2,800);
_enemy enemy2(2,0,53,3,11,16,12,17,SmallOrc1,SmallOrc2,800);
_enemy enemy3(2,100,40,3,11,16,12,17,SmallOrc1,SmallOrc2,800);
_enemy BOSS(8,64,80,3,20,26,20,26,OrcBoss,OrcBoss2,400);

std::vector<_enemy> enemy;

int& posx = PLAYER.x;
int& posy = PLAYER.y;
//posx = 50;
//posy = 128-16-1;
int16_t bg = 0x3989;

int& cheight = PLAYER.height1;
int& cwidth = PLAYER.width1;
//cheight = 17;
//cwidth = 15;

int16_t sheight = 13;
int16_t swidth = 6;
uint8_t right1=1;
int16_t sposx = PLAYER.x+cwidth-1; //posx+cwidth-2+1
int16_t sposy = PLAYER.y-cheight+13+1; //posy-cheight+13+1
uint8_t fillposx = 50,flag = 1; //posx,  posx-swidth
uint8_t fillx = cwidth+sheight;
bool &left = PLAYER.left,&up = PLAYER.up,&down = PLAYER.down, &right=PLAYER.right;
uint8_t speed = PLAYER.s;
uint16_t datah, datav;
int LangInd = 100;
int coins = 0;
uint8_t semaphore = 0, schoice = 0;
bool start = false,  moveWait = false, hitbox = false, pressed = false, rightway = true;
unsigned short levels = 0;

uint8_t TExaS_LaunchPadLogicPB27PB26(void){
  return (0x80|((GPIOB->DOUT31_0>>26)&0x03));
}

typedef enum {English, Spanish, Portuguese, French} Language_t;
Language_t myLanguage=English;
typedef enum {HELLO, GOODBYE, LANGUAGE} phrase_t;
const char Hello_English[] ="Hello";
const char Hello_Spanish[] ="\xADHola!";
const char Hello_Portuguese[] = "Ol\xA0";
const char Hello_French[] ="All\x83";
const char Goodbye_English[]="Goodbye";
const char Goodbye_Spanish[]="Adi\xA2s";
const char Goodbye_Portuguese[] = "Tchau";
const char Goodbye_French[] = "Au revoir";
const char Language_English[]="English";
const char Language_Spanish[]="Espa\xA4ol";
const char Language_Portuguese[]="Portugu\x88s";
const char Language_French[]="Fran\x87" "ais";
const char *Phrases[3][4]={
  {Hello_English,Hello_Spanish,Hello_Portuguese,Hello_French},
  {Goodbye_English,Goodbye_Spanish,Goodbye_Portuguese,Goodbye_French},
  {Language_English,Language_Spanish,Language_Portuguese,Language_French}
};



//initialization code


const unsigned short* door[8] = { //door[2][4]
   a,b,c,d,e,f,g,h
};
const unsigned short* hwall[4] = {
   w1,w1,wall,wall //delete w3
};
const unsigned short* lwall[4] = {
   wall,wall,wall,wall //delete w3
};
const unsigned short* cdoor[4] = { //door[2][2]
   a5,a6, a7,a8
};
const unsigned short* topbg[20] = { //door[10][2]
   a,b,c,d,w1,w1,a,b,c,d,
   e,f,g,h,wall,wall,e,f,g,h

};

const unsigned short* downbg[10] = { //door[10][2]
  wall,wall,wall,wall,wall,wall,wall,wall,wall,wall
};
const unsigned short* orc[2] = { //door[10][2]
  SmallOrc1, SmallOrc2
};


void draw(int16_t x, int16_t y, const uint16_t* image[], int16_t w, int16_t h) { //c = 0, draw black, else draw background
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            ST7735_DrawBitmap(x + 16 * j, y + 16 * (i+1) -1, image[j+i*w], 16, 16);
        }
    }
}
//11
void background(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {

   // if (y>=31+cheight&& y<=128-16)

    if (y<31+h) {
        uint8_t blocky = (y/16), blockx = (x/16); //blockx = ((x-swidth)/16);
        uint8_t xblocks = (x%16 + w) / 16 + (((x%16 + w)%16) != 0);
        uint8_t yblocks = (y%16 + h) / 16 + (((y%16 + h)%16) != 0) - (y/31);
        for (int i = 0; i< yblocks; i++) {
            if (y>31) {
                ST7735_FillRect(x,32,w,y-31+1,color); //posy-speed+1
                i=1;
            }

            for (int j = 0; j<xblocks; j++) {
                ST7735_DrawBitmap(16*(blockx+j), 16*(i+1) -1, topbg[blockx+i*10+j], 16, 16);            }
        }


    }
    else {
        ST7735_FillRect(x,y-h+1,w,h,color);
    }
}


void move(){
    __disable_irq();
    left = false; right = false; up = false; down = false;
    speed = 4;
    //fillx = cwidth+swidth
    bool move = true;
    if (!(posy>128-16-speed*2) && datav < 1000) {
        down = true;
    }

    if (!(posy<(cheight+speed*2))&&datav > 3000){
        up = true;
    }

    if (!(fillposx<speed+swidth)&&datah > 3000) {
        left = true;
        fillposx=posx-swidth;
        if(right1)
            fillposx = posx;
        right1 = 0;
        right=false;
    }

    if(right1) fillposx = posx;


    if (posx>160-cwidth-speed-swidth) right = false;
    if (!(posx>160-cwidth-speed-swidth)&&datah < 1000) {
        right = true;
        right1=1;
    }
    if (!up && !down && !left && !right || start) move = false; //no movement possible
    if ((up||down) && (left || right)) {
        speed/=2;
    }


    for (size_t i = 0; i < enemy.size(); ++i) {
        if (!enemy[i].timeSet)
            background(enemy[i].x,enemy[i].y, enemy[i].width2, enemy[i].height2, bg); //bg
    }
    if (move && !hitbox) { //move
    background(fillposx,posy,fillx,17,bg);
    posx+=(right-left)*speed;
    posy+=(down-up)*speed;
    fillposx += (right-left)*speed;
    sposx = posx+cwidth-2;
    sposy = posy-cheight+14;
    if (!right1){
        sposx = posx-swidth+1;
        ST7735_invert(posx, posy, pwalk1, 15, 16);
        if (!start)
        ST7735_invert(sposx, sposy, Sword1, 6, 13);
        fillposx = sposx;
    }

    else {
        fillposx = posx;
        ST7735_drawC(posx, posy, pwalk1, 15, 17);
        if (!start)
        ST7735_drawC(sposx, sposy, Sword1, 6, 13);
    }
    }

    for (size_t i = 0; i < enemy.size(); ++i) {
 //       if (!enemy[i].timeSet)
            enemy[i].draw(PLAYER, false);
    }

    Clock_Delay1ms(150);
    moveWait = true;

    for (size_t i = 0; i < enemy.size(); ++i) {
        if (!enemy[i].timeSet)
            background(enemy[i].x,enemy[i].y, enemy[i].width1, enemy[i].height1, bg); //bg
    }
    if (move && !hitbox) {
    background(fillposx,posy,fillx,18,bg);
    posx+=(right-left)*speed;
    posy+=(down-up)*speed;
    fillposx += (right-left)*speed;
    sposx = posx+cwidth-2;
    sposy = posy-cheight+14;
    if (!right1){
        sposx = posx-swidth+1;
        ST7735_invert(posx, posy, pwalk2, 15, 17);
        if (!start)
        ST7735_invert(sposx, sposy, Sword1, 6, 13); //sposy+1
        fillposx = sposx;
 //       fillposx-=swidth;
    }

    else {
        ST7735_drawC(posx, posy, pwalk2, 15, 17);
        if (!start)
            ST7735_drawC(sposx, sposy, Sword1, 6, 13); //sposy+1
    }
    }

    for (size_t i = 0; i < enemy.size(); ++i) {
        if (!enemy[i].timeSet)
            enemy[i].draw2(PLAYER);
    }

    __enable_irq();
//    moveWait = true;
    Clock_Delay1ms(150);
    moveWait = false;
}

void swing() {
    if(hitbox || pressed) return;
    schoice = 1;
    Sound_Start(3132);
    background(sposx, sposy,swidth,sheight,bg); //bg;
    if (right1) {
        sposx = posx+cwidth-2;
        sposy = posy-cheight+sheight+1+swidth;
        ST7735_flip(sposx, sposy, Sword1, 6, 13);
    }
    else {
        //ST7735_invert(sposx, sposy+1, Sword1, 6, 13);
        sposx = posx-swidth+1;
        sposy = posy-cheight+sheight+1;
        ST7735_inflip(sposx-swidth, sposy, Sword1, 6, 13);
    }
    TimerG6_IntArm(65535, 1, 1);
    start = true;
    hitbox = true;

    return;

}



void printButtons(){
    ST7735_SetCursor(11,7);
    printf("X");
    ST7735_DrawCircle(80,60,0x0);

    ST7735_SetCursor(14,5);
    printf("Y");
    ST7735_DrawCircle(80,100,0x0);

    ST7735_SetCursor(14,9);
    printf("Z");
    ST7735_DrawCircle(60,80,0x0);

    ST7735_SetCursor(17,7);
    printf("W");
    ST7735_DrawCircle(100,80,0x0);
}

char begin[] = "\n\n       Language/Idioma: \nEspa\xA4ol-X        English-W";

void TitleScreen(){
    ST7735_FillScreen(0XFFFF);


    ST7735_SetTextColor(0x0000);
    ST7735_SetCursor(0,0);
    printf("\n        SOLO DUNGEON");
    printf("%s",begin);
    printButtons();

    while (LangInd ==100){
    if(Switch_In() == 1) LangInd = 0;
    if(Switch_In() == 4) LangInd = 1;
    }

    ST7735_FillScreen(0XFFFF);
    printButtons();
    ST7735_SetCursor(0,0);
    if (LangInd==0){
        printf("X - SWING       W- PAUSE\nY-INCREASE     Z-DECREASE");
        printf("\nSLIDEPOT:\nLEFT-ATTACK RIGHT-HEALTH");
        ST7735_SetCursor(0,14);
        printf("You choose English press Y \nto continue\n");

    }
    else{
        printf("X - MOVER       W- PAUSA\nY-AUMENTO     Z-REDUCIR");
        printf("\nSLIDEPOT:\nIZQUIERDA-ATAQUE\nDERECHO-SALUD");
        ST7735_SetCursor(0,14);
        printf("Tu elegiste espa\xA4ol \npresione Y para continuar");}
    while (1){
    if (Switch_In()==8){
        return;
        }
    }
}



void PrintCoin(){
    ST7735_SetTextColor(0xffff);
    ST7735_drawC(55,7,Coin,4,7);
    ST7735_SetCursor(10,0);
    printf(":%d",coins);
}

void PrintHeart(){
    uint8_t numofhearts = PLAYER.HealthLevel + 2;
    draw(0,112,downbg,10,2);
    for (int i = 0; i < numofhearts; i++){
        ST7735_drawC(i*15,126,EmptyHeart,13,12);
    }
    for (int i = 0; i < PLAYER.health; i++){
        ST7735_drawC(i*15,126,FullHeart,13,12);
    }
}


void updatepause(int costHealth,int costAttack,int costofhealth){
    costHealth = PLAYER.HealthLevel * 2;
    costAttack = PLAYER.AttackLevel * 2;

    ST7735_FillScreen(0XFFFF);
    ST7735_SetTextColor(0x0000);
    ST7735_SetCursor(0,0);

    if(!LangInd)printf("coins:%d",coins);
    else printf("mondedas:%d",coins);


    if (!LangInd){
        ST7735_SetCursor(0,9);
        printf("buy full health -X\ncost: %d\ncurrent health:%d", costofhealth,PLAYER.health);
        ST7735_SetCursor(0,2);
        ST7735_SetTextColor(0x001f);
        printf("attack level: %d\ncost:%d", PLAYER.AttackLevel,costAttack);
        ST7735_SetCursor(0,6);
        ST7735_SetTextColor(0x07e0);
        printf("health level: %d\ncost:%d", PLAYER.HealthLevel,costHealth);
    }
    else{
        ST7735_SetCursor(0,9);
        printf("comprar salud completa\ncosto: %d\nsalud actual:%d", costofhealth,PLAYER.health);
        ST7735_SetCursor(0,2);
        ST7735_SetTextColor(0x001f);
        printf("nivel de ataque: %d\ncosto:%d", PLAYER.AttackLevel,costAttack);
        ST7735_SetCursor(0,6);
        ST7735_SetTextColor(0x07e0);
        printf("nivel de salud: %d\ncosto:%d", PLAYER.HealthLevel,costHealth);
    }

}





void TIMG8_IRQHandler() { //enemy stop
    // Check if the interrupt flag is set
    if (TIMG8->CPU_INT.IIDX == 1) {
        // Acknowledge the interrupt
        TIMG8->CPU_INT.IIDX = 0; // Clear the interrupt flag

        time1++;

        if (time1 >= enemyStopTime) {
            time1 = 0; // Reset time for the next second
            timerDone = true;
        }
    }
}

void TIMG6_IRQHandler() { //sword swing
    // Check if the interrupt flag is set
    if (TIMG6->CPU_INT.IIDX == 1) {
        TIMG6->CPU_INT.IIDX = 0;

        time2++;

        if (time2 >= 300) {
            time2 = 0;
            timerDone1 = true;
        }
    }
}

void setupTimer() {
    TimerG8_IntArm(65535, 1, 1);
}

bool leveldone = false;


void PauseScreen(){
    int costHealth = PLAYER.HealthLevel * 2;
    int costAttack = PLAYER.AttackLevel * 2;
    int costofhealth =PLAYER.HealthLevel + 2;
    updatepause(costHealth,costAttack,costofhealth);

while (1){
    costHealth = PLAYER.HealthLevel * 2;
    costAttack = PLAYER.AttackLevel * 2;
    costofhealth =PLAYER.HealthLevel + 2;

    ADC_InDualPause();

    if (Switch_In()==4 && coins>=costofhealth && PLAYER.health<costofhealth){
        PLAYER.health= costofhealth;
        coins-=costofhealth;
        updatepause(costHealth,costAttack,costofhealth);
    }

    if(datav<2047){
        ST7735_DrawBitmap(108, 65, Arrow, 21, 7);
        ST7735_FillRect(108, 25-7, 21, 8, 0xffff);

        if (Switch_In()== 0x08&& coins>=costHealth){
            PLAYER.HealthLevel++;
            coins-=costHealth;
            updatepause(costHealth,costAttack,costofhealth);
        }

        if (Switch_In()== 0x02){
            if (PLAYER.HealthLevel>1){
                PLAYER.HealthLevel--;
                PLAYER.health = (PLAYER.HealthLevel+2);
                coins+=(costHealth-2);
                updatepause(costHealth,costAttack,costofhealth);
            }
        }
    }
    if (datav>2047){

        ST7735_DrawBitmap(108, 25, Arrow, 21, 7);
        ST7735_FillRect(108, 65-7, 21, 8, 0xffff);

        if (Switch_In()== 0x08 && coins>=costAttack){
            PLAYER.AttackLevel++;
            PLAYER.attack = PLAYER.AttackLevel;
            coins-=costAttack;
            updatepause(costHealth,costAttack,costofhealth);
        }

        if (Switch_In()== 0x02){
            if (PLAYER.AttackLevel>1){
                PLAYER.AttackLevel--;
                PLAYER.attack = PLAYER.AttackLevel;
                coins+=(costAttack-2);
                updatepause(costHealth,costAttack,costofhealth);
            }
        }
    }

    if (Switch_In()==0x10) {
        ST7735_FillScreen(bg);   // set screen to white
        draw(0,0,topbg,10,2);
        draw(0,112,downbg,10,2);
        if(leveldone){
            draw(16,0,cdoor,2,2);
            draw(112,0,cdoor,2,2);
        }
        ST7735_drawC(PLAYER.x,PLAYER.y, pwalk2, 15, 17);
        ST7735_drawC(PLAYER.x+PLAYER.width1-2, PLAYER.y-PLAYER.height1+14, Sword1, 6, 13);
        PrintCoin();
        PrintHeart();
        break;
    }
    Clock_Delay1ms(250);
  }
}


void GameOverScreen(){
    ST7735_FillScreen(0X0000);
    ST7735_SetTextColor(0x001f);

    if(!LangInd){
        ST7735_SetCursor(9,5);
        printf("GAME OVER");
        ST7735_SetCursor(9,6);
        printf("TRY AGAIN!");
        ST7735_SetCursor(6,7);
        printf("SURVIVED %d LEVELS",levels);
    }

    else{
        ST7735_SetCursor(7,5);
        printf("FIN DEL JUEGO\n    \xADTRATELO OTRA VEZ!\n  SOBREVIVISTE %d NIVELES",levels);}
    while(1){};
}



void TIMG12_IRQHandler(void){uint32_t pos,msg;
  if((TIMG12->CPU_INT.IIDX) == 1){ // this will acknowledge
// game engine goes here
    // 1) sample slide pot
    ADC_InDual();

    if (start) {
        if (!timerDone1) return;
        start = false;

        if (right1) {
            background(sposx,sposy-swidth-1,13,6,bg);
            sposy = posy-cheight+14;
            ST7735_drawC(sposx, sposy,Sword1,swidth,sheight);

        }
        else {
            background(sposx-swidth,sposy,13,6,bg); //sposy+swidth+4
            sposy = posy-cheight+14;
            ST7735_invert(sposx, sposy, Sword1, 6, 13);
        }

        for (size_t i = 0; i < enemy.size(); ) { // Notice the absence of ++i here
            // hitbox check and remove if necessary
            if (enemy[i].hit(PLAYER, sposx, sposy, swidth)) {
                coins+=enemy[i].coin;
                PrintCoin();
                enemy.erase(enemy.begin() + i); // Erase the enemy if hit
            } else {
                ++i; // Move to the next element only if the current one was not removed
            }
        }

        hitbox = false;
        return;
    }
    else {
        if(Switch_In() == 4){
       //     Sound_Start(SwordWoosh,3132);

            swing();
            pressed = true;
            //__enable_irq();
        }
        else {
            pressed = false;
        }
    }
    if(Switch_In() == 1)PauseScreen();
    if (Switch_In() == 2) {
        PLAYER.s*=2;
    }
    // 3) move sprites
    for (size_t i = 0; i < enemy.size(); ++i) {
        enemy[i].track(PLAYER,2);
    }
    // 4) start sounds
    // 5) set semaphore
    semaphore = 1;
    // NO LCD OUTPUT IN INTERRUPT SERVICE ROUTINES
    //GPIOB->DOUTTGL31_0 = GREEN; // toggle PB27 (minimally intrusive debugging)
  }
}




bool rightpath[4] = {true,true,false,false};

void level(){
    __enable_irq();
    bool leftdoor =false;
    leveldone=false;
    levels++;
    ST7735_FillScreen(bg);   // set screen to white
    draw(0,0,topbg,10,2);
    draw(0,112,downbg,10,2);
    ST7735_drawC(posx, posy, pwalk2, 15, 17);
    int16_t sposx = posx+cwidth-1; //posx+cwidth-2+1
    int16_t sposy = posy-cheight+13+1; //posy-cheight+13+1
    ST7735_drawC(sposx, sposy, Sword1, 6, 13);
    PrintCoin();
    PrintHeart();

    enemy.push_back(enemy1);
    enemy.push_back(enemy2);
    enemy.push_back(enemy3);
    while(1) {
        //ADC_InDual();
            move();
            if (PLAYER.health<=0) {
                __disable_irq();
                GameOverScreen();
            }
            if (enemy.size()==0) {
                break;
            }
    }
    enemy.push_back(BOSS);
    while(1){
        move();
        if (PLAYER.health<=0) {
            __disable_irq();
            GameOverScreen();
        }
        if (enemy.size()==0) {
            break;
        }
    }
    leveldone = true;
    draw(16,0,cdoor,2,2);
    draw(112,0,cdoor,2,2);
    while(1){
        move();
        if (PLAYER.x>16&& PLAYER.x<48 &&PLAYER.y-cheight<32+5){
            leftdoor = true;
            if (rightpath[levels-1]==leftdoor && rightway) rightway = true;
            else rightway = false;
            return;
        }
        if (PLAYER.x>112&& PLAYER.x<112+32&& PLAYER.y-cheight<32+5){
            leftdoor = false;
            if (rightpath[levels-1]==leftdoor && rightway) rightway = true;
            else rightway = false;
            return;
        }
    }
}

void SetLevel1(int i){

    PLAYER.x = 50;
    PLAYER.y = 128-16-16;
    enemy1.set(64,70,3*i,11,16,12,17,SmallOrc1,SmallOrc2);
    enemy2.set(0,53,3*i,11,16,12,17,SmallOrc1,SmallOrc2);
    enemy3.set(100,40,3*i,11,16,12,17,SmallOrc1,SmallOrc2);
    BOSS.set(64,80,5*i,20,26,20,26,OrcBoss,OrcBoss2);
}
void SetLevel2(int i){

    PLAYER.x = 50;
    PLAYER.y = 128-16-16;
    enemy1.set(64,70,6*i,14,16,16,13,SmallUndead1,SmallUndead2);
    enemy2.set(34,40,6*i,14,16,16,13,SmallUndead1,SmallUndead2);
    enemy3.set(100,60,6*i,14,16,16,13,SmallUndead1,SmallUndead2);
    BOSS.set(64,80,10*i,19,33,20,29,UndeadBoss,UndeadBoss2);
}
void SetLevel3(int i){

    PLAYER.x = 50;
    PLAYER.y = 128-16-16;
    enemy1.set(64,70,10*i,11,18,11,20,SmallDemon1,SmallDemon2);
    enemy2.set(34,40,10*i,11,18,11,20,SmallDemon1,SmallDemon2);
    enemy3.set(100,60,10*i,11,18,11,20,SmallDemon1,SmallDemon2);
    BOSS.set(64,80,20*i,22,34,22,29,DemonBoss,DemonBoss2);
}

void SetLevel4(int i){

    PLAYER.x = 50;
    PLAYER.y = 128-16-16;
    enemy1.set(64,70,5*i,20,26,20,26,OrcBoss,OrcBoss2);
    enemy2.set(34,40,10*i,19,33,20,29,UndeadBoss,UndeadBoss2);
    enemy3.set(100,60,20*i,22,34,22,29,DemonBoss,DemonBoss2);
    BOSS.set(64,80,30*i,15,17,15,18,pwalk1,pwalk2);
    __disable_irq();
}

void infinitemode(){
    int numofloops = 0;
    __enable_irq();
  while(1){
      numofloops++;
        SetLevel1(numofloops);
        level();
        SetLevel2(numofloops);
        level();
        SetLevel3(numofloops);
        level();
        }
}

void finishlevel(){
    ST7735_FillScreen(0XFFFF);
    ST7735_SetTextColor(0x0000);
    ST7735_SetCursor(0,0);
    if (rightway){
        if(!LangInd){
                printf("\n\n        SOLO DUNGEON");
                printf("\n THIS IS A SECRET ENDING!");
                printf("\nChris: 512-781-5077");}
                else{
                printf("\n\n        SOLO DUNGEON");
                printf("\n   \xADGRACIAS POR JUGAR!");
        }
    }
    else{
        if(!LangInd){
        printf("\n\n        SOLO DUNGEON");
        printf("\n   THANK YOU FOR PLAYING!");}
        else{
        printf("\n\n        SOLO DUNGEON");
        printf("\n   \xADGRACIAS POR JUGAR!");
        }
    }
}

void startAni() {
    ST7735_FillScreen(bg);
    draw(0,0,topbg,10,2);
    posy-=14;
    ST7735_drawC(posx, posy, pwalk2, 15, 17);
    int16_t sposx = posx+cwidth-1; //posx+cwidth-2+1
    int16_t sposy = posy-cheight+13+1; //posy-cheight+13+1
    ST7735_drawC(sposx, sposy, Sword1, 6, 13);
    Clock_Delay1ms(600);
    ST7735_FillRect(0,128,160,16,0);
    Clock_Delay1ms(600);
    ST7735_FillRect(0,112,160,16,0);
    Clock_Delay1ms(600);
    ST7735_FillRect(0,96,160,16,0);
    Clock_Delay1ms(600);
    ST7735_SetCursor(0,10);
    ST7735_SetTextColor(0xFFFF);


    if(!LangInd){
    printf("Looking for treasure, you\n");
    Clock_Delay1ms(600);
    printf("stumbled across a dungeon");}

    else{
    printf("Buscando un tesoro te\n");
    Clock_Delay1ms(600);
    printf("topaste con una mazmorra");}


    while(Switch_In()!=4) {}
    ST7735_FillRect(0,96,160,32,0);
    Clock_Delay1ms(1000);
    ST7735_SetCursor(0,10);

    if (!LangInd){
    printf("Whispers of secrets within");
    Clock_Delay1ms(600);
    printf("\nbeckon your daring soul");
    Clock_Delay1ms(600);}
    else{
    printf("Susurros de secretos\ninternos");
    Clock_Delay1ms(600);
    printf(" atraen a tu alma\natrevida");
    Clock_Delay1ms(600);
    }





    while(Switch_In()!=4) {}
    ST7735_FillRect(0,96,160,32,0);
    Clock_Delay1ms(1000);

    if (!LangInd){
    ST7735_SetCursor(0,10);
    printf("Left or right, ");
    ST7735_SetTextColor(0xFF);
    printf("key ");
    ST7735_SetTextColor(0xFFFF);
    printf("unknown");
    printf("\nOnly one sequence reveals");}
    else{
    ST7735_SetCursor(0,10);
    printf("izquierda o derecha, ");
    ST7735_SetTextColor(0xFF);
    printf("clave\n");
    ST7735_SetTextColor(0xFFFF);
    printf("desconocida");
    printf(" solo se revela\nuna secuencia");}



    while(Switch_In()!=4) {}
    draw(16,0,cdoor,2,2);
    draw(112,0,cdoor,2,2);
    while (posx<118) {
        datah = 500;
        move();
        __disable_irq();
    }
    while (posy>50) {
        datav = 4000;
        move();
        __disable_irq();
    }
    Clock_Delay1ms(800);
    ST7735_FillScreen(0);
    Clock_Delay1ms(800);

}


void storymode(){
    int numofloops = 0;

    startAni();
    numofloops++;
        SetLevel1(numofloops);
        level();
        SetLevel2(numofloops);
        level();
        SetLevel3(numofloops);
        level();
        SetLevel4(numofloops);
        level();
        __disable_irq();
        finishlevel();

}

bool choosemode(){
    __disable_irq();
    ST7735_FillScreen(0XFFFF);
    ST7735_SetTextColor(0x0000);
    ST7735_SetCursor(0,0);
    printf("\n        SOLO DUNGEON");
    if(!LangInd)printf("\n\n       SELECT MODE:\n STORY - Z   INFINITE - Y");
    else printf("\n\n       SELECCIONAR MODO:\n HISTORIA - Z INFINITA - Y");
    printButtons();
    Clock_Delay1ms(100);
    while(1){
    if(Switch_In() == 8) return false ;
    if(Switch_In() == 2) return true ;
    }
}

int main(void){
    __disable_irq();
  uint8_t last=0,now, p;
  Switch_Init();
  Clock_Init80MHz(0);
  LaunchPad_Init();
  ST7735_InitPrintf();
  DAC5_Init();
  Sound_Init(11,0); // SysTick initialization, initially off, priority 0
  ST7735_SetRotation(1);
  ST7735_InvertDisplay(1);


  TitleScreen();
  ADC_InitDual(ADC1, 4, 6, ADCVREF_VDDA);
  //Sensor.Init();
  TimerG12_IntArm(2666666,1);
  ST7735_FillScreen(bg);   // set screen to white
  draw(0,0,topbg,10,2);
  draw(0,112,downbg,10,2);
  ST7735_drawC(posx, posy, pwalk2, 15, 17);
  ST7735_drawC(sposx, sposy, Sword1, 6, 13);
  PrintCoin();
  PrintHeart();
  Sound_Start(7256);

  if (choosemode())storymode();
  else infinitemode();

}






