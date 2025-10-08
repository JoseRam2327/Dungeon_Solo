/*
 * GameStuff.h
 *
 *  Created on: Apr 13, 2024
 *      Author: theno
 */

#ifndef GAMESTUFF_H_
#define GAMESTUFF_H_
#include "../inc/ST7735.h"
#include "../inc/Clock.h"
#include <vector>
#include <cmath>
#include"Sprites.h"
#include "../inc/Timer.h"
#include "../inc/Clock.h"
#include "Sound.h"
/*
extern uint8_t up;
extern uint8_t down;
extern uint8_t left;
extern uint8_t right;
*/
extern void PrintHeart();
extern uint8_t speed, schoice;
extern uint8_t fillposx;
extern uint8_t fillx;
//extern uint8_t filly;
extern int16_t bg;
extern uint8_t right1;
extern int16_t swidth;
extern volatile bool timerDone;
extern bool start, moveWait, hitbox;
extern int16_t sposx, sposy;
extern volatile uint16_t enemyStopTime;
extern void background(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
extern void setupTimer();
//bool attack = false;



class _player {
public:
    int x;
    int y;
    int8_t health;
    uint8_t attack;
    uint8_t s = 4;
    bool alive;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    int HealthLevel = 1;
    int AttackLevel = 1;
    int maxwid;
    int maxhei;

    int width1;
    int height1;
    const unsigned short* array1;

    int width2;
    int height2;
    const unsigned short* array2;
    const unsigned short* array3;

    _player(int x1,int y1,int8_t health1, uint8_t att, int w1, int h1,int w2, int h2,const unsigned short* arr1,const unsigned short* arr2,const unsigned short* arr3){
        x=x1;
        y=y1;
        health=health1;
        attack = att;
        alive=true;
        width1 = w1;
        height1 = h1;
        array1 = arr1;
        width2 = w2;
        height2 = h2;
        array2 = arr2;
        array3 = arr3;
        if (w1>w2) maxwid = w1;
        else maxwid = w2;
        if (h1>h2) maxhei = h1;
        else maxhei = h2;
    }
    void pdraw() {
        background(fillposx,y,fillx,16,bg); //16 or 17
        x+=(right-left)*speed;
        y+=(down-up)*speed;
        fillposx += (right-left)*speed;
        sposx = x+width1-2;
        sposy = y-height1+14;
        if (!right1){
            sposx = x-swidth+1;
            ST7735_invert(x, y, pwalk2, 15, 17);
            if (!start)
            ST7735_invert(sposx, sposy, array3, 6, 13); //sposy+1
            fillposx = sposx;
     //       fillposx-=swidth;
        }

        else {
            ST7735_drawC(x, y, pwalk2, 15, 17);
            if (!start)
                ST7735_drawC(sposx, sposy, array3, 6, 13); //sposy+1
        }

    }

};

class _enemy {
public:
    int x, curx;
    int y, cury;
    int speed = 2/2;
    int8_t health;
    bool alive;
    bool left = false;
    bool up = false;
    bool down = false;
    bool right = false;
    bool attack = false;
    bool timeSet = false;
    int width1;
    int height1;
    uint16_t stop;
    int8_t coin = 0;
    const unsigned short* array1;

    int width2;
    int height2;
    const unsigned short* array2;

    _enemy(int8_t c, int x1,int y1,uint8_t health1, int w1, int h1,int w2, int h2,const unsigned short* arr1,const unsigned short* arr2, uint16_t s){
        coin = c;
        x=x1;
        curx = x1;
        y=y1;
        cury = y1;
        health=health1;
        alive=true;
        stop = s;
        width1 = w1;
        height1 = h1;
        array1 = arr1;
        width2 = w2;
        height2 = h2;
        array2 = arr2;

    }

    void set(int x1,int y1,uint8_t health1, int w1, int h1,int w2, int h2,const unsigned short* arr1,const unsigned short* arr2){
        x=x1;
        y=y1;
        health=health1;
        alive=true;
        width1 = w1;
        height1 = h1;
        array1 = arr1;
        width2 = w2;
        height2 = h2;
        array2 = arr2;

    }


    void track(const _player& play,uint8_t speed){
//        background(x,y,width1,height1,bg);
        up = false; down = false; left = false; right = false; attack = false;

        if(!alive) return;

        if (play.x>this->x) {
            right = true;
         //   this->x+=speed;
        }
        if (play.y>this->y) {
            down = true;
        //    this->y+=speed;
        }
        if (play.x<this->x) {
        //    this->x-=speed;
            left = true;
        }
        if (play.y<this->y ) { //&& this->y>32+height2
            up = true;
        //    this->y-=speed;
        }
        if ((std::sqrt(std::pow(play.x - this->x, 2) + std::pow(play.y - this->y, 2))) < 18) {
            attack = true;
            if (!timeSet) {
                setupTimer();
                enemyStopTime = stop;
                timeSet = true;
            }

        }
        background(x,y,width2,height2,bg);
        if (right) {
            if (moveWait)
                ST7735_drawC(x,y,array2,width2,height2);
            else
                ST7735_drawC(x,y,array1,width1,height1);
        }
        else {
            if(moveWait)
                ST7735_invert(x,y,array2,width2,height2);
            else
                ST7735_invert(x,y,array2,width2,height2); //ST7735_invert(x,y,array1,width1,height1);
        }


    }


    void draw(const _player& play, bool p){
        //if (!alive) return;

        if (!p && (attack || timeSet)) { //

            if (!timerDone) return;
            curx =x;
            cury = y;
            timerDone = false;
            timeSet = false;
            speed=1;
            if ((std::sqrt(std::pow(play.x - this->x, 2) + std::pow(play.y - this->y, 2))) >= 18) return;
            background(x,y,width2,height2,bg);
            x=play.x,y=play.y;
            if (down)
                y -=play.height1;
            if (left)
                x +=play.width1;
            ST7735_drawC(x,y,array1,width1,height1);

           // attack = false;
        }
        else {
            if (p) {
                speed=0;
                up = false;
                down = false;
                right = false;
                left = false;
            }
            if (timeSet) speed = 0;
            if (up)
                y-=speed;
            if (down)
                y+=speed;
            if (!left) {
                x+=speed;
                ST7735_drawC(x,y,array1,width1,height1);
            }
            else {
                x-=speed;
                ST7735_invert(x,y,array1,width1,height1);
            }
            curx =x;
            cury = y;
            speed = 1;
        }

    }
    void draw2(_player& play){
        if (attack) {
            play.pdraw();
            x = curx;
            y = cury;
            ST7735_drawC(x,y,array2,width2,height2);
            play.health-=1;
            PrintHeart();
            attack = false;
        }
        else {
            if (timeSet) speed = 0;
            if (up)
                y-=speed;
            if (down)
                y+=speed;
            if (!left) {
                x+=speed;
                ST7735_drawC(x,y,array2,width2,height2);
            }
            else {
                x-=speed;
                ST7735_invert(x,y,array2,width2,height2);
            }
        }
        curx= x;
        cury = y;
        speed = 1;
    }
    bool hit(_player& play, uint8_t sposx, uint8_t sposy, uint8_t sheight) {
        if (!hitbox) return false;
        if (right1) {
            if (x <= sposx +sheight+1 && x>=play.x && y-height2 <= sposy && (y >= play.y - play.height2)) {
                schoice = 2;
                Sound_Start(7165);
                health -= play.attack;
                draw(play,true);
          //      return true;
            }
        }
        else {
            if(x >= sposx -sheight-1-width2 && x<=play.x && x<=play.x && y-height2 <= sposy && (y >= play.y - play.height2)) {
                schoice = 2;
                Sound_Start(7165);
            health -= play.attack;

            draw(play,true);
           // return true;
        }
        }
        if (health<=0) {
            schoice = 2;
            Sound_Start(7165);
            background(x,y,width2,height2,bg);
            background(x,y,width1,height1,bg);
            play.pdraw();
            return true;
        }

        return false;
    }
};

class _boss {
public:
    int x;
    int y;
    int health;
    bool alive;

    int width1;
    int height1;
    const unsigned short* array1;

    int width2;
    int height2;
    const unsigned short* array2;

    _boss(int x1,int y1,uint8_t health1, int w1, int h1,int w2, int h2,const unsigned short* arr1,const unsigned short* arr2){
        x=x1;
        y=y1;
        health=health1;
        alive=true;
        width1 = w1;
        height1 = h1;
        array1 = arr1;
        width2 = w2;
        height2 = h2;
        array2 = arr2;
    }



};


void Level1();

#endif /* GAMESTUFF_H_ */




