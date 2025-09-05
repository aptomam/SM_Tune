
#include <ESP32Encoder.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <vector>
#include <Preferences.h>

#define PRG_NAME "SM_Tune"
#define PRG_VERS "0_61"

#define ANA_LOOPTIME 150
#define ENC_LOOPTIME 100
#define STR_DELAY 500
#define ULONG_MAX_VALUE 0xFFFFFFFF
#define SERIAL_BAUD 115200
#define SMI_IMPCNT_DEF 0
#define SMC_IMPCNT_DEF 0
#define SMI_IMPTRG_DEF 0
#define SMC_IMPTRG_DEF 0
#define SMC_POSMAX_DEF (3000)
#define SMI_POSMAX_DEF (1600*64)
#define DIR_LEFT LOW
#define DIR_RIGHT HIGH
#define SMI_DCHG_CNT 8      // Direction change count for Inductor
#define SMC_DCHG_CNT 8      // Direction change count for Capacitor


bool hand_control = false;

unsigned long enc_vtime_start = 0;
int32_t enc_lastcnt = 0; 
unsigned int frlist_curr = 0;
uint8_t cursor_pos = 0;
uint8_t cursor_blink_cnt = 0;
uint8_t character_pos = 0;

uint8_t blink_cnt = 0;

unsigned long enclow_st = 0;      // encoder switch low start time
unsigned long anames_st = 0;      // analog measure start time

int analog_FWD_RAW;
int analog_REV_RAW;

uint8_t butts_state_prev = 0;

char namechars[11] = "0123456789";

enum ENC_STATE_T {
  ES_NONE,
  ES_SWON,
  ES_EDITCSEL,      // Edit character selection
  ES_EDITCSS,       // Edit character setting start
  ES_EDITCSET,       // Edit character setting
  ES_EDITCSEND      // Edit character set end
};

enum ENC_STATE_T enc_state = ES_NONE;

struct frnode_t {
  char name[6];
  unsigned int pos_L;
  unsigned int pos_C;
};

std::vector<frnode_t> fr_list;


struct ST_Motor_t {
 unsigned int imp_cnt;
 unsigned int imp_target;
 unsigned int pos;
 unsigned int pos_max;
 bool direction;
 bool dirchange;
 unsigned int dir_change_cnt;

};

ST_Motor_t SM_Ind;
ST_Motor_t SM_Cap;



// 0..5 oszlop balról töltve (5×8), felső és alsó sor üres
byte CG_0[8] = {B00000,B00000,B00000,B00000,B00000,B00000,B00000,B00000};
byte CG_1[8] = {B00000,B10000,B10000,B10000,B10000,B10000,B00000,B00000};
byte CG_2[8] = {B00000,B11000,B11000,B11000,B11000,B11000,B00000,B00000};
byte CG_3[8] = {B00000,B11100,B11100,B11100,B11100,B11100,B00000,B00000};
byte CG_4[8] = {B00000,B11110,B11110,B11110,B11110,B11110,B00000,B00000};
byte CG_5[8] = {B00000,B11111,B11111,B11111,B11111,B11111,B00000,B00000};
