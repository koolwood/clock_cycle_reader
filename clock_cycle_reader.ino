#define USE_OTA
#define USE_TELNET
//#define USE_BLE
#define USE_WIFI

#include <Arduino.h>
#ifdef USE_WIFI
#include <WiFi.h>
#endif
#include <EEPROM.h>
#include <time.h>
#include <oled_4.h>

#ifdef USE_OTA
#include <ota.h>
#endif

#ifdef USE_TELNET
#include <telnet.h>
#endif

#ifdef USE_BLE
#include <esp32_bluetooth.h>
#endif
#include <fastest_timer.h>

int debug = 0,tdebug = 0,cnt_time = 0,new_cnt = 0,avg_cnt = 0;
float ncnt_result = 0;
unsigned char rxdata = 0,telnetrx = 0;
/*Put your SSID & Pass =word*/
char ssid[32] = "starwars24";  // Enter SSID here
char password[32] = "0609606096";  //Enter Password here
const char* ntpServer = "pool.ntp.org";

struct timespec end_time;
struct timespec lstart_time;
struct timespec start_time1;
struct timespec start_time2;
struct timespec start_time3;
struct timespec start_time;

// Set your Static IP address
IPAddress local_IP(192, 168, 1, 29);

// wl
IPAddress gate_IP(192, 168, 1, 249);
IPAddress dns_IP(192, 168, 1, 249);
IPAddress sub_IP(255, 255, 255, 0);
// WebServer display_server(8820);
//maine
// IPAddress gate_IP(192, 168, 1, 1);
// IPAddress dns_IP(192, 168, 1, 1);
// IPAddress sub_IP(255, 255, 255, 0);

#define CLOCK_SWINGS 60
int sample[100];
int active_cycle = 0;
int swings = 300;
int debounce = 25;
int connected = 0;
int read_cycle = 0;
int led = 8;

int irsensor = 4;

void setup() {
  // initialize serial communication at 115200 bits per second:
  Serial.begin(115200);
  pinMode(led, OUTPUT);
  digitalWrite(led, HIGH);   // change state of the LED by setting the pin to the LOW voltage level

  if(connect_to_wifi() == false){
#ifdef USE_OTA
    otasetup();
#endif
    connected = 1;
#ifdef USE_TELNET
    setupTelnet();
#endif
  }
  EEPROM.begin(4096);

#ifdef USE_BLE
  blsetup();
#endif

  //set the resolution to 12 bits (0-4095)
  analogReadResolution(12);
  active_cycle = get_last_cycle();
  swings = get_swings_level();
  debounce = get_debounce_level();
  Serial.printf("last cycle = %d\r\n",active_cycle);
  Serial.printf("last swings = %d\r\n",swings);
  read_cycle = active_cycle;
  //asetup();
    pinMode(irsensor,INPUT_PULLUP);
  oled_setup();
  timersetup();
}
 
int debounce_signal(int rawSignal, int requiredStableCount){
    static int stableState = 0;      // debounced output
    static int lastRawState = 0;     // previous raw sample
    static int counter = 0;               // counts consecutive stable samples

    // If raw signal changed, reset counter
    if (rawSignal != lastRawState)
    {
        lastRawState = rawSignal;
        counter = 0;
    }
    else
    {
        // Raw signal is same as last sample → increment stability counter
        if (counter < requiredStableCount)
            counter++;
    }

    // If stable long enough, accept new state
    if (counter >= requiredStableCount)
        stableState = rawSignal;

    return stableState;
}


float get_swing_time(){
  bool last_ir_sensor_state = 1;
  bool waiting =true,done =false,started = 0;
  int state = 0,last_state = 4;
  bool ir_sensor_state = digitalRead(irsensor);
  float result = 0,test_result = 0;
  struct timespec loop_start_time;
  struct timespec loop_end_time;
  struct timespec start_time;
  struct timespec end_time;

  clock_gettime(CLOCK_REALTIME, &loop_start_time) ;
  while(done == 0 && test_result < 4.0){
    ir_sensor_state = digitalRead(irsensor);
    digitalWrite(led, ir_sensor_state);   // change state of the LED by setting the pin to the LOW voltage level
    ir_sensor_state = debounce_signal(ir_sensor_state,debounce);
    if(last_ir_sensor_state == 0 && ir_sensor_state == 1  && waiting && started == 0){
      clock_gettime(CLOCK_REALTIME, &start_time) ;
      started = 1;
      state = 1;
    }else if(last_ir_sensor_state == 1 && ir_sensor_state == 0  && waiting  && started == 1 ){
      waiting = 0;
      started = 1;
      state = 2;
    }else if(last_ir_sensor_state == 0 && ir_sensor_state == 1  &&  waiting == 0 && started == 1){
      clock_gettime(CLOCK_REALTIME, &end_time) ;
      result = end_time.tv_sec - start_time.tv_sec + (float)end_time.tv_nsec/1000000000 - (float)start_time.tv_nsec/1000000000;
      state = 3;
      done = true;
    }
    clock_gettime(CLOCK_REALTIME, &loop_end_time);
    test_result = loop_end_time.tv_sec - loop_start_time.tv_sec + (float)loop_end_time.tv_nsec/1000000000 - (float)loop_start_time.tv_nsec/1000000000;
    check_input();
    last_ir_sensor_state = ir_sensor_state;
    if(debug == 3 && (last_state != state || test_result >= 4)){
      String mess =  String("test_result time = ") + String(test_result,6) + String(" sec, state = ") + String(state) + String("\r\n");
      telnet.print(mess);
    }
    last_state = state;
    if(test_result >= 4)return 4.0;
  }
  if(debug == 2){
    String mess =  String("result time = ") + String(result,6) + String(" sec\r\n");
    telnet.print(mess);
  }
  return result;
}


float get_swing_time_fast(){
  bool last_ir_sensor_state = 1;
  bool waiting =true,done =false,started = 0;
  int state = 0,last_state = 4;
  bool ir_sensor_state = digitalRead(irsensor);
  float result = 0,test_result = 0;
  struct timespec loop_start_time;
  struct timespec loop_end_time;
  struct timespec start_time;
  struct timespec end_time;

//  clock_gettime(CLOCK_REALTIME, &loop_start_time) ;
  while(done == 0 && test_result < 4.0){
    ir_sensor_state = digitalRead(irsensor);
    digitalWrite(led, ir_sensor_state);   // change state of the LED by setting the pin to the LOW voltage level
    ir_sensor_state = debounce_signal(ir_sensor_state,debounce);
    if(last_ir_sensor_state == 0 && ir_sensor_state == 1  && waiting && started == 0){
      clock_gettime(CLOCK_REALTIME, &start_time) ;
      started = 1;
      state = 1;
    }else if(last_ir_sensor_state == 1 && ir_sensor_state == 0  && waiting  && started == 1 ){
      waiting = 0;
      started = 1;
      state = 2;
    }else if(last_ir_sensor_state == 0 && ir_sensor_state == 1  &&  waiting == 0 && started == 1){
      clock_gettime(CLOCK_REALTIME, &end_time) ;
      result = end_time.tv_sec - start_time.tv_sec + (float)end_time.tv_nsec/1000000000 - (float)start_time.tv_nsec/1000000000;
      state = 3;
      done = true;
    }
    clock_gettime(CLOCK_REALTIME, &loop_end_time);
    test_result = loop_end_time.tv_sec - loop_start_time.tv_sec + (float)loop_end_time.tv_nsec/1000000000 - (float)loop_start_time.tv_nsec/1000000000;
    check_input();
    last_ir_sensor_state = ir_sensor_state;
    if(debug == 3 && (last_state != state || test_result >= 4)){
      String mess =  String("test_result time = ") + String(test_result,6) + String(" sec, state = ") + String(state) + String("\r\n");
      telnet.print(mess);
    }
    last_state = state;
    if(test_result >= 4)return 4.0;
  }
  if(debug == 2){
    String mess =  String("result time = ") + String(result,6) + String(" sec\r\n");
    telnet.print(mess);
  }
  return result;
}

float get_swing_avg(int active_cycle, int swings){
  int loops = 0;
  float avg = 0;
  double stime,etime,ttime = 0;
  struct timespec sts;
  struct timespec ets;
  double sec = 0,usec = 0;
  int64_t startTime = esp_timer_get_time();
  int64_t endTime = esp_timer_get_time();

//  clock_gettime(CLOCK_REALTIME, &sts);
//  stime = getInternetTime();
  startTime = esp_timer_get_time();
//  if(debug == 5 ){
    while(loops < swings){
      if(itrigdgere){
        itrigdgere = 0;
        ttime += iloop;
        loops++;
        if(debug == 5 ){
          String mess =  String("swing time = ") + String(iloop,6) + String(" sec\r\n");
          telnet.print(mess);
        }
      }else{
        check_input();
      }
    }
  // }else{
  //   while(loops++ < swings){
  //     ttime += get_swing_time();
  //   }
  // }
  endTime = esp_timer_get_time();
  // etime  = getInternetTime();
  // clock_gettime(CLOCK_REALTIME, &ets);
  avg = ttime / swings;
  store_avg(active_cycle,swings,avg);
  oled_loop(active_cycle,String(avg,6));
  

  if(debug){
    Serial.printf("avg swing = %f, swings = %d\r\n",avg,swings);
    // String tttime  = String("clock time = ") +String(ets.tv_sec - sts.tv_sec + (float)ets.tv_nsec / 1000000000 - (float)sts.tv_nsec / 1000000000,6)+String("\r\n");
//    String mess =  String("swings = ") + String(swings) + String(" , avg time = ") + String(avg,6) + String(", active_cycle = ");
    String mess =  String("timer swing time = ") + String(avg,6) + String(" sec \r\n");
    //mess += String(active_cycle) + String(" \r\ntotal swing time = ") ;
    // if(debug==5) mess += String(ttime,6);
    // else mess += String(ttime * 2.0,6);
    // mess += String(" sec, total real time = ") + String(etime - stime,6) + String("sec, delta = ");
    // if(debug==5)mess += String(etime - stime - ttime ,6) + String(" sec\r\n") + tttime;
    // else mess += String(etime - stime - 2 * ttime ,6) + String(" sec\r\n") + tttime;
    mess += String("esp32 swing time = ") + String((float)(endTime - startTime)/1000000/swings,6) + String("sec \r\n");
    mess += String("delta = ") + String((float)(endTime - startTime)/1000000/swings - avg,6) + String("sec \r\n");
    telnet.print(mess);
  }
  return avg;
}

 void loop() {
  float avg = get_swing_avg(active_cycle,swings);
  if (active_cycle++ >= 500)active_cycle =0;

  if(debug == 1 ){
    Serial.printf("avg = %f, swings = %d\r\n",avg,swings);
    String mess =  String("active_cycle= ") + String(active_cycle) + String(" , swing time = ") + String(avg,6) + String("sec \r\n");
    #ifdef USE_BLE
    blloop(mess);//update BLE
    #endif
    #ifdef USE_TELNET
    telnet.print(mess);
    #endif
  }
  check_input();
}

void check_input(){
  sprocess_telnet();
  if(debug == 4 )timerloop();
//  sprocess_input();
#ifdef USE_OTA
    if(connected)otaloop();
#endif 
}

bool connect_to_wifi(){
  int login_cnt = 0,wifi_status;
  bool not_connected = true;
#ifdef USE_WIFI

  if(WiFi.isConnected()){
    WiFi.disconnect();
    Serial.println("WIFi disconnected");
  }
  // Configures static IP address
  if (!WiFi.config(local_IP,gate_IP,sub_IP,dns_IP)){
    Serial.println("STA Failed to configure");
  }
  while(not_connected){
    if(debug == 1)Serial.println("tp2");
    WiFi.begin(ssid, password);

    //    WiFi.setTxPower(WIFI_POWER_15dBm);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    if(debug == 1)Serial.println("tp3");
    while (wifi_status=WiFi.status() != WL_CONNECTED && login_cnt++ < 12) {
      delay(1000);
      Serial.printf("%d.",wifi_status);
    }
    if(login_cnt < 12){
      Serial.println("");
      Serial.println("WiFi connected..!");
      Serial.print("Got IP: ");  
      Serial.println(WiFi.localIP());
      Serial.print("Got gateway: ");  
      Serial.println(WiFi.gatewayIP());
      Serial.print("Got dns: ");  
      Serial.println(WiFi.dnsIP());
      Serial.print("Signal Strngth: ");  
      Serial.println(WiFi.RSSI());
//      times[9] = WiFi.RSSI();
      delay(3000);
      not_connected = false;
//      configTime(-60 * 60 * 5, 0, ntpServer);
      configTime(0, 0, ntpServer);
      int maxRetries = 20,retryCounter = 0;
      struct tm timeinfo1;
      while (!getLocalTime(&timeinfo1) && retryCounter < maxRetries) {
          delay(500);
          Serial.print(".");
          retryCounter++;
      }
    }else{
       Serial.println("wifi failed");
    }
  }
#endif
  return not_connected;
}

int get_last_cycle(){
  int lcycle;
  EEPROM.get(0,lcycle);
  if(lcycle < 0 || lcycle >= 500){
    lcycle = 0;
    EEPROM.put(0,lcycle);
    EEPROM.commit();
  }
  return lcycle;
}

int get_swings_level(){
  int lcycle;
  EEPROM.get(4,lcycle);
  if(lcycle < 1 || lcycle >= 2100)lcycle = 1;
  return lcycle;
}

int get_debounce_level(){
  int lcycle;
  EEPROM.get(8,lcycle);
  if(lcycle < 1 || lcycle >= 25)lcycle = 1;
  return lcycle;
}

float get_avg(int cycle){
  float lcycle;
  EEPROM.get(16 + 500 * 4 + 4 * cycle,lcycle);//2016-4016
  return lcycle;
}

int get_swings(int cycle){
  int lcycle;
  EEPROM.get(16 + 4 * cycle,lcycle);//16-2016
  return lcycle;
}

void print_cycles(){
  int lcycle,cnt;
  float pk,pk_avg = 0;
  lcycle = get_last_cycle();
   String mess1;
  for(int k =0;k < lcycle + 1;k++){
    EEPROM.get(16 + k * 4,cnt);
    EEPROM.get(16 + 500 * 4 + k * 4,pk);
    Serial.printf("cycle = %d, swings = %d\n\r",k,cnt);
    if(k == 0)mess1 = String("cycle     swings     avg sec \r\n");
    else mess1 = "";
    String mess =  mess1 + String(k) +  String("  ,      ") + String(cnt) +  String("  ,      ") + String(pk,6) + String(" \r\n");
#ifdef USE_BLE
    blloop(mess);//update BLE
#endif
#ifdef USE_TELNET
    if(telnetrx)telnet.print(mess);
#endif
//    blloop(mess);
//    if(telnetrx)telnet.print(mess);
    if(k != 0)pk_avg += pk;
  }
  if(lcycle != 0)pk_avg /= (lcycle);
  String mess = String("avg of all cycles(except 0) =") + String(pk_avg,6) + String(" sec\r\n");
#ifdef USE_BLE
    blloop(mess);//update BLE
#endif
#ifdef USE_TELNET
    if(telnetrx)telnet.print(mess);
#endif
//  blloop(mess);
//  if(telnetrx)telnet.print(mess);
}

float get_last_avg(){
  int lcycle;
  float cnt;
  lcycle = get_last_cycle();
  EEPROM.get(16 + 500 *4 + lcycle * 4,cnt);//2016-4016
  return cnt;
}

void store_avg(int cycle,int swings,float peak){
  if(cycle >= 500){
    cycle = 0;
    active_cycle = 0;
  }
  EEPROM.put(16 + cycle * 4,swings);//16-2016
  EEPROM.put(16 + 500 * 4 + cycle * 4,peak);//2016-4016
  EEPROM.put(0,cycle);
  EEPROM.commit();
}

void store_swings(int cycle){
  if(cycle >= 2100)cycle = 2100;
  if(cycle <= 1)cycle = 1;
  EEPROM.put(4,cycle);
  EEPROM.commit();
}

void store_debounce(int cycle){
  EEPROM.put(8,cycle);
  EEPROM.commit();
}

 double getInternetTime() {
  // struct timeval tv;
  // String sttime = "n/a\r\n";
  // char stime[100];
  struct timespec ts;
  double sec = 0,usec = 0;
  // Retrieve time from the high-resolution POSIX clock
  // CLOCK_REALTIME tracks absolute time since the Epoch (Jan 1, 1970)
  if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
//     struct tm timeinfo;
//     ts.tv_sec -= 60 * 60 * 4;//time zone
//  // Convert the seconds portion to broken-down local calendar time
//     localtime_r(&ts.tv_sec, &timeinfo);
//     // Convert nanoseconds to ms
    usec = (double)ts.tv_nsec ;/// 1000.0;
    usec /= 1000000000;
    sec = (double)ts.tv_sec + usec;// (float)ts.tv_nsec / 1000000000.0; 
//     sprintf(stime," %02d/%02d/%04d time %02d:%02d:%02d.%03ld\r\n",
//             timeinfo.tm_mon+1,timeinfo.tm_mday,timeinfo.tm_year+1900,
//             timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec, ms);
  if(debug == 1){
   telnet.println(String("usec = ")+ String(usec,6));
   telnet.println(String("sec = ")+ String(sec,6));
 //  telnet.println(String("sec+usec = ")+ String(sec + usec,6)) ;
  }
//     sttime = String(stime);
  }else{
    sec = -1;
  }
  return sec;
}

 String printInternetTime() {
  struct timeval tv;
  String sttime = "n/a\r\n";
  char stime[100];
  struct timespec ts;
  // Retrieve time from the high-resolution POSIX clock
  // CLOCK_REALTIME tracks absolute time since the Epoch (Jan 1, 1970)
  if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
    struct tm timeinfo;
    ts.tv_sec -= 60 * 60 * 4;//time zone
 // Convert the seconds portion to broken-down local calendar time
    localtime_r(&ts.tv_sec, &timeinfo);
    // Convert nanoseconds to ms
    long ms = (ts.tv_nsec / 1000000) % 1000; 
    sprintf(stime," %02d/%02d/%04d time %02d:%02d:%02d.%03ld\r\n",
            timeinfo.tm_mon+1,timeinfo.tm_mday,timeinfo.tm_year+1900,
            timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec, ms);
//    telnet.print(stime);
    sttime = String(stime);
  }
  return sttime;
}

void sprocess_telnet() {
  String mess;
  int reboot = 0;
  if (telnetrx != 0) {
    if (telnetrx == 'h'){
      mess = "1=read,2=read next,3=read prev,4=toggle debug \n\r5=adjust swings,6=reset cycle,7=help\n\r";
      mess += "8=print all cycles,9=debounce\n\r0=setup,reboot=reboot,x=quit\r\n";
    }
     else if (telnetrx == 'C'){read_cycle++;if(read_cycle>=500)read_cycle=499; mess = String("increased read_cycle to ") + String(read_cycle) +String("\r\n");}
     else if (telnetrx == 'e'){mess =  String("cycle = ") + String(read_cycle) + String(",swings =") + String(get_swings(read_cycle))+ String(",avg =") + String(get_avg(read_cycle),6) + String("\r\n");}
     else if (telnetrx == 'c'){read_cycle--;if(read_cycle<0)read_cycle=0; mess = String("decreased read_cycle to ") + String(read_cycle) +String("\r\n");}
     else if (telnetrx == 'x'){reboot = 1;String("rebooting in 2 seconds ") + String("\r\n");}
     else if (telnetrx == 'L'){print_cycles();}
     else if (telnetrx == 't'){swings*=2;if(swings>2100)swings=1; mess = String(" swings set to ") + String(swings) +String("\r\n");store_swings(swings);}
     else if (telnetrx == 'y'){debounce +=1;if(debounce>25)debounce=1; mess = String(" debounce set to ") + String(debounce) +String("\r\n");store_debounce(debounce);}
     else if (telnetrx == 's') {mess =  String( "swings=") + String(swings)  +  String( ",debounce=") + String(debounce) + String(",read result =") + String(get_avg(read_cycle),6) +  String(" sec\r\n");}
     else if (telnetrx == 'R'){read_cycle = active_cycle = 0;store_avg(active_cycle,1,2);} //send setup
     else if (telnetrx == '1'){debug++;if(debug > 5)debug = 0; mess = String("debug set to ") + String(debug) + String("\r\n time = ");
                            mess += String(printInternetTime()) + String("\r\n");}
     else mess = "invalid data send 'h' for help\n\r";
    telnet.print(mess);
    tdebug = debug;
    if(telnetrx == 'c' || telnetrx == 'C'){
      mess =  String("cycle = ") + String(read_cycle) + String(",swings =") + String(get_swings(read_cycle))+ String(",avg =") + String(get_avg(read_cycle),6) + String("\r\n");
      telnet.print(mess);
    }
    telnetrx = 0;
    mess = String("last cycle =") + String(get_last_cycle()) + String(",swings =") + String(swings)+  String(",avg =") + String(get_last_avg(),6) + String("\r\n");
    telnet.print(mess);
  }
  if(connected)teloop();
 if(reboot == 1){delay(2000);ESP.restart();delay(2000);}
}





