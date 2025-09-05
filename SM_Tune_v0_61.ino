
#include "SM_Tune.h"

//---------------------------------
// PIN mapping
// Uj verzio


#define AnalogPIN_FWD  36    // FORward GPIO36 -> ADC1_0 
#define AnalogPIN_REF  39    // REFlected GPIO39 -> ADC1_3

#define ButtonCRR 34  // Button ->  Capacitor Rotate Right
#define ButtonCRL 35  // Button ->  Capacitor Rotate Left
#define ButtonLRR 32  // Button ->  Inductor Rotate Right
#define ButtonLRL 33  // Button ->  Inductor Rotate Left

#define StepPin_L 23
#define StepPin_C 22
#define EnablePin_L 21
#define EnablePin_C 19
#define DirectionPin_L 18  // HIGH = rotate right -> ++, LOW = rotate left -> --
#define DirectionPin_C 5

#define ENC_A 13
#define ENC_B 14
#define ENC_S 15  // encoder switch

#define I2C_SCL 4
#define I2C_SDA 16

//---------------------------------

#define FWD_MAXVOLTAGE (2.5)    // forward max voltage [V]
#define REF_MAXVOLTAGE (0.5)    // reflected max voltage [V]

#define motor_freql (2000)  // in Hz
#define motor_freqc (50)  // in Hz

//---------------------------------

#define FWD_MAXV_RAW ((FWD_MAXVOLTAGE / 3.3) * 4095)
#define REF_MAXV_RAW ((REF_MAXVOLTAGE / 3.3) * 4095)




#define motor_freql_us (500000 / motor_freql)
#define motor_freqc_us (500000 / motor_freqc)

hw_timer_t* stepTimer_L;
hw_timer_t* stepTimer_C;

LiquidCrystal_I2C lcd(0x27, 16, 2);
ESP32Encoder encoder;
Preferences prefs;

//-----------------------------------
void IRAM_ATTR toggleStepPin_L() {

  bool current_pin_state = digitalRead(StepPin_L);
  
  if(hand_control == true)
  {
   if(SM_Ind.direction == DIR_LEFT && SM_Ind.pos > 0)
   {
    digitalWrite(DirectionPin_L, SM_Ind.direction);
    digitalWrite(StepPin_L, !current_pin_state);
    if (current_pin_state)  // 0 -> 1 positive edge
    {
     SM_Ind.pos--;
    }    

   }
   if(SM_Ind.direction == DIR_RIGHT && SM_Ind.pos < SM_Ind.pos_max)
   {
    digitalWrite(DirectionPin_L, SM_Ind.direction);
    digitalWrite(StepPin_L, !current_pin_state);
    if (current_pin_state)  // 0 -> 1 positive edge
    {
     SM_Ind.pos++;
    }    
   }
   
  }
  else
  {
   digitalWrite(StepPin_L, !current_pin_state);

   if (current_pin_state)  // 0 -> 1 positive edge
   {
    SM_Ind.imp_cnt++;

    if (SM_Ind.dirchange == true) {
      SM_Ind.dir_change_cnt--;
      if (SM_Ind.dir_change_cnt == 0) SM_Ind.dirchange = false;
    } else {
      if (SM_Ind.direction == DIR_RIGHT) {
        if (SM_Ind.pos < SM_Ind.pos_max) SM_Ind.pos++;
        else SM_Ind.imp_target = 0;
      } else  // SM_Ind.direction == DIR_LEFT
      {
        if (SM_Ind.pos > 0) SM_Ind.pos--;
        else SM_Ind.imp_target = 0;
      }
    }
   }

   if (SM_Ind.imp_cnt >= SM_Ind.imp_target) {
    //timerAlarmDisable(stepTimer_L);
    timerStop(stepTimer_L);
    digitalWrite(StepPin_L, LOW);  // biztonságos leállítás
    digitalWrite(EnablePin_L, HIGH);
    SM_Ind.imp_cnt = 0;
   }
  }
}
//-----------------------------------
void IRAM_ATTR toggleStepPin_C() {

  bool current_pin_state = digitalRead(StepPin_C);
  
  if(hand_control == true)
  {
    if(SM_Cap.direction == DIR_LEFT && SM_Cap.pos > 0)
   {
    digitalWrite(DirectionPin_C, SM_Cap.direction);
    digitalWrite(StepPin_C, !current_pin_state);
    if (current_pin_state)  // 0 -> 1 positive edge
    {
     SM_Cap.pos--;
    }    

   }
   if(SM_Cap.direction == DIR_RIGHT && SM_Cap.pos < SM_Cap.pos_max)
   {
    digitalWrite(DirectionPin_C, SM_Cap.direction);
    digitalWrite(StepPin_C, !current_pin_state);
    if (current_pin_state)  // 0 -> 1 positive edge
    {
     SM_Cap.pos++;
    }    
   }

  }
  else
  {
   digitalWrite(StepPin_C, !current_pin_state);

   if (current_pin_state)  // 0 -> 1 positive edge
   {
    SM_Cap.imp_cnt++;

    if (SM_Cap.dirchange == true) {
      SM_Cap.dir_change_cnt--;
      if (SM_Cap.dir_change_cnt == 0) SM_Cap.dirchange = false;
    } else {
      if (SM_Cap.direction == DIR_RIGHT) {
        if (SM_Cap.pos < SM_Cap.pos_max) SM_Cap.pos++;
        else SM_Cap.imp_target = 0;
      } else  // SM_Cap.direction == DIR_LEFT
      {
        if (SM_Cap.pos > 0) SM_Cap.pos--;
        else SM_Cap.imp_target = 0;
      }
    }
   }

   if (SM_Cap.imp_cnt >= SM_Cap.imp_target) {
    //timerAlarmDisable(stepTimer_C);
    timerStop(stepTimer_C);
    digitalWrite(StepPin_C, LOW);  // biztonságos leállítás
    digitalWrite(EnablePin_C, HIGH);
    SM_Cap.imp_cnt = 0;
   }
  }
}

//-----------------------------------
// SETUP

void setup() {

  delay(STR_DELAY);
  Serial.begin(SERIAL_BAUD);
  Serial.printf("\nStart: %s", PRG_NAME);
  Serial.printf("  Version: %s\n", PRG_VERS);
  Serial.printf("cpu_freq = %d MHz\n", getCpuFrequencyMhz());

  Init_GPIO();
  Init_vars();
  Init_Timers();
  Init_LCD();
  Init_Encoder();

  //SM_Ind.imp_target = 5;
  timerAlarmEnable(stepTimer_L);

  //SM_Cap.imp_target = 3;
  timerAlarmEnable(stepTimer_C);

  //----------------
  // FOR TESTING

  load_frList(fr_list); // új ESP-nél először kivenni aztán vissza
  
  // AddNode_To_frlist("14293", 10, 20);  // új ESP-nél először betenni aztán vissza
  // AddNode_To_frlist(" 3550", 40, 36);  // új ESP-nél először betenni aztán vissza
  // AddNode_To_frlist(" 3620", 60, 76);  
  // AddNode_To_frlist(" 3775", 80, 16);  
  // AddNode_To_frlist(" 7097", 40, 36);  
  
  Serial.printf("fr_list count: %d\n", fr_list.size());
  print_frnode_name();       // új ESP-nél először kivenni aztán vissza 
  //save_frList(fr_list);    // új ESP-nél először betenni aztán vissza

  //
  //----------------
}

//-----------------------------------
// Init Variables

void Init_vars() {

  bool lok = load_SM();
  if(lok == false)
  {
   Serial.println("SM datas-> Failed to restore data from eeprom, load defaults..");
   SM_Ind.imp_cnt = SMI_IMPCNT_DEF;
   SM_Cap.imp_cnt = SMC_IMPCNT_DEF;
   SM_Ind.imp_target = SMI_IMPTRG_DEF;
   SM_Cap.imp_target = SMC_IMPTRG_DEF;
   SM_Ind.pos_max = SMI_POSMAX_DEF;
   SM_Cap.pos_max = SMC_POSMAX_DEF;
   SM_Ind.direction = DIR_RIGHT;
   SM_Cap.direction = DIR_RIGHT;
   SM_Ind.dirchange = false;
   SM_Cap.dirchange = false;
   SM_Ind.dir_change_cnt = SMI_DCHG_CNT;
   SM_Cap.dir_change_cnt = SMC_DCHG_CNT;
  }
  else
  {
   Serial.println("SM datas loaded from EEPROM -> OK");
  }
  enc_vtime_start = 0;
  enc_lastcnt = 0;
  //frlist_curr = 0;
  load_frlist_curr();

  enc_state = ES_NONE;
  cursor_pos = 0;
  enclow_st = 0;
  anames_st = 0; 

  butts_state_prev = 0;
  hand_control = false;
}

//-----------------------------------
// Init Timers

void Init_Timers() {
  Serial.println("Init Timers");
  stepTimer_L = timerBegin(0, 80, true);
  timerAttachInterrupt(stepTimer_L, &toggleStepPin_L, true);
  timerAlarmWrite(stepTimer_L, motor_freql_us, true);  // pl. 1000 usec

  stepTimer_C = timerBegin(1, 80, true);
  timerAttachInterrupt(stepTimer_C, &toggleStepPin_C, true);
  timerAlarmWrite(stepTimer_C, motor_freqc_us, true);  // pl. 1000 usec
}

//-----------------------------------
//

void Init_LCD() {
  Serial.println("Init LCD");
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  lcd.init();
  lcd.backlight();

  // CGRAM feltöltés (0..5: részleges karakterek)
  lcd.createChar(0, CG_0);
  lcd.createChar(1, CG_1);
  lcd.createChar(2, CG_2);
  lcd.createChar(3, CG_3);
  lcd.createChar(4, CG_4);
  lcd.createChar(5, CG_5);

  lcd.setCursor(0, 0);
  lcd.print("I2C LCD ini rdy.");
  delay(500);
  lcd.clear();
  lcd.setCursor(6, 0);
  lcd.print("FWD");
  lcd.setCursor(1, 1);
  lcd.print("kHz  REF");

  for(int i = 0; i < 35; i++)
  {
   drawBar(9, 0, i); 
   drawBar(9, 1, 35-i);
   delay(5);
  }
}
//-----------------------------------
//
void Init_Encoder() {
  Serial.println("Init_Encoder");
  ESP32Encoder::useInternalWeakPullResistors = puType::up;
  encoder.attachHalfQuad(ENC_A, ENC_B);
  encoder.clearCount();
}

//-----------------------------------
// Init GPIO

void Init_GPIO() {
  Serial.println("Init GPIO");
  pinMode(ENC_S, INPUT_PULLUP);
  pinMode(StepPin_L, OUTPUT);
  pinMode(StepPin_C, OUTPUT);
  pinMode(EnablePin_L, OUTPUT);
  pinMode(EnablePin_C, OUTPUT);
  pinMode(DirectionPin_L, OUTPUT);
  pinMode(DirectionPin_C, OUTPUT);
  pinMode(ButtonCRR, INPUT);
  pinMode(ButtonCRL, INPUT);
  pinMode(ButtonLRR, INPUT);
  pinMode(ButtonLRL, INPUT);


  digitalWrite(StepPin_L, LOW);
  digitalWrite(StepPin_C, LOW);
  digitalWrite(EnablePin_L, LOW);
  digitalWrite(EnablePin_C, LOW);
  digitalWrite(DirectionPin_L, LOW);
  digitalWrite(DirectionPin_C, LOW);
}
//----------------------------------
//

void AddNode_To_frlist(char* name, unsigned int pos_L, unsigned int pos_C) {
  frnode_t frnode;
  frnode.pos_C = pos_C;
  frnode.pos_L = pos_L;
  strncpy(frnode.name, name, 5);
  frnode.name[5] = '\0';

  fr_list.push_back(frnode);
}

void RemNode_From_frlist(unsigned int indx) {
  fr_list.erase(fr_list.begin() + indx);
}
//-----------------------------------
// fr_list
// save to EEPROM

void save_frList(const std::vector<frnode_t>& fr_list) {
  prefs.begin("frstore", false);  // namespace
  uint32_t count = fr_list.size();
  prefs.putUInt("count", count);
  if (count > 0) {
    prefs.putBytes("data", fr_list.data(), count * sizeof(frnode_t));
  } else {
    prefs.remove("data");
  }
  prefs.end();
}

//-----------------------------------
// fr_list
// load from EEPROM

void load_frList(std::vector<frnode_t>& fr_list) {
  prefs.begin("frstore", true);
  uint32_t count = prefs.getUInt("count", 0);
  count = (count > 20) ? 20 : count;  // max 20 elem
  fr_list.resize(count);
  if (count > 0) {
    prefs.getBytes("data", fr_list.data(), count * sizeof(frnode_t));
  }
  prefs.end();
}
//-----------------------------------
// SM_Ind, SM_Cap to eeprom

void save_SM()
{
  prefs.begin("motors", false);
  prefs.putBytes("ind", &SM_Ind, sizeof(SM_Ind));
  prefs.putBytes("cap", &SM_Cap, sizeof(SM_Cap));
  prefs.end();
}

//-----------------------------------
// SM_Ind, SM_Cap from eeprom

bool load_SM()
{
  prefs.begin("motors", true);
  bool ok = true;
  ok &= prefs.getBytes("ind", &SM_Ind, sizeof(SM_Ind)) == sizeof(SM_Ind);
  ok &= prefs.getBytes("cap", &SM_Cap, sizeof(SM_Cap)) == sizeof(SM_Cap);
  prefs.end();
  return ok;
}
//-----------------------------------
//

void save_frlist_curr()
{
 prefs.begin("motors", false);
 prefs.putUInt("frlist_curr", frlist_curr);
 prefs.end();
}
//-----------------------------------
//

void load_frlist_curr()
{
  prefs.begin("motors", true);
  bool ok = true;
  ok &= prefs.getUInt("frlist_curr", frlist_curr);
  prefs.end();
}

//-----------------------------------
// cursor blink

void cursor_blink(char blc)
{
 frnode_t frnode;

 cursor_blink_cnt++;
 if(cursor_blink_cnt == 5)
 {
   lcd.setCursor(cursor_pos, 0);
   lcd.print(blc);
 }
 if(cursor_blink_cnt == 10)
 {
   cursor_blink_cnt = 0;
   frnode = fr_list[frlist_curr];
   lcd.setCursor(0, 0);
   lcd.print(frnode.name);
  }
}
//-----------------------------------
//

void print_frnode_name()
{
  frnode_t frnode;
  frnode = fr_list[frlist_curr];
  lcd.setCursor(0, 0);
  lcd.print(frnode.name);
}
//-----------------------------------
//

// n: 0..35 “pixel”; (col,row): kezdőpozíció
void drawBar(uint8_t col, uint8_t row, uint8_t n) 
{
  if (n > 35) n = 35;
  uint8_t full = n / 5; // teljes blokkok
  uint8_t rem = n % 5; // 0..4 maradék oszlop

  lcd.setCursor(col, row);
  for (uint8_t i = 0; i < 7; i++) {
    if (i < full) lcd.write(byte(5)); // teljes
    else if (i == full) lcd.write(byte(rem)); // részleges (0 = üres)
    else lcd.write(byte(0)); // üres
  }
}
//-----------------------------------
void timerStopC()
{
    timerStop(stepTimer_C);
    digitalWrite(StepPin_C, LOW);  // biztonságos leállítás
    digitalWrite(EnablePin_C, HIGH);
    SM_Cap.imp_cnt = 0;
    save_SM();
}
//-----------------------------------
void timerStopL()
{
    timerStop(stepTimer_L);
    digitalWrite(StepPin_L, LOW);  // biztonságos leállítás
    digitalWrite(EnablePin_L, HIGH);
    SM_Ind.imp_cnt = 0;
    save_SM();
}
//-----------------------------------

void check_Butt_new_state(uint8_t bstate)
{

switch(bstate)
  {     //C C L L
        //R L R L
    case B0000:
     hand_control = false;
    break;

    case B1000:   // Cap Rot Right
     SM_Cap.direction = DIR_RIGHT;
     hand_control = true;
     Serial.println("Cap Rot Right");
     //timerAlarmEnable(stepTimer_C);
     digitalWrite(EnablePin_C, LOW);
     timerStart(stepTimer_C);
    break;

    case B0100:   // Cap Rot Left
     SM_Cap.direction = DIR_LEFT;
     hand_control = true;
     Serial.println("Cap Rot Left");
     //timerAlarmEnable(stepTimer_C);
     digitalWrite(EnablePin_C, LOW);
     timerStart(stepTimer_C);
    break;

    case B0010:  // Ind Rot Right
     SM_Ind.direction = DIR_RIGHT;
     hand_control = true;
     Serial.println("Ind Rot Right");
     //timerAlarmEnable(stepTimer_L);
     digitalWrite(EnablePin_L, LOW);
     timerStart(stepTimer_L);
    break;

    case B0001:  // Ind Rot Left
     SM_Ind.direction = DIR_LEFT;
     hand_control = true;
     Serial.println("Ind Rot Left");
     //timerAlarmEnable(stepTimer_L);
     digitalWrite(EnablePin_L, LOW);
     timerStart(stepTimer_L);
    break;

    case B1100:  // Cap pos set NULL
     SM_Cap.pos = 0;
     Serial.println("Cap pos set NULL");
    break;

    case B0011:  // Ind pos set NULL
     SM_Ind.pos = 0;
     Serial.println("Ind pos set NULL");
    break;
    
    default:
     Serial.println("check_Butt_new_state: default");
    break;

  }



}
//-----------------------------------
// MAIN

void loop() {
  unsigned long timenow_ms = millis();
  bool encst = digitalRead(ENC_S);
  int32_t enc_count;
  frnode_t frnode;
  unsigned long swon_time;
  uint8_t butts_state;
  //Serial.printf("encst: [ %d ]\n", encst);

  //-------------------
  // Read rot buttons
 
  butts_state = (digitalRead(ButtonCRR)) ? 0 : 1;
  butts_state = butts_state << 1;
  butts_state |= (digitalRead(ButtonCRL)) ? 0 : 1;
  butts_state = butts_state << 1;
  butts_state |= (digitalRead(ButtonLRR)) ? 0 : 1;
  butts_state = butts_state << 1;
  butts_state |= (digitalRead(ButtonLRL)) ? 0 : 1;


  if(butts_state_prev != butts_state)
  {
   Serial.printf("butts_state: %d\n", butts_state);
   switch(butts_state_prev)
   {      //C C L L
         //R L R L
    case B0000:
      check_Butt_new_state(butts_state);
    break;
    
    case B1000:   // Cap Rot Right
      timerStopC();
      hand_control = false;
      Serial.printf("SM_Cap.pos: %d\n", SM_Cap.pos);
      check_Butt_new_state(butts_state);
    break;


    case B0100:   // Cap Rot Left
      timerStopC();
      hand_control = false;
      Serial.printf("SM_Cap.pos: %d\n", SM_Cap.pos);
      check_Butt_new_state(butts_state);
    break;
    

    case B0010:  // Ind Rot Right
      timerStopL();
      hand_control = false;
      Serial.printf("SM_Ind.pos: %d\n", SM_Ind.pos);
      check_Butt_new_state(butts_state);
    break;


    case B0001:  // Ind Rot Left
      timerStopL();
      hand_control = false;
      Serial.printf("SM_Ind.pos: %d\n", SM_Ind.pos);
      check_Butt_new_state(butts_state);
    break;

    case B1100:  // Cap pos set NULL
      check_Butt_new_state(butts_state);
    break;

    case B0011:  // Ind pos set NULL
      check_Butt_new_state(butts_state);
    break;
    
    default:
    break;

   } 


   butts_state_prev = butts_state;
  }

    

  //-------------------
  // analog read

   if((timenow_ms - anames_st) > ANA_LOOPTIME)
   {
    anames_st = timenow_ms;
    analog_FWD_RAW = analogRead(AnalogPIN_FWD);
    analog_REV_RAW = analogRead(AnalogPIN_REF);

    // FWD_MAXV_RAW
    // REF_MAXV_RAW

    double FWD_dbl = ((double)analog_FWD_RAW / FWD_MAXV_RAW) * 35;
    double REF_dbl = ((double)analog_REV_RAW / REF_MAXV_RAW) * 35;

    drawBar(9, 0, (int)FWD_dbl); 
    drawBar(9, 1, (int)REF_dbl); 
    

   }


  //-------------------
  //-------------------
  switch (enc_state) 
  {
    case ES_NONE:
      if (encst == LOW) 
      {
        enclow_st = timenow_ms;
        enc_state = ES_SWON;
      } 
      else 
      {
        if ((timenow_ms - enc_vtime_start) >= ENC_LOOPTIME) 
        {
          enc_vtime_start = millis();
          enc_count = (int32_t)encoder.getCount();

          if (enc_lastcnt != enc_count) 
          {

            Serial.printf("enc_count: %d\n", enc_count);

            if (fr_list.size() > 1) 
            {
              if (enc_count > enc_lastcnt) frlist_curr = (frlist_curr < (fr_list.size() - 1)) ? (frlist_curr + 1) : frlist_curr;
              else frlist_curr = (frlist_curr > 0) ? (frlist_curr - 1) : 0;

              frnode = fr_list[frlist_curr];

              Serial.printf("name: %s  C:%d   L:%d\n", frnode.name, frnode.pos_C, frnode.pos_L);
             
              print_frnode_name();
              
            }

            enc_lastcnt = enc_count;
          }
        }
      }



      break;
    //-----------------

    case ES_SWON:

      if (encst == HIGH) 
      {
        swon_time = timenow_ms - enclow_st;
        if (swon_time < 2000)  // below 2 sec -> SET
        {    
          if(cursor_pos == 0)
          {
           Serial.println("SET");
            Serial.printf("current pos L: %d\n", SM_Ind.pos);
            Serial.printf(" target pos L: %d\n", fr_list[frlist_curr].pos_L);

            Serial.printf("current pos C: %d\n", SM_Cap.pos);
            Serial.printf(" target pos C: %d\n", fr_list[frlist_curr].pos_C);

            if(fr_list[frlist_curr].pos_L < SM_Ind.pos)
            {
             Serial.println("rotate L: LEFT");
             SM_Ind.direction = DIR_LEFT; // SM_Ind.pos--
             SM_Ind.imp_target = SM_Ind.pos - fr_list[frlist_curr].pos_L;
            }
            else
            {
             Serial.println("rotate L: RIGHT");
             SM_Ind.direction = DIR_RIGHT; // SM_Ind.pos++
             SM_Ind.imp_target = fr_list[frlist_curr].pos_L - SM_Ind.pos;
            }

            if(fr_list[frlist_curr].pos_C < SM_Cap.pos)
            {
             Serial.println("rotate C: LEFT");
             SM_Cap.direction = DIR_LEFT; // SM_Ind.pos--
             SM_Cap.imp_target = SM_Cap.pos - fr_list[frlist_curr].pos_C;
            }
            else
            {
             Serial.println("rotate C: RIGHT");
             SM_Cap.direction = DIR_RIGHT; // SM_Ind.pos++
             SM_Cap.imp_target = fr_list[frlist_curr].pos_C - SM_Cap.pos;
            }




            Serial.printf("target imp L: %d\n", SM_Ind.imp_target);
            Serial.printf("target imp C: %d\n", SM_Cap.imp_target);
            
            hand_control = false;
            digitalWrite(EnablePin_L, LOW);
            digitalWrite(DirectionPin_L, SM_Ind.direction);
            timerStart(stepTimer_L);
            digitalWrite(EnablePin_C, LOW);
            digitalWrite(DirectionPin_C, SM_Cap.direction);
            timerStart(stepTimer_C);

            save_frlist_curr();

           enc_state = ES_NONE;
          }
          else
          {
            if(cursor_pos == 5)
            {
              for(int i=0; i < 5; i++)
              {
               if(fr_list[frlist_curr].name[i] == '0' || fr_list[frlist_curr].name[i] == ' ') fr_list[frlist_curr].name[i] = ' ';
               else break;  
              }
              if(fr_list[frlist_curr].name[4] == ' ') fr_list[frlist_curr].name[4] = '0';

              print_frnode_name();
              fr_list[frlist_curr].pos_L = SM_Ind.pos;
              fr_list[frlist_curr].pos_C = SM_Cap.pos;

              Serial.println("SAVE SETTINGS...");
               lcd.setCursor(0, 1);
               lcd.print("SAVE");
              save_frList(fr_list);  
               delay(1000);   
               lcd.setCursor(0, 1);
               lcd.print(" kHz");
              cursor_pos = 0;
              enc_state = ES_NONE;

            }
            else
            {
             cursor_blink_cnt = 0;
             enc_state = ES_EDITCSEL;
            }
          }
        }
        else if (swon_time < 4000)  // below 4 sec -> EDIT
        {
          if(cursor_pos == 1)
          {
           Serial.println("ADD");
           AddNode_To_frlist("11111", 11, 11);
           frlist_curr = (fr_list.size() - 1);

           cursor_blink_cnt = 0;
           cursor_pos = 0;
           enc_state = ES_EDITCSEL;
          }
          else
          {
           Serial.println("EDIT");
           cursor_blink_cnt = 0;
           cursor_pos = 0;
           enc_state = ES_EDITCSEL;
          }
        } 
        else  // greater than 4 sec -> ERASE
        {
         Serial.println("ERASE");
          lcd.setCursor(0, 1);
          lcd.print("ERASE");
         if(fr_list.size() > 1)
         {
          RemNode_From_frlist(frlist_curr);
          frlist_curr = (frlist_curr == 0) ? 0 : (frlist_curr - 1);
          save_frList(fr_list);
         } 
         delay(1000);
          lcd.setCursor(0, 1);
          lcd.print(" kHz ");
         print_frnode_name();
         enc_state = ES_NONE;
        }
      }
      else
      {
        unsigned long elap_tim = millis() - enclow_st;
        if(elap_tim > 2000 && elap_tim < 4000)
        {
         if(elap_tim % 300 == 0)
         {
          blink_cnt++;
          if(blink_cnt % 2 == 0)
          {

           print_frnode_name();
           
          }
          else
          {
           lcd.setCursor(0, 0);
           if(cursor_pos == 1) lcd.print("+++++");
           else lcd.print("_____");

          }
         }
        }

        if(elap_tim > 4000)
        {
          lcd.setCursor(0, 0);
          lcd.print("_____");
        }

      }

      break;
    //-----------------

    case ES_EDITCSEL:

     if (encst == LOW) 
     {
        cursor_pos = (cursor_pos < 5) ? (cursor_pos + 1) : 5;
        enclow_st = timenow_ms;
        enc_state = ES_SWON;
        print_frnode_name();
     }
     else
     { 
      if ((timenow_ms - enc_vtime_start) >= ENC_LOOPTIME) 
      {
        enc_vtime_start = millis();
        enc_count = (int32_t)encoder.getCount();

        cursor_blink('_');

        if (enc_lastcnt != enc_count) 
        {
         if (enc_count > enc_lastcnt) character_pos = (character_pos < 9) ? (character_pos + 1) : 9;
         else character_pos = (character_pos > 0) ? (character_pos - 1) : 0;
         
         fr_list[frlist_curr].name[cursor_pos] = namechars[character_pos];

         print_frnode_name();
        
         cursor_blink_cnt = 0;
         enc_lastcnt = enc_count;
        }

        
      }
     }


    break;
    //-----------------
  
    //-----------------
    default:
     delay(20);
    break;
    //-----------------
  }



  delay(1);
}
//-----------------------------------