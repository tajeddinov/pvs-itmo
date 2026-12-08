#include "code_lock.h"
#include "button.h"
#include "eeprom.h"
#include "led.h"
#include "oled.h"
#include "serial.h"
#include "stm32f4xx_hal.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#define SHOW_MS 5000u
#define TIMEOUT_MS 15000u
#define MAX_CODE 8u
#define DEFAULT_CODE "ITMO2026"
static enum { INPUT, OPEN, ALARM, NEW_CODE, CONFIRM } state;
static char code[9], new_code[9], typed[9], line[40];
static unsigned pos, failures, line_len, new_len;
static uint32_t since;
static bool screen_dirty, oled_ok;
static uint32_t frame_window_start;
static unsigned frame_count, display_fps;
static const char *status="ENTER CODE";
static void say(const char *s){serial_puts(s);serial_puts("\r\n");}
static bool valid_code(const char *s)
{
    size_t n=strlen(s); if(n<1||n>8)return false;
    for(size_t i=0;i<n;i++)if(!((s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9')))return false;
    return true;
}
static void upper(char *s){for(;*s;s++)*s=(char)toupper((unsigned char)*s);}
static uint8_t check(const uint8_t *r){uint8_t v=0x5a;for(unsigned i=0;i<11;i++)v=(uint8_t)((v<<1)|(v>>7))^r[i];return v;}
static bool load_code(void)
{
    uint8_t r[12];
    if(!eeprom_read(0,r,sizeof r))return false;
    if(r[0]!=0x4c||r[1]!=0x33||r[2]<1||r[2]>8||r[11]!=check(r))return false;
    memcpy(code,r+3,r[2]);code[r[2]]=0;
    return valid_code(code);
}
static bool save_code(const char *s)
{
    uint8_t r[12]={0};r[0]=0x4c;r[1]=0x33;r[2]=(uint8_t)strlen(s);
    memcpy(r+3,s,r[2]);r[11]=check(r);
    if(!eeprom_write(0,r,sizeof r))return false;
    uint8_t verify[12];return eeprom_read(0,verify,sizeof verify)&&memcmp(r,verify,sizeof r)==0;
}
void code_lock_display(unsigned frame_number)
{
    if(!oled_ok)return;
    screen_dirty=false;oled_clear();
    oled_text(0,0,"CODE LOCK");
    char counter[3]={(char)('0'+(frame_number/10u)%10u),(char)('0'+frame_number%10u),0};
    oled_text(110,0,counter);
    oled_text(0,2,"INPUT:");
    oled_text(0,3,typed);
    oled_text(0,5,"STATUS:");
    oled_text(0,6,status);
    oled_ok=oled_show();
    if(!oled_ok){say("ERR OLED");return;}
    frame_count++;
    uint32_t now=HAL_GetTick();
    uint32_t elapsed=now-frame_window_start;
    if(elapsed>=1000u){
        display_fps=(unsigned)(frame_count*1000u/elapsed);
        frame_count=0;
        frame_window_start=now;
    }
}
static void reset_input(void){pos=0;typed[0]=0;state=INPUT;status="ENTER CODE";screen_dirty=true;}
static void key(char c,uint32_t now)
{
    if(state!=INPUT){say("ERR BUSY");return;}
    if(!isalnum((unsigned char)c)){say("ERR KEY");return;}
    c=(char)toupper((unsigned char)c);
    if(pos==0)since=now;
    typed[pos]=c;typed[pos+1]=0;screen_dirty=true;
    if(c!=code[pos]){
        failures++;status="WRONG CODE";
        if(failures>=3){state=ALARM;failures=0;since=now;led_blink(LED_RED,LED_FOREVER,100);say("ALARM");}
        else {led_blink(LED_RED,1,400);say("WRONG");}
        pos=0;return;
    }
    led_blink(LED_YELLOW,1,150);pos++;
    if(code[pos]==0){state=OPEN;since=now;failures=0;led_set(LED_GREEN,true);status="ACCESS GRANTED";say("OPEN");}
    else {status="CORRECT KEY";say("OK");}
}
static void handle(char *s,uint32_t now)
{
    if(strcmp(s,"PING")==0){say("PONG L4 V5");return;}
    if(strcmp(s,"FPS")==0){char response[16];snprintf(response,sizeof response,"FPS %u",display_fps);say(response);return;}
    if(strcmp(s,"STATUS")==0){say(state==OPEN?"OPEN":state==ALARM?"ALARM":state==CONFIRM?"CONFIRM":state==NEW_CODE?"NEW CODE":"READY");return;}
    if(strncmp(s,"KEY ",4)==0&&s[4]&&s[5]==0){key(s[4],now);return;}
    if(strcmp(s,"BEGIN")==0){if(state!=INPUT){say("ERR BUSY");return;}state=NEW_CODE;new_len=0;status="NEW CODE";typed[0]=0;screen_dirty=true;say("NEW CODE READY");return;}
    if(strncmp(s,"NEW ",4)==0){
        if(state!=NEW_CODE){say("ERR STATE");return;}
        strncpy(new_code,s+4,8);new_code[8]=0;upper(new_code);
        if(strlen(s+4)>8||!valid_code(new_code)){say("ERR CODE");return;}
        new_len=(unsigned)strlen(new_code);strcpy(typed,new_code);state=CONFIRM;status="CONFIRM NEW";screen_dirty=true;say("CONFIRM Y OR N");return;
    }
    if(strncmp(s,"CONFIRM ",8)==0){
        if(state!=CONFIRM){say("ERR STATE");return;}
        if(strcmp(s+8,"Y")==0){
            if(save_code(new_code)){memcpy(code,new_code,new_len+1);say("SAVED");reset_input();}
            else {say("ERR EEPROM WRITE");status="EEPROM ERROR";screen_dirty=true;}
        }else if(strcmp(s+8,"N")==0){say("CANCELED");reset_input();}
        else say("ERR CONFIRM");
        return;
    }
    say("ERR COMMAND");
}
void code_lock_init(void)
{
    state=INPUT;pos=failures=line_len=0;typed[0]=0;status="ENTER CODE";screen_dirty=true;
    frame_window_start=HAL_GetTick();frame_count=display_fps=0;
    oled_ok=oled_init();
    if(!oled_ok)say("ERR OLED INIT");
    if(!load_code()){
        strcpy(code,DEFAULT_CODE);
        if(!save_code(code)){say("ERR EEPROM INIT");status="EEPROM ERROR";}
    }
    say("READY L4 V5");code_lock_display(0);
}
void code_lock_process(void)
{
    uint32_t now=HAL_GetTick();
    if(button_get_event()!=BUTTON_NONE){serial_set_interrupts(!serial_interrupts_enabled());say(serial_interrupts_enabled()?"UART IRQ ON":"UART IRQ OFF");}
    if(state==INPUT&&pos&&now-since>=TIMEOUT_MS){led_blink(LED_YELLOW,1,800);say("TIMEOUT");reset_input();}
    if(state==OPEN&&now-since>=SHOW_MS){led_set(LED_GREEN,false);say("CLOSED");reset_input();}
    if(state==ALARM&&now-since>=SHOW_MS){led_set(LED_RED,false);say("READY");reset_input();}
    char c;
    if(serial_getc(&c)){
        if(c=='\n'||c=='\r'){
            if(line_len){line[line_len]=0;handle(line,now);line_len=0;}
        }else if(line_len<sizeof line-1){line[line_len++]=c;}
        else {line_len=0;say("ERR LINE TOO LONG");}
    }
}
