#pragma once
// Clock follows SOUND TERRARIUM's UTC + local offset and offline fallback.
// Separate NVS namespace. Never read other applications' Wi-Fi credentials.
namespace Reels {
#include "slot.h"
enum Page { Board, Clock, Menu, Date, Network, Password, Zone, Picker };
Page page=Board;
String input,ssid,pass,proposed;
int offset=540,editing=540;
bool failed=false,enabled=true,autoNet=true,blocked=false,invalid=false,online=false,manual=false;
bool picked=false,singleAttempt=false;
bool priorityWarning=false,clockSound=false;
unsigned damaged=0;
bool saveError=false,ntp=false,ntpFailed=false,testing=false;
uint32_t attempt=0,paint=0;
int failures=0;
int64_t base=0;
volatile bool notified=false;
bool bootPending=false;
const char *wifiError="Wi-Fi failed";
uint32_t savedAttempt=0;
bool discovering=false;
bool savedBoot=false,ntpProtected=false,fever=false;
void resumeInterrupted(){
  if((online||discovering) && !testing && autoNet && !manual && ssid.length()){
    bootPending=true;attempt=millis();
  }
}
bool store(const char *name,int v){
  Preferences p;
  if(!p.begin("sbclock",false)){saveError=true;return false;}
  saveError=(!strcmp(name,"zone")?p.putInt(name,v):p.putBool(name,v))==0;
  p.end();return !saveError;
}
#ifndef SB_USB_ONLY
String trialName,trialSecret;
String networks[3],secrets[3];
const char *keys[]={"wifi","wifi2","wifi3"};
int location=0,preferred=0,activeSlot=0,trialSlot=0;

unsigned candidates=0,unseen=0;
void selectSaved(){
  for(int i=0;i<3;i++){
    int n=(preferred+i)%3;
    if(networks[n].length()){ssid=networks[n];pass=secrets[n];return;}
  }
  ssid="";pass="";
}
struct Credentials{char name[33];char secret[64];};
void synced(struct timeval *tv){if(tv&&tv->tv_sec>=1704067200LL&&tv->tv_sec<4102444800LL)notified=true;}
void disconnect(){
  if(discovering){WiFi.scanDelete();WiFi.mode(WIFI_OFF);discovering=false;}
  if(ntp)esp_sntp_stop();
  if(online){WiFi.disconnect(false,false);WiFi.mode(WIFI_OFF);}
  singleAttempt=false;notified=false;online=ntp=testing=false;trialName="";trialSecret="";paint=0;
}
bool removeKey(Preferences &p,const char *k){return !p.isKey(k)||p.remove(k);}
void forget(int n){
  bootPending=false;disconnect();failed=false;
  Preferences p;
  if(!p.begin("sbclock",false)){saveError=true;return;}
  bool ok=(n!=0||(removeKey(p,"ssid") && removeKey(p,"pass"))) && removeKey(p,keys[n]);
  p.end();saveError=!ok;
  if(ok){damaged&=~(1U<<n);networks[n]="";secrets[n]="";selectSaved();ntpProtected=ssid.length()&&ntpProtected;proposed="";bootPending=autoNet&&!manual&&!ntpProtected&&ssid.length();if(bootPending)attempt=millis();}
}
void nextNetwork(){
 if(!candidates){candidates=unseen;unseen=0;}
 for(int i=0;i<3;i++){
   int n=(preferred+i)%3;
   if(!(candidates&(1U<<n)))continue;
   activeSlot=n;candidates&=~(1U<<n);
   online=true;ntp=false;attempt=millis();paint=0;
   WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(false);
   WiFi.begin(networks[n].c_str(),secrets[n].c_str());return;
 }
}
void connectClock(bool trial=false,const String *name=nullptr,const String *pw=nullptr){
  if(isPlaying||(!trial&&!ssid.length()))return;
  if(trial)resumeInterrupted();
  disconnect();
  if(trial){savedAttempt=attempt;savedBoot=bootPending;}
  bootPending=false;wifiError="Wi-Fi failed";
  if(trial){trialName=name?*name:proposed;trialSecret=pw?*pw:input;}testing=trial;failed=false;online=true;
  WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(false);
  candidates=unseen=0;
  if(trial){activeSlot=trialSlot;WiFi.begin(trialName.c_str(),trialSecret.c_str());}
  else{
    online=false;discovering=true;
    if(WiFi.scanNetworks(true,false,false,180)==WIFI_SCAN_FAILED){
      discovering=false;
      for(int i=0;i<3;i++)if(networks[i].length())candidates|=1U<<i;
      nextNetwork();
    }
  }
  attempt=millis();
}
void commitTrial(){
  Credentials c={};
  String name=WiFi.SSID();
  // Use the exact typed password, never log it.
  if(name!=trialName){saveError=true;return;}
  trialName.toCharArray(c.name,sizeof c.name);trialSecret.toCharArray(c.secret,sizeof c.secret);
  Preferences p;
  if(!p.begin("sbclock",false)){saveError=true;return;}
  bool ok=p.putBytes(keys[trialSlot],&c,sizeof c)==sizeof c;
  if(ok){
    damaged&=~(1U<<trialSlot);networks[trialSlot]=c.name;secrets[trialSlot]=c.secret;selectSaved();
    if(!trialSlot)ok=removeKey(p,"ssid")&&removeKey(p,"pass");
    for(int i=0;i<3;i++)if(i!=trialSlot&&networks[i].length())candidates|=1U<<i;
  }
  p.end();saveError=!ok;
}
#else
void disconnect(){paint=0;}
#endif
void webCommand(char *cmd);
bool fromUsb=false;
// Clock seed only. Spin inputs and outcomes stay local until the result closes.
struct ResultLink {
 bool on=false,dirty=false;
 int zone=9999;
 int64_t local()const{return base?(base+esp_timer_get_time()/1000)/1000+offset*60:0;}
 void close(){on=dirty=false;zone=9999;}
 void publish(){
   if(!on||!dirty||!Serial||Serial.availableForWrite()<24)return;
   dirty=false;
   if(zone!=offset||!base){Serial.print("SR84 ZONE\n");return;}
   int64_t sec=local();
   if(!carry.valid(sec)){Serial.print("SR84 RESET\n");return;}
   char buf[64];snprintf(buf,sizeof buf,"SR84 %lld %d %d %d\n",(long long)carry.at,carry.face[0],carry.face[1],carry.face[2]);
   Serial.print(buf);
 }
 void receive(const char *s){
   if(!strcmp(s,"HELLO")){close();on=true;Serial.print("SR84 READY\n");return;}
   if(!strcmp(s,"OFF")){close();return;}
   if(!on||strncmp(s,"SET ",4)||strlen(s)!=10)return;
   int values[3];
   for(int i=0;i<6;i++)if(s[4+i]<'0'||s[4+i]>'9')return;
   for(int i=0;i<3;i++){
     values[i]=(s[4+2*i]-'0')*10+s[5+2*i]-'0';
     if(values[i]>=36)return;
   }
   if(!base||offset!=zone){Serial.print("SR84 ZONE\n");return;}
   carry.at=local();for(int i=0;i<3;i++)carry.face[i]=values[i];
   dirty=true;paint=0;
 }
 void finish(){
   if(game.stage!=SlotGame::Result)return;
   carry.at=local();
   for(int i=0;i<3;i++)carry.face[i]=game.stop[i];
   dirty=on;
 }
} results;
void usbClock(uint32_t now){
  static char line[224];
  static int count=0;
  static uint32_t sent=0;
  static bool acknowledged=false;
  static bool offline=false;
  static uint32_t sinceOffline=0;
  if(!Serial){
    if(!offline){offline=true;sinceOffline=now;}
    if(uint32_t(now-sinceOffline)>=3000)results.close();
    count=0;acknowledged=false;return;
  }
  if(offline){offline=false;sent=now-1000;results.dirty=results.on;}
  results.publish();
  if(uint32_t(now-sent)>=(1000UL) && Serial.availableForWrite()>=24){
    Serial.print(results.on?"SR86 LINK 1\n":"SR86 LINK 0\n");
    Serial.print("SOUNDBOARD-79 READY\n");sent=now;
  }
  for(int i=0;i<64 && Serial.available();i++){
    int c=Serial.read();
    if(c<0)return;
    if(c=='\r')continue;
    if(c!='\n'){
      if(count>=0 && count<223 && c>=32 && c<=126)line[count++]=char(c);
      else count=-1;
      continue;
    }
    int len=count;count=0;
    if(len>=5&&!strncmp(line,"SR84 ",5)){line[len]=0;results.receive(line+5);continue;}
    if(len>=5 && !strncmp(line,"SBW1 ",5)){
      line[len]=0;webCommand(line+5);memset(line,0,sizeof line);continue;
    }
    if(len<17 || strncmp(line,"SB79 ",5))continue;
    line[len]=0;
    int split=line[15]==' '?15:18;
    if(len<split+2||len>split+5||line[split]!=' ')continue;
    bool ok=true;
    for(int k=5;k<split;k++)if(!isdigit(line[k]))ok=false;
    int z=split+1;
    if(line[z]=='-')z++;
    if(z>=len)continue;
    for(int k=z;k<len;k++)if(!isdigit(line[k]))ok=false;
    if(!ok)continue;
    const int64_t utc=strtoll(line+5,nullptr,10)*(split==15?1000LL:1LL);
    int zone=atoi(line+split+1);
    if(utc<1704067200000LL||utc>=4102444800000LL||zone< -720||zone>840)continue;
    results.zone=zone;
    const bool protect=base&&ntpProtected&&autoNet&&ssid.length();
    if(!protect){
      ntpProtected=false;manual=false;fromUsb=true;paint=0;
      base=utc-esp_timer_get_time()/1000;
      if(offset!=zone){carry.at=0;store("zone",zone);offset=zone;}
    }
    int64_t local=(base+esp_timer_get_time()/1000)/1000+offset*60;
    if(!carry.valid(local))carry.at=0;
    if(carry.at&&zone==offset){
      char buf[64];snprintf(buf,sizeof buf,"SBS1 %lld %d %d %d\n",(long long)carry.at,carry.face[0],carry.face[1],carry.face[2]);Serial.print(buf);
    }else Serial.print("SBS1 RESET\n");
    if(protect){
      acknowledged=true;Serial.print(offset==zone?"SB79 NTP\n":"SB79 NTP ZONE\n");continue;
    }
    acknowledged=true;
    Serial.print("SB79 OK\n");
  }
}
void begin(){
  Serial.begin(115200);
  Preferences p;
  if(p.begin("sbclock",true)){
    clockSound=p.getBool("chime",false);
    offset=p.getInt("zone",540);enabled=p.getBool("auto",true);
#ifndef SB_USB_ONLY
    autoNet=p.getBool("net",true);
    preferred=p.getInt("lastNet",0);if(preferred<0||preferred>2)preferred=0;
    location=preferred;
    for(int i=0;i<3;i++){
      Credentials c={};
      if(p.isKey(keys[i])){
        if(p.getBytesLength(keys[i])==sizeof c&&p.getBytes(keys[i],&c,sizeof c)==sizeof c&&c.name[0]&&!c.name[32]&&!c.secret[63]&&strlen(c.secret)>=8){
          networks[i]=c.name;secrets[i]=c.secret;
        }else{networks[i]="";secrets[i]="";damaged|=1U<<i;}
      }else if(!i){networks[i]=p.getString("ssid","");secrets[i]=p.getString("pass","");}
    }
    selectSaved();
#endif
    p.end();
  }
#ifndef SB_USB_ONLY
  bootPending=autoNet&&ssid.length();attempt=millis();
#endif
}
uint32_t retryDelay(){
  const uint32_t delays[]={300000,900000,3600000,21600000};
  return base||failures==0?21600000:delays[min(failures-1,3)];
}
bool reveal=false, scanning=false;
String names[20];
int found=0,choice=0;
uint32_t scanStart=0;
void endScan(){
  if(scanning){
    WiFi.scanDelete();WiFi.mode(WIFI_OFF);scanning=false;paint=0;
  }
}
void startScan(){
  resumeInterrupted();disconnect();endScan();found=choice=0;
  WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(false);
  scanning=true;scanStart=millis();paint=0;
  if(WiFi.scanNetworks(true,false,false,180)==WIFI_SCAN_FAILED)endScan();
}
String wireName(const String &name){
  static const char digits[]="0123456789ABCDEF";
  String out;
  for(unsigned i=0;i<name.length();i++){
    const unsigned char b=name[i];
    out+=digits[b>>4];out+=digits[b&15];
  }
  return out;
}
bool unpackField(const char *p,int limit,String &out){
  int n=strlen(p);
  if(!n || n%2 || n>limit*2)return false;
  for(int i=0;i<n;i+=2){
    if(!isxdigit(p[i])||!isxdigit(p[i+1]))return false;
    char pair[]={p[i],p[i+1],0};
    int b=strtol(pair,nullptr,16);
    if(b<32||b==127)return false;
    out+=char(b);
  }
  return true;
}
bool webScan=false,webTrial=false;
void reply(const char *value){
  if(Serial){Serial.print("SBW1 ");Serial.print(value);Serial.print("\n");}
}
void reportNet(){
  for(int i=0;i<3;i++){
    String row="LOC ";row+=char('1'+i);row+=' ';row+=networks[i].length()?wireName(networks[i]):String("-");reply(row.c_str());
  }
  String out=autoNet?"STATE 1 ":"STATE 0 ";
  out+=ssid.length()?wireName(ssid):String("-");
  reply(out.c_str());
}
void webCommand(char *cmd){
  if(!strcmp(cmd,"HELLO8")){reply("SOUNDBOARD 8");return;}
  if(!strcmp(cmd,"HELLO")){reply("SOUNDBOARD 1");return;}
  if(!strcmp(cmd,"STATUS")){reportNet();reply(webTrial?"CONNECTING":"OK");return;}
  if(game.active()||fever||webScan||webTrial||testing||scanning||page==Network||page==Password||page==Picker||isPlaying){
    reply("BUSY");return;
  }
  if(!strcmp(cmd,"SCAN")){
    webScan=true;startScan();
    if(!scanning){webScan=false;reply("SCANERR");}
    return;
  }
  int slot=0;
  if(!strncmp(cmd,"L",1)&&cmd[1]>='1'&&cmd[1]<='3'&&cmd[2]==' '){slot=cmd[1]-'1';cmd+=3;}
  if(!strcmp(cmd,"FORGET")){
    forget(slot);reportNet();reply(saveError?"SAVEERR":"OK");return;
  }
  if(!strcmp(cmd,"AUTO 0")||!strcmp(cmd,"AUTO 1")){
    if(!store("net",cmd[5]=='1')){reply("SAVEERR");return;}
    autoNet=cmd[5]=='1';paint=0;
    if(!autoNet){bootPending=false;disconnect();}
    else if(!online&&!discovering&&!manual&&ssid.length()){bootPending=true;attempt=millis()-4500U;}
    reportNet();reply("OK");return;
  }
  if(!strncmp(cmd,"JOIN ",5)){
    char *split=strchr(cmd+5,' ');
    if(!split){reply("INVALID");return;}
    *split=0;
    String name,pw;
    if(!unpackField(cmd+5,32,name)||!unpackField(split+1,63,pw)||pw.length()<8){
      reply("INVALID");return;
    }
    trialSlot=slot;saveError=false;webTrial=true;
    connectClock(true,&name,&pw);reply("CONNECTING");return;
  }
  reply("INVALID");
}

void tick(uint32_t now){
  if(discovering){
    int count=WiFi.scanComplete();
    if(count==WIFI_SCAN_RUNNING&&uint32_t(now-attempt)<12000)return;
    for(int i=0;i<3;i++)if(networks[i].length()){
      for(int j=0;j<count;j++)if(WiFi.SSID(j)==networks[i])candidates|=1U<<i;
    }
    WiFi.scanDelete();discovering=false;
    // Try remaining (including hidden) SSIDs once after visible ones.
    for(int i=0;i<3;i++)if(networks[i].length()&&!(candidates&(1U<<i)))unseen|=1U<<i;
    nextNetwork();return;
  }
  if(scanning){
    int n=WiFi.scanComplete();
    if(n==WIFI_SCAN_RUNNING && uint32_t(now-scanStart)<12000)return;
    for(int i=0;i<n&&found<20;i++){
      String name=WiFi.SSID(i);
      if(!name.length()||name.length()>32)continue;
      bool seen=false;
      for(int k=0;k<found;k++)if(names[k]==name)seen=true;
      if(!seen)names[found++]=name;
    }
    endScan();
    if(webScan){
      webScan=false;
      if(n<0){reply("SCANERR");return;}
      for(int i=0;i<found;i++){
        String row="AP ";row+=wireName(names[i]);reply(row.c_str());
      }
      reportNet();reply("OK");
    }
    return;
  }
  if(page==Picker||page==Network||page==Password)return;
#ifndef SB_USB_ONLY
  if(!online){
    // Allow startup to settle. Defer radio startup during playback.
    if(!game.active()&&autoNet&&!manual&&!isPlaying&&ssid.length() &&
       uint32_t(now-attempt)>=(bootPending?4500UL:retryDelay()) &&
       !M5Cardputer.Speaker.isPlaying())connectClock();
    return;
  }
  if(!ntp && WiFi.status()==WL_CONNECTED && uint32_t(WiFi.localIP())!=0){
    if(testing){commitTrial();
      if(webTrial){webTrial=false;reportNet();reply(saveError?"SAVEERR":"JOINED");}
      testing=false;trialName="";trialSecret="";}
    ntp=true;notified=false;attempt=now;paint=0;
    sntp_set_time_sync_notification_cb(synced);
    configTzTime("UTC0","ntp.nict.jp","pool.ntp.org","time.google.com");
  }
  if(ntp && notified){
    timeval tv={};gettimeofday(&tv,nullptr);
    if(tv.tv_sec>=1704067200LL&&tv.tv_sec<4102444800LL){
      base=int64_t(tv.tv_sec)*1000+tv.tv_usec/1000-esp_timer_get_time()/1000;
      if(!saveError&&(priorityWarning||preferred!=activeSlot)){
        Preferences p;
        priorityWarning=!p.begin("sbclock",false);
        if(!priorityWarning){priorityWarning=p.putInt("lastNet",activeSlot)==0;p.end();}
        preferred=activeSlot;selectSaved();
      }
      ntpProtected=true;manual=fromUsb=failed=false;failures=0;disconnect();attempt=now;return;
    }
  }
  const auto status=WiFi.status();
  const bool rejected=!ntp && uint32_t(now-attempt)>=1500 &&
      (status==WL_NO_SSID_AVAIL || status==WL_CONNECT_FAILED);
  if(rejected || uint32_t(now-attempt)>=30000){
    if(rejected)wifiError=status==WL_NO_SSID_AVAIL?"SSID not found":"Check password / AP";
    if(!rejected&&!ntp)wifiError="Check password / AP";
    if(webTrial){
      webTrial=false;reply(!rejected?"TIMEOUT":status==WL_NO_SSID_AVAIL?"MISSING":"AUTH");
    }
    bool trial=testing||singleAttempt;
    ntpFailed=ntp;disconnect();failed=true;
    if(!trial&&(candidates||unseen)){failed=false;nextNetwork();return;}
    if(trial){attempt=savedAttempt;bootPending=savedBoot;}
    else {ntpProtected=false;attempt=now;failures=min(failures+1,4);}
  }
#endif
}
bool setDate(){
  if(input.length()!=12)return false;
  int y=input.substring(0,4).toInt(),m=input.substring(4,6).toInt(),d=input.substring(6,8).toInt();
  int h=input.substring(8,10).toInt(),n=input.substring(10).toInt();
  if(y<2024||y>2099||m<1||m>12||d<1||d>31||h>23||n>59)return false;
  struct tm t={};t.tm_year=y-1900;t.tm_mon=m-1;t.tm_mday=d;t.tm_hour=h;t.tm_min=n;
  setenv("TZ","UTC0",1);tzset();
  time_t epoch=mktime(&t);
  if(epoch<0||t.tm_mday!=d||t.tm_mon!=m-1)return false;
  bootPending=false;disconnect();failed=false;ntpProtected=false;manual=true;fromUsb=false;
  base=(int64_t(epoch)-offset*60)*1000-esp_timer_get_time()/1000;
  return true;
}
void go(Page next){game.stage=SlotGame::Idle;picked=false;if(page==Picker)endScan();reveal=false;page=next;paint=0;input="";invalid=false;editing=offset;}
void key(char c,bool enter,bool del,bool tab,bool esc){
  if(page==Clock){go(tab?Menu:Board);return;}
  if(esc||tab){if(page==Menu)saveError=false;go(page==Menu?Board:Menu);return;}
  if(page==Menu){
    if(webScan||webTrial||testing)return;
    saveError=false;
    #ifndef SB_USB_ONLY
    if(enter&&picked){
      if(!networks[location].length())return;
      if(!isPlaying){
        resumeInterrupted();disconnect();savedAttempt=attempt;savedBoot=bootPending;
        singleAttempt=true;bootPending=false;failed=false;picked=false;wifiError="Wi-Fi failed";
        candidates=1U<<location;unseen=0;nextNetwork();
      }
      return;
    }
#endif
    picked=false;
    switch(tolower((unsigned char)c)){
      case 'f':if(store("chime",!clockSound))clockSound=!clockSound;break;
      case 'm':go(Date);break;
      case 'z':go(Zone);break;
      case 'a':if(store("auto",!enabled))enabled=!enabled;break;
#ifndef SB_USB_ONLY
      case '1':case '2':case '3':location=c-'1';picked=true;break;
      case 'w':trialSlot=location;go(Picker);startScan();break;
      case 'r':if(ssid.length()&&!isPlaying){connectClock();paint=0;}break;
      case 'n':if(store("net",!autoNet)){
        autoNet=!autoNet;
        if(!autoNet){bootPending=false;disconnect();}
        else if(!isPlaying&&ssid.length())connectClock();
      }break;
      case 'x':forget(location);break;
#endif
    }
    if(enter && (base||online))go(Clock);
    return;
  }
  if(page==Picker){
    if(c=='m'||c=='M'){go(Network);return;}
    if(c=='r'||c=='R'){startScan();return;}
    if(!found)return;
    if(c==';'||c==',')choice=(choice+found-1)%found;
    if(c=='.'||c=='/')choice=(choice+1)%found;
    if(enter){proposed=names[choice];go(Password);}
    return;
  }
  if(page==Zone){
    if(c=='-'||c==',')editing=max(-720,editing-15);
    if(c=='='||c=='+'||c=='/')editing=min(840,editing+15);
    if(enter){if(store("zone",editing)){if(manual)base+=int64_t(offset-editing)*60000;offset=editing;paint=0;}go(Menu);}
    return;
  }
  invalid=false;
  if(del){if(input.length())input.remove(input.length()-1);return;}
  if(!enter){
    if(page==Date){if(c>='0'&&c<='9'&&input.length()<12)input+=c;}
    else if(c>=32&&c<=126&&input.length()<(page==Network?32:63))input+=c;
    return;
  }
  if(page==Date){
    if(!setDate()){invalid=true;return;}
    go(Clock);
  }else if(page==Network){
    if(!input.length()){invalid=true;return;}
    proposed=input;go(Password);
  }else if(page==Password){
    if(input.length()<8){invalid=true;return;}
    #ifndef SB_USB_ONLY
    if(!isPlaying){connectClock(true);go(Menu);}
#endif
  }
}
constexpr uint16_t gold=0xFE85, ice=0x57FF,bg=0x0863;
void label(int x,int y,uint16_t color,const char* text){
  canvas.setTextSize(1);canvas.setTextColor(color);canvas.setCursor(x,y);canvas.print(text);
}
void panel(){
  canvas.fillSprite(bg);
  if(page==Picker){
    label(8,5,gold,"Wi-Fi  1/2   Select network (2.4GHz)");
    if(scanning)label(10,46,ice,"Scanning...");
    else if(!found)label(10,46,ice,"No networks. R Retry / M Type name");
    else for(int i=choice/5*5;i<found&&i<choice/5*5+5;i++){
      int y=23+14*(i%5);
      if(i==choice)canvas.fillRoundRect(4,y-3,231,14,3,0x2349);
      label(8,y,i==choice?gold:TFT_WHITE,i==choice?">":" ");
      label(20,y,i==choice?gold:TFT_WHITE,names[i].c_str());
    }
    label(8,96,ice,"Up/Down  ENTER Select   R Rescan");
    label(8,115,TFT_WHITE,"M Type SSID             ESC Cancel");
    return;
  }
  if(page==Password||page==Network){
    bool pw=page==Password;
    label(8,5,gold,pw?"Wi-Fi  2/2   Password":"Wi-Fi  1/2   Type SSID");
    label(8,21,ice,pw?proposed.c_str():"2.4 GHz network name");
    canvas.fillRoundRect(5,35,230,32,4,0x2125);
    for(unsigned i=0;i<input.length();i++){
      canvas.setCursor(10+(i%32)*7,40+(i/32)*13);
      canvas.setTextColor(TFT_WHITE);
      canvas.print(pw&&!reveal?'*':input[i]);
    }
    unsigned n=input.length();
    canvas.fillRect(10+(n%32)*7,49+(n/32)*13,6,2,gold);
    label(8,72,ice,"");canvas.printf("%u/%d",n,pw?63:32);
    label(53,72,invalid?0xF986:gold,invalid?(pw?"Minimum 8 characters":"Enter network name"):pw?(reveal?"Release Fn to hide":"Hold Fn to show"):"Aa: Shift");
    label(8,91,TFT_WHITE,"DEL Backspace     ESC Cancel");
    label(8,111,ice,pw?"ENTER Connect":"ENTER Next: Password");
    return;
  }
  label(9,7,gold,"CLOCK SETTINGS     X Forget selected");
  canvas.fillRect(8,21,224,1,0x3209);
  if(page==Menu){
    label(8,26,ice,"M Manual   Z Zone   USB: PC sync");
    label(130,40,ice,clockSound?"F Chime: ON":"F Chime: OFF");
    label(8,40,TFT_WHITE,enabled?"A Auto clock: ON":"A Auto clock: OFF");
#ifndef SB_USB_ONLY
    label(8,54,TFT_WHITE,autoNet?"W Wi-Fi setup   N Auto: ON":"W Wi-Fi setup   N Auto: OFF");
    label(8,68,ice,"1/2/3 LOC");canvas.printf("%d %.20s",location+1,networks[location].length()?networks[location].c_str():"(empty)");
    label(88,82,0x87F0,"R Connect & Sync");
#endif
    label(8,82,ice,"UTC");canvas.printf("%c%02d:%02d",offset<0?'-':'+',abs(offset)/60,abs(offset)%60);
    const uint16_t statusColor=saveError?0xF986:discovering?gold:online?(ntp?0xFCA0:gold):failed?0xF986:ntpProtected?0x87F0:gold;
    label(8,96,statusColor,saveError?"Save failed - check settings":discovering?"Finding Wi-Fi...":online?(ntp?"Syncing time...":"Connecting Wi-Fi"):failed?(fromUsb?(ntpFailed?"NTP failed / USB":"Wi-Fi failed / USB"):(ntpFailed?"NTP failed":wifiError)):base?(manual?"Manual time":fromUsb?"USB synced":"NTP synced"):bootPending?"Wi-Fi sync pending":"Set time first");
    if(picked)label(8,116,ice,networks[location].length()?"ENTER Connect selected   ESC Back":"W Set up this slot   ESC Back");
    else if(damaged) {label(8,116,gold,"Bad Wi-Fi slot:");for(int i=0;i<3;i++)if(damaged&(1U<<i))canvas.printf(" %d",i+1);}
    else if(priorityWarning)label(8,116,gold,"Priority not saved   ESC Back");
    else label(8,116,ice,base?"ENTER View clock   ESC Back":"ESC Back");
  }else{
    label(10,33,ice,page==Date?"YYYYMMDDHHMM  /  24 HOURS":page==Zone?"UTC OFFSET  /  - or +":page==Network?"2.4 GHz Wi-Fi name (SSID)":"Wi-Fi password (8-63 chars)");
    canvas.setCursor(10,55);canvas.setTextColor(TFT_WHITE);
    if(page==Zone){canvas.setTextSize(2);canvas.printf("%c%02d:%02d",editing<0?'-':'+',abs(editing)/60,abs(editing)%60);}
    else if(page==Date){
      canvas.setTextSize(2);
      for(int i=0;i<12;i++){if(i==4||i==6)canvas.print("-");if(i==8)canvas.print(" ");if(i==10)canvas.print(":");canvas.print(i<int(input.length())?input[i]:'_');}
    }else if(page==Password){canvas.printf("%u characters",(unsigned)input.length());}
    else canvas.print(input);
    label(10,87,invalid?0xF986:gold,invalid?"Check your entry":page==Date?"ENTER starts at :00":page==Zone?"15 minute steps":"DEL   Backspace");
    label(10,116,ice,"ENTER   Confirm      TAB   Cancel");
  }
}
static const uint8_t checkpoints[]={35,25,14,3,28,17,6,31,20,9,34,23,12,1,27,16,5,30,19,8,33,22,11,0,25,14,4,29,18,7,32,21,10,35,24,13,2,27,17,6,31,20,9,34,23,12,1,26,15,4,30,19,8,33,22,11,0,25,14,3,28,17,7,32,21,10,35,24,13,2,27,16,5,30,20,9,34,23,12,1,26,15,4,29,18,7,33,22,11,0,25,14,3,28,17,6,31,20,10,35,24,13,2,27,16,5,30,19,8,33,23,12,1,26,15,4,29,18,7,32,21,10,0,25,14,3,28,17,6,31,20,9,34,23,13,2,27,16,5,30,19,8,33,22,11,0,26,15,4,29,18,7,32,21,10,35,24,14,3,28,17,6,31,20,9,34,23,12,1,27,16,5,30,19,8,33,22,11,0,25,14,4,29,18,7,32,21,10,35,24,13,2,27,17,6,31,20,9,34,23,12,1,26,15,4,30,19,8,33,22,11,0,25,14,3,28,17,7,32,21,10,35,24,13,2,27,16,5,30,20,9,34,23,12,1,26,15,4,29,18,7,33,22,11,0,25,14,3,28,17,6,31,20,10,35,24,13,2,27,16,5,30,19,8,33,23,12,1,26,15,4,29,18,7,32,21,10,0,25,14,3,28,17,6,31,20,9,34,23,13,2,27,16,5,30,19,8,33,22,11,0,26,15,4,29,18,7,32,21,10,35,24,13,3,28,17,6,31,20,9,34,23,12,1,26,16,5,30,19,8,33,22,11,0,25,14,3,29,18,7,32,21,10,35,24,13,2,27,16,6,31,20,9,34,23,12,1,26,15,4,29,19,8,33,22,11,0,25,14,3,28,17,6,32,21,10,35,24,13,2,27,16,5,30,19,9,34,23,12,1,26,15,4,29,18,7,32,22,11,0,25,14,3,28,17,6,31,20,9,35,24,13,2,27,16,5,30,19,8,33,22,12,1,26,15,4,29,18,7,32,21,10};
static const uint8_t icons[][256]={{0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,1,3,4,5,5,5,5,5,5,5,5,5,5,4,2,1,1,3,4,5,4,4,4,4,4,4,4,4,4,6,2,1,1,3,4,6,6,6,6,6,1,4,4,4,6,2,1,0,1,2,2,2,1,1,1,1,4,4,4,6,2,1,0,0,0,1,1,1,0,0,1,3,4,5,4,6,2,1,0,0,0,0,0,0,0,1,3,4,5,4,6,2,1,0,0,0,0,0,0,0,1,3,4,5,4,4,6,2,1,0,0,0,0,0,0,0,1,3,4,5,4,6,2,1,0,0,0,0,0,0,0,1,3,4,5,4,4,6,2,1,0,0,0,0,0,0,0,1,3,4,5,4,4,6,2,1,0,0,0,0,0,0,0,1,2,6,6,6,6,6,2,1,0,0,0,0,0,0,0,1,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,4,4,3,3,3,3,2,1,0,0,2,2,3,3,3,3,4,4,3,3,3,3,2,2,0,1,2,3,3,3,3,3,4,4,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,4,4,3,3,2,1,0,0,2,2,3,3,3,3,7,4,4,3,3,3,2,2,0,1,2,3,3,3,3,3,7,4,4,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,4,3,2,2,0,1,2,3,3,3,3,3,7,7,4,4,4,3,3,2,1,1,2,7,3,3,3,3,4,4,4,4,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,4,4,4,3,7,2,1,1,2,7,3,3,3,3,4,4,4,4,4,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,4,4,3,3,7,2,1,1,2,3,3,3,3,3,3,3,4,4,4,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,4,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,4,4,3,3,3,3,2,1,0,2,2,3,3,3,3,3,4,4,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,4,4,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,4,4,3,3,3,3,3,2,1,0,2,2,3,3,3,3,4,4,3,3,3,3,2,2,0,0,1,2,3,3,3,3,4,4,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,4,4,3,3,3,3,3,3,2,1,0,2,2,3,3,3,4,4,3,3,3,3,3,2,2,0,0,1,2,3,3,4,4,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,4,4,4,4,3,3,3,3,7,2,1,1,2,3,3,4,4,4,3,3,3,3,3,3,3,2,1,0,2,2,3,4,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,3,3,3,7,7,3,3,3,3,3,2,1,1,2,7,3,4,4,4,4,4,3,3,3,3,7,2,1,1,2,7,3,4,4,4,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,3,3,7,7,3,3,3,3,2,1,0,0,2,2,3,4,3,3,7,7,3,3,3,3,2,2,0,1,2,3,3,4,4,4,7,7,3,3,3,3,3,2,1,1,2,7,3,3,4,4,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,1,2,3,3,3,7,7,3,3,3,2,1,0,0,0,1,2,3,3,4,4,7,7,3,3,3,3,2,1,0,0,2,2,3,3,3,4,4,7,3,3,3,3,2,2,0,1,2,3,3,3,3,4,4,7,3,3,3,3,3,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,7,3,3,3,3,4,4,3,3,3,3,7,2,1,1,2,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0,2,2,3,3,3,3,3,3,3,3,3,3,2,2,0,0,1,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0,0,1,2,3,3,3,3,3,3,3,3,2,1,0,0,0,0,1,1,2,2,3,7,7,3,2,2,1,1,0,0,0,0,0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0}};

// Local epoch hours. Each checkpoint includes all previous extra steps.
int middle(int64_t sec){
 const auto h=sec/3600;
 int m=checkpoints[h%sizeof(checkpoints)],l=h%36;
 for(int i=0;i<=sec%3600/60;i++){
   int hit=(l+72-i%3*24)%36;
   if(!i||(h%24==11&&i==11)||(h%24==22&&i==22))hit=60;
   if(i==sec%3600/60)return (m+(m==l&&hit<24&&sec%60>=hit+4))%36;
   m=(m+1+(m==l&&hit<24))%36;
 }
 return m;
}
bool seven(int64_t s){return s%86400==0||s%86400==40271||s%86400==80542;}
int rawSlot(int64_t s,int r){
 if(carry.valid(s))return carry.get(s,r);
 int l=s/3600%36;
 if(!r)return l;
 if(r==1)return middle(s);
 // Reserve space before hourly celebrations. Avoid an extra win in special minutes.
 int t=s%86400, v=s%36;
 if((s%3600<60||t/60==671||t/60==1342||s%3600>=3597)&&v==l)return (v+1)%36;
 return v;
}
int64_t matchStart(int64_t sec){
 for(int b=0;b<4;b++){
   int64_t s=sec-b;
   if(seven(s)||s%3600==0||((!carry.valid(sec)||s>carry.at)&&rawSlot(s,0)==rawSlot(s,2)&&rawSlot(s,1)==rawSlot(s,0)))return s;
 }
 return -1;
}
int reelAt(int64_t sec,int r){
 auto s=matchStart(sec);
 return s<0?rawSlot(sec,r):seven(s)?36:s%3600==0?37+s/3600%12:rawSlot(s,0);
}
void tile(int x,int y,int idx,bool animate){
  static const uint16_t enamel[]={0,0xBAE0,0xFF25,0xFFFF,0xF800,0xFA86,0x9804,0x1106};
  const SoundItem &s=SOUND_LIST[idx%TOTAL_SOUNDS];
  auto pixels=animate?s.spritePlay:s.spriteIdle;
  for(int j=0;j<16;j++){
    int top=y+3*j,lo=max(23,top),hi=min(81,top+3);
    if(lo>=hi)continue;
    for(int i=0;i<16;i++){
      uint8_t col=idx>=36?icons[idx-36][j*16+i]:pgm_read_byte(pixels+j*16+i);
      if(col && col<8)canvas.fillRect(x+3*i,lo,3,hi-lo,idx>=36?enamel[col]:PALETTE[col]);
    }
  }
}
void digit(int x,int v,uint16_t col){
  static const uint8_t seg[]={63,6,91,79,102,109,125,7,127,111};
  static const int xy[][2]={{3,0},{14,3},{14,16},{3,26},{0,16},{0,3},{3,13}};
  for(int i=0;i<7;i++){
    bool h=i==0||i==3||i==6;
    canvas.fillRect(x+xy[i][0],90+xy[i][1],h?11:3,h?3:10,(seg[v]&(1<<i))?col:0x1105);
  }
}
bool playFrame(int idx,int age){
  const int interval=SOUND_LIST[idx].animIntervalMs;
  return age>=0 && (age/(interval>20?interval:130))%2==0;
}
void sparkle(int x,int y,int radius,uint16_t color){
  canvas.fillRect(x-radius,y,2*radius+1,1,color);
  canvas.fillRect(x,y-radius,1,2*radius+1,color);
  if(radius>=3)canvas.fillRect(x-1,y-1,3,3,TFT_WHITE);
}
// Hidden sequence. Match key-down edges only, retaining overlapping prefixes.
struct Code {
  uint32_t last=0;
  int pos=0;
  bool feed(char key,uint32_t now){
    static constexpr char keys[]=";;..,/,/ba";
    if(uint32_t(now-last)>8000)pos=0;
    last=now;
    if(keys[pos]==key)++pos;
    else pos=key==';'?(pos==2?2:1):0;
    if(keys[pos])return false;
    pos=0;return true;
  }
  uint64_t previous=0;
  template<class Keyboard> bool scan(Keyboard &kb,uint32_t now,bool &consume){
    consume=false;
    if(uint32_t(now-last)>8000)pos=0;
    uint64_t mask=0;
    char edge=0;
    for(const auto &pt:kb.keyList()){
      const unsigned id=pt.y*14+pt.x;
      if(id>=56)continue;
      const uint64_t bit=1ULL<<id;
      mask|=bit;
      if(previous&bit)continue;
      const uint8_t c=kb.getKeyValue(pt).value_first;
      if(c>=32 && c<=126)edge=edge?'!':char(c);
    }
    previous=mask;
    if(!edge)return false;
    const bool done=feed(edge,now);
    consume=done||pos==9;
    return done;
  }
} code;
bool sounded=false;
int winner=0;
uint32_t began=0;
constexpr int leftStop=800, middleStop=1600, hitTime=middleStop+5000, finishTime=hitTime+4000;
// Derive every stop from one clock so frame skips never delay the payout.
int lastCue=0;
bool countCue(uint32_t elapsed){
  if(elapsed<hitTime-3000 || elapsed>=hitTime)return false;
  const int left=(hitTime-elapsed+999)/1000;
  if(lastCue==left)return false;
  lastCue=left;
  return true;
}
void bonusFrame(int elapsed,int r,int &idx,int &prev,int &delta){
  const int stop=r==0?leftStop:middleStop;
  int behind=r==2?5:0;
  delta=54;
  if(elapsed<stop){
    const int period=80+10*r;
    const int left=stop-elapsed;
    behind+=(left-1)/period;
    delta=54-((left-1)%period+1)*54/period;
  }else if(r==2){
    const int t=elapsed-middleStop;
    behind=t>=5000?0:5-t/1000;
    if(behind && t%1000>=780){
      --behind;
      const int rest=1000-t%1000;
      delta=54-(rest*rest*54+48399)/48400;
    }
  }
  idx=(winner+TOTAL_SOUNDS-(behind%TOTAL_SOUNDS))%TOTAL_SOUNDS;
  prev=(idx+TOTAL_SOUNDS-1)%TOTAL_SOUNDS;
}
void draw(int64_t ms,int elapsed=-1){
  const bool demo=elapsed>=0;
  const bool spinning=demo && elapsed<hitTime;
  const time_t sec=ms/1000;
  struct tm t;gmtime_r(&sec,&t);
  const int num[]={t.tm_hour,t.tm_min,t.tm_sec};
  const int phase=ms%1000;
  const int step=phase>=220?54:54-((220-phase)*(220-phase)*54+48399)/48400;
  const bool play=!demo&&game.active();
  const uint32_t now=millis();
  const bool paid=play&&game.stage==SlotGame::Result&&game.won;
  const int64_t start=play?(paid?sec:-1):matchStart(sec);
  const bool superWin=play?game.sevenWin:!demo&&start>=0&&seven(start);
  const bool hourly=!play&&!demo&&start>=0 && start%3600==0;
  const bool jackpot=demo?!spinning:(hourly && t.tm_hour==12);
  const int age=play?(paid?int(now-game.since):-1):demo?elapsed-hitTime:start<0?-1:int(ms-start*1000)-220;
  const bool win=age>=0;
  if(clockSound && superWin && age>=0 && age<1500){
    static int64_t lastNote=-1;
    int n=age/150;
    static const int notes[]={392,0,523,0,659,784,1047,1319,1568,2093};
    if(lastNote!=(play?-int64_t(game.since)-n:start*10+n) && notes[n]){
      static const uint8_t soft[]={128,134,139,143,144,143,139,134,128,122,117,113,112,113,117,122};
      lastNote=play?-int64_t(game.since)-n:start*10+n;M5Cardputer.Speaker.tone(notes[n],n==9?350:125,-1,true,soft,sizeof soft);
    }
  }
  const bool showPlay=win && playFrame(play?game.stop[0]:demo?winner:rawSlot(start,0),age);
  static const uint16_t spectrum[]={0x800A,0x8120,0x52A0,0x0348,0x02D0,0x2810,0x5010};
  const uint16_t accent=superWin?0xFFE0:jackpot?0xFFE7:gold;
  canvas.fillSprite(play&&game.reach()?0x3010:superWin&&win?spectrum[age/240%7]:win?(jackpot?0xA045:0x4811):bg);
  if(win){
    const char *msg=superWin?"SUPER JACKPOT!":jackpot?"JACKPOT!":paid?"FEVER!":hourly?"TRIPLE!":"MATCH!";
    const int left=120-6*strlen(msg);
    canvas.setTextSize(2);canvas.setTextColor(accent);
    canvas.setCursor(left,1);canvas.print(msg);
    if(!superWin)for(int side:{-1,1}){
      for(int k=0;k<3;k++)sparkle(120+side*(59+18*k),8,2+(age/115+k)%4,k==1?ice:accent);
    }
  }else{
    if(play){
      const char *title=game.stage==SlotGame::Chance||game.stage==SlotGame::Upgrade?"* CHANCE! *":
        game.stage==SlotGame::Spin?(game.reach()?"REACH!  SPACE/OK STOP":"SPACE / OK : STOP"):
        game.stage==SlotGame::Result?"SPACE / OK : SPIN":"...";
      label(120-3*strlen(title),5,game.reach()&&(now/140)%2?ice:gold,title);
    }else if(spinning){label(104,5,gold,"SPIN!");}else{
    label(7,5,ice,"");canvas.printf("%04d.%02d.%02d %s",1900+t.tm_year,1+t.tm_mon,t.tm_mday,
      (const char*[]){"SUN","MON","TUE","WED","THU","FRI","SAT"}[t.tm_wday]);
    label(151,5,gold,online?"SYNC...":manual?"MANUAL":fromUsb?"USB":"NTP");
    label(216,5,TFT_WHITE,"TAB");}
  }
  for(int r=0;r<3;r++){
    int cx=42+78*r;
    uint16_t col=win?accent:r==2?ice:TFT_WHITE;
    canvas.fillRoundRect(cx-36,17,72,70,6,win?accent:0x328E);
    canvas.fillRoundRect(cx-34,19,68,66,5,win?0xD2A0:0x10E6);
    canvas.fillRect(cx-31,22,62,60,win?(jackpot?0x5007:0x200B):0x0843);
    if(win){
      for(int k=0;k<10;k++){
        const bool lit=(k+age/85)%4<2;
        canvas.fillRect(cx-28+6*k,18,3,3,lit?TFT_WHITE:0xFBC0);
        canvas.fillRect(cx+25-6*k,83,3,3,lit?TFT_WHITE:0xFBC0);
      }
      for(int side:{-1,1}){
        sparkle(cx+side*27,30+(age/32+13*r+(side+1)*8)%44,2,accent);
        sparkle(cx+side*28,104,3+(age/130+r)%3,ice);
      }
    }
    int idx=0,prev=0;
    if(!play&&!demo){idx=reelAt(sec,r);prev=reelAt(sec-1,r);}
    int delta=idx==prev?54:step;
    if(play){
      idx=game.position(r,now,delta);
      prev=idx==36?game.stop[r]:(idx+35)%36;
      if(game.stage==SlotGame::Spin&&r==game.n)canvas.drawRoundRect(cx-36,17,72,70,6,gold);
    }
    if(demo)bonusFrame(elapsed,r,idx,prev,delta);
    int jump=(hourly||superWin)?(age>=600&&(age/150)%2?2:0):showPlay?2:0;
    if(play&&r<game.n){
      uint32_t ageStop=now-game.landed[r];
      if(ageStop<150)jump=-game.bounce(r,now);
    }
    if(delta<54)tile(cx-24,28+delta,prev,false);
    tile(cx-24,28+delta-54-jump,idx,showPlay);
    for(int k=0;k<4;k++)for(int sign:{-1,1})canvas.fillRect(cx+sign*(33-k),49+k,1,7-2*k,gold);
    if(demo&&!base)continue;
    digit(cx-19,num[r]/10,col);digit(cx+2,num[r]%10,col);
    if(r<2)for(int y:{97,109})canvas.fillRect(cx+37,y,4,4,phase<500?gold:0x6245);
  }
  if(demo&&!base)label(89,103,gold,"BONUS");
  if(win){
    for(int k=0;k<28;k++)canvas.fillRect(9+8*k,125,5,5,((k+age/80)%5==0)?TFT_WHITE:accent);
    return;
  }
  if(!play&&!demo){label(68,121,ice,"SPACE / OK : SPIN");canvas.fillRect(8,132,224,2,0x2187);canvas.fillRect(8,132,1+int((ms%60000)*223/60000),2,ice);return;}
  canvas.fillRect(8,126,224,3,0x2187);
  canvas.fillRect(8,126,1+int((ms%60000)*223/60000),3,win?gold:ice);
}
// Track physical keys even on menu transitions. Shift changes alone are not keystrokes.
template<class K> bool editKeys(K &kb,bool tab,bool enter,bool del,bool esc){
  static uint64_t previous=0;
  static unsigned controls=0;
  const unsigned held=tab | (enter<<1) | (del<<2) | (esc<<3);
  const unsigned down=held & ~controls;
  controls=held;
  const bool edit=page==Network||page==Password||page==Date||page==Zone;
  uint64_t mask=0;
  for(const auto &pt:kb.keyList()){
    unsigned id=pt.y*14+pt.x;
    if(id>=56)continue;
    uint64_t bit=1ULL<<id;
    mask|=bit;
    if(!edit || (previous&bit) || tab || esc)continue;
    auto raw=kb.getKeyValue(pt).value_first;
    // HID action values coincide with ASCII *, ( and +. Filter before Shift.
    if(raw==KEY_BACKSPACE||raw==KEY_ENTER||raw==KEY_TAB||raw<32||raw>126)continue;
    auto ch=kb.getKey(pt);
    if(ch>=32&&ch<=126){key(char(ch),false,false,false,false);paint=0;}
  }
  previous=mask;
  if(edit&&down){key(0,down&2,down&4,down&1,down&8);blocked=true;paint=0;}
  return edit;
}
bool slotInput(bool down,bool cancel,uint32_t now){
  static bool held=false;
  bool edge=down&&!held&&!blocked;held=down;
  if(cancel&&game.active()){results.finish();blocked=false;}
  if(page!=Clock||!base||fever||cancel){game.stage=SlotGame::Idle;return false;}
  const int64_t ms=base+esp_timer_get_time()/1000+int64_t(offset)*60000;
  int64_t sec=ms/1000;
  if(carry.at&&!carry.valid(sec))carry.at=0;
  if(game.active()&&(sec%3600<4||(sec%86400>=40271&&sec%86400<40275)||(sec%86400>=80542&&sec%86400<80546))){
    // Interrupted rounds leave the previous clock seed unchanged.
    game.stage=SlotGame::Idle;paint=0;
  }
  if(!game.active()&&!down)return false;
  if(!down)blocked=false;
  if(down)blocked=true;
  auto old=game.stage;int before=game.n;
  if(edge&&(!game.active()||(old==SlotGame::Result&&!game.won))){
    if(matchStart(sec)<0&&!webScan&&!webTrial&&!testing){
      int a=random(36),b=(a+1+random(35))%36,c=(b+1+random(35))%36;
      if(c==a)c=(a+1+(b==(a+1)%36))%36;
      results.finish();game.begin(now,a,b,c);
    }
  }else if(game.active()){
    if(old==SlotGame::Result&&now-game.since>=(game.won?4000U:900U))results.finish();
    game.update(now,edge,random(100),random(16),random(34));
  }
  static uint32_t tickAt=0;
  const bool landing=(game.n>before&&game.stage!=SlotGame::Slip&&game.stage!=SlotGame::Upgrade)
    ||(old==SlotGame::Slip&&game.stage==SlotGame::Pause)
    ||(old==SlotGame::Chance&&game.stage==SlotGame::Result);
  if(landing&&clockSound){
    tickAt=now;
    static const uint8_t latch[]={128,143,144,132,123,113,120,124,129,137,131,119,125,131,126,128};
    M5Cardputer.Speaker.tone(710,24,-1,true,latch,sizeof latch);
  }
  if(game.stage!=old||game.n!=before){

    paint=0;
    if(game.stage==SlotGame::Result){

      if(game.won&&!game.sevenWin&&clockSound){
        const auto &snd=SOUND_LIST[game.stop[0]];
        if(snd.wavData&&snd.wavLen)M5Cardputer.Speaker.playWav(snd.wavData,snd.wavLen,3);
      }
    }else if(!landing&&clockSound&&game.active()&&game.stage!=SlotGame::Slip){
      static const uint8_t note[]={128,134,139,143,144,143,139,134,128,122,117,113,112,113,117,122};
      int hz=game.stage==SlotGame::Chance?1480:game.stage==SlotGame::Upgrade?1568:620;
      M5Cardputer.Speaker.tone(hz,115,-1,true,note,sizeof note);
      tickAt=now;
    }
  }
  if(clockSound && game.stage==SlotGame::Spin && uint32_t(now-tickAt)>=(game.reach()?160U:200U)){
    tickAt=now;
    static const uint8_t click[]={128,131,133,134,135,134,133,131,128,125,123,122,121,122,123,125};
    M5Cardputer.Speaker.tone(game.reach()?1047:523,9,-1,true,click,sizeof click);
  }
  if(!game.active()&&M5Cardputer.Keyboard.isPressed())blocked=true;
  if(!paint||uint32_t(now-paint)>=25){
    paint=now;draw(ms);canvas.pushSprite(0,0);
  }
  return true;
}
bool handle(bool pressed,bool tab,bool enter,bool del,bool esc,char c,uint32_t now){

  static uint32_t lastSettings=0;
  if(pressed || page==Board || page==Clock)lastSettings=now;
  else if(!webScan && !webTrial && !testing && uint32_t(now-lastSettings)>=180000UL){
    go(enabled&&base?Clock:Board);lastKeyTime=lastSettings=now;
    if(page==Board){renderUI();return true;}
  }
  if(page==Password && reveal!=M5Cardputer.Keyboard.keysState().fn){
    reveal=M5Cardputer.Keyboard.keysState().fn;paint=0;
  }
  bool editingKeys=editKeys(M5Cardputer.Keyboard,tab,enter,del,esc);
  if(!pressed || (page!=Board && !tab&&!enter&&!del&&!esc&&!c))blocked=false;
  if(page==Board){
    if(saveError && tab && pressed && !blocked){go(Menu);blocked=true;return true;}
    if(blocked)return true;
    if(tab && pressed){
      blocked=true;M5Cardputer.Speaker.stop();isPlaying=false;
      go(base?Clock:Menu);
    }else if(enabled&&base&&!pressed&&!isPlaying&&uint32_t(now-lastKeyTime)>=30000)go(Clock);
    else return false;
  }else if(!editingKeys&&pressed&&!blocked&&(tab||enter||del||esc||c)){
    blocked=true;key(c,enter,del,tab,esc);paint=0;
    if(page==Board){lastKeyTime=now;renderUI();return true;}
  }
  if(page==Clock && !base&&!online&&!discovering)go(Menu);
  const int64_t ms=base+esp_timer_get_time()/1000+int64_t(offset)*60000;
  static int64_t lastBucket=-1;
  const bool running=page==Clock&&base;
  // 2 Hz for the colon, 40 Hz for rolling or matched reels.
  const bool motion=running && (ms%1000<250 || matchStart(ms/1000)>=0);
  const int64_t bucket=running?ms/500:0;
  if(!paint || bucket!=lastBucket || (motion && uint32_t(now-paint)>=25)){
    paint=now;lastBucket=bucket;
    if(running)draw(ms);
    else if(page==Clock){canvas.fillSprite(bg);label(12,50,ice,ntp?"Syncing time......":"Connecting Wi-Fi...");label(12,78,gold,"TAB Settings   ESC Back");}
    else panel();
    canvas.pushSprite(0,0);
  }
  return true;
}
}
