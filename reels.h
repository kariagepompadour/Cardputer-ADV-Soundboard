#pragma once
// Clock follows SOUND TERRARIUM's UTC + local offset and offline fallback.
// Separate NVS namespace. Never read other applications' Wi-Fi credentials.
namespace Reels {
enum Page { Board, Clock, Menu, Date, Network, Password, Zone };
Page page=Board;
String input,ssid,pass,proposed;
int offset=540,editing=540;
bool failed=false,enabled=true,autoNet=true,blocked=false,invalid=false,online=false,manual=false;
bool saveError=false,ntp=false,ntpFailed=false,testing=false;
uint32_t attempt=0,paint=0;
int failures=0;
int64_t base=0;
volatile bool notified=false;
bool store(const char *name,int v){
  Preferences p;
  if(!p.begin("sbclock",false)){saveError=true;return false;}
  saveError=(!strcmp(name,"zone")?p.putInt(name,v):p.putBool(name,v))==0;
  p.end();return !saveError;
}
#ifndef SB_USB_ONLY
String trialName,trialSecret;
struct Credentials{char name[33];char secret[64];};
void synced(struct timeval *tv){if(tv&&tv->tv_sec>=1704067200LL&&tv->tv_sec<4102444800LL)notified=true;}
void disconnect(){
  if(ntp)esp_sntp_stop();
  if(online)WiFi.disconnect(true,false);
  notified=false;online=ntp=testing=false;trialName="";trialSecret="";paint=0;
}
bool removeKey(Preferences &p,const char *k){return !p.isKey(k)||p.remove(k);}
void forget(){
  disconnect();failed=false;
  Preferences p;
  if(!p.begin("sbclock",false)){saveError=true;return;}
  bool ok=removeKey(p,"ssid") && removeKey(p,"pass") && removeKey(p,"wifi");
  p.end();saveError=!ok;
  if(ok){ssid="";pass="";proposed="";}
}
void connectClock(bool trial=false){
  if(isPlaying||(!trial&&!ssid.length()))return;
  disconnect();
  if(trial){trialName=proposed;trialSecret=input;}testing=trial;failed=false;online=true;
  WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(false);
  WiFi.begin(trial?proposed.c_str():ssid.c_str(),trial?input.c_str():pass.c_str());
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
  bool ok=p.putBytes("wifi",&c,sizeof c)==sizeof c;
  if(ok){
    ssid=c.name;pass=c.secret;
    ok=removeKey(p,"ssid")&&removeKey(p,"pass");
  }
  p.end();saveError=!ok;
}
#else
void disconnect(){paint=0;}
#endif
bool fromUsb=false;
void usbClock(uint32_t now){
  static char line[48];
  static int count=0;
  static uint32_t sent=0;
  static bool acknowledged=false;
  if(!Serial){count=0;acknowledged=false;return;}
  if(uint32_t(now-sent)>=(acknowledged?3000UL:1000UL) && Serial.availableForWrite()>=24){
    Serial.print("SOUNDBOARD-79 READY\n");sent=now;
  }
  for(int i=0;i<64 && Serial.available();i++){
    int c=Serial.read();
    if(c<0)return;
    if(c=='\r')continue;
    if(c!='\n'){
      if(count>=0 && count<47 && c>=32 && c<=126)line[count++]=char(c);
      else count=-1;
      continue;
    }
    int len=count;count=0;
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
    disconnect();manual=false;failed=false;fromUsb=true;attempt=now;failures=0;paint=0;
    base=utc-esp_timer_get_time()/1000;
    offset=zone;acknowledged=true;
    Serial.print("SB79 OK\n");
  }
}
void begin(){
  Serial.begin(115200);
  Preferences p;
  if(p.begin("sbclock",true)){
    offset=p.getInt("zone",540);enabled=p.getBool("auto",true);
#ifndef SB_USB_ONLY
    autoNet=p.getBool("net",true);
    Credentials c={};
    if(p.isKey("wifi")){
      if(p.getBytes("wifi",&c,sizeof c)==sizeof c && !c.name[32] && !c.secret[63]){
        ssid=c.name;pass=c.secret;
      }else saveError=true;
    }else{ssid=p.getString("ssid","");pass=p.getString("pass","");}
#endif
    p.end();
  }
#ifndef SB_USB_ONLY
  if(autoNet&&ssid.length())connectClock();
#endif
}
uint32_t retryDelay(){
  const uint32_t delays[]={300000,900000,3600000,21600000};
  return base||failures==0?21600000:delays[min(failures-1,3)];
}
void tick(uint32_t now){
#ifndef SB_USB_ONLY
  if(!online){
    if(autoNet&&!manual&&!isPlaying&&ssid.length() && uint32_t(now-attempt)>=retryDelay())connectClock();
    return;
  }
  if(!ntp && WiFi.status()==WL_CONNECTED && uint32_t(WiFi.localIP())!=0){
    if(testing){commitTrial();testing=false;trialName="";trialSecret="";}
    ntp=true;notified=false;attempt=now;paint=0;
    sntp_set_time_sync_notification_cb(synced);
    configTzTime("UTC0","ntp.nict.jp","pool.ntp.org","time.google.com");
  }
  if(ntp && notified){
    timeval tv={};gettimeofday(&tv,nullptr);
    if(tv.tv_sec>=1704067200LL&&tv.tv_sec<4102444800LL){
      base=int64_t(tv.tv_sec)*1000+tv.tv_usec/1000-esp_timer_get_time()/1000;
      manual=fromUsb=failed=false;failures=0;disconnect();attempt=now;return;
    }
  }
  if(uint32_t(now-attempt)>=30000){
    ntpFailed=ntp;disconnect();failed=true;attempt=now;failures=min(failures+1,4);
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
  disconnect();failed=false;manual=true;fromUsb=false;
  base=(int64_t(epoch)-offset*60)*1000-esp_timer_get_time()/1000;
  return true;
}
void go(Page next){page=next;paint=0;input="";invalid=false;editing=offset;}
void key(char c,bool enter,bool del,bool tab,bool esc){
  if(page==Clock){go(tab?Menu:Board);return;}
  if(esc||tab){if(page==Menu)saveError=false;go(page==Menu?Board:Menu);return;}
  if(page==Menu){
    saveError=false;
    switch(tolower((unsigned char)c)){
      case 'm':go(Date);break;
      case 'z':go(Zone);break;
      case 'a':if(store("auto",!enabled))enabled=!enabled;break;
#ifndef SB_USB_ONLY
      case 'w':go(Network);break;
      case 'r':if(ssid.length()&&!isPlaying){connectClock();go(Clock);}break;
      case 'n':if(store("net",!autoNet)){
        autoNet=!autoNet;
        if(!autoNet)disconnect();
        else if(!isPlaying&&ssid.length())connectClock();
      }break;
      case 'x':forget();break;
#endif
    }
    if(enter && (base||online))go(Clock);
    return;
  }
  if(page==Zone){
    if(c=='-'||c==',')editing=max(-720,editing-15);
    if(c=='='||c=='+'||c=='/')editing=min(840,editing+15);
    if(enter){if(store("zone",editing))offset=editing;go(Menu);}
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
    if(!isPlaying){connectClock(true);go(Clock);}
#endif
  }
}
constexpr uint16_t gold=0xFE85, ice=0x57FF,bg=0x0863;
void label(int x,int y,uint16_t color,const char* text){
  canvas.setTextSize(1);canvas.setTextColor(color);canvas.setCursor(x,y);canvas.print(text);
}
void panel(){
  canvas.fillSprite(bg);
  label(9,7,gold,"SOUND BOARD   /   REEL CLOCK");
  canvas.fillRect(8,21,224,1,0x3209);
  if(page==Menu){
    label(8,26,ice,"M Manual   Z Zone   USB: PC sync");
    label(8,40,TFT_WHITE,enabled?"A Auto clock: ON":"A Auto clock: OFF");
#ifndef SB_USB_ONLY
    label(8,54,TFT_WHITE,autoNet?"W Wi-Fi    N Auto Wi-Fi: ON":"W Wi-Fi    N Auto Wi-Fi: OFF");
    if(ssid.length())label(8,68,TFT_WHITE,"R Sync now    X Forget Wi-Fi");
#endif
    label(8,82,ice,"UTC");canvas.printf("%c%02d:%02d",offset<0?'-':'+',abs(offset)/60,abs(offset)%60);
    label(8,96,gold,saveError?"Save failed - check settings":online?(ntp?"Waiting for NTP":"Connecting Wi-Fi"):failed?(ntpFailed?"NTP failed":"Wi-Fi failed"):base?"Time set":"Set time first");
    label(8,116,ice,base?"ENTER View clock   ESC Back":"ESC Back");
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
void tile(int x,int y,int idx,bool animate){
  const SoundItem &s=SOUND_LIST[idx%TOTAL_SOUNDS];
  auto pixels=animate?s.spritePlay:s.spriteIdle;
  for(int j=0;j<16;j++){
    int top=y+3*j,lo=max(23,top),hi=min(81,top+3);
    if(lo>=hi)continue;
    for(int i=0;i<16;i++){
      uint8_t col=pgm_read_byte(pixels+j*16+i);
      if(col && col<8)canvas.fillRect(x+3*i,lo,3,hi-lo,PALETTE[col]);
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
int rawSlot(int64_t sec,int reel){
  // The last second of a full cycle also matches. Swap its seconds
  // symbol with :56 to finish the celebration before the next hour.
  if(reel==2 && sec%3600>=3596 && (sec/3600)%TOTAL_SOUNDS==TOTAL_SOUNDS-1){
    if(sec%3600==3596)sec+=3;
    else if(sec%3600==3599)sec-=3;
  }
  return (sec/(reel==0?3600:reel==1?60:1))%TOTAL_SOUNDS;
}
// Keep the winning artwork through four second ticks, including the 220 ms roll.
// Derive the result from wall time so skipped frames and clock corrections are safe.
int64_t matchStart(int64_t sec){
  for(int back=0;back<4;back++){
    int64_t at=sec-back;
    if(at%3600==0 || (rawSlot(at,0)==rawSlot(at,1) && rawSlot(at,1)==rawSlot(at,2)))return at;
  }
  return -1;
}
int reelAt(int64_t sec,int reel){
  const int64_t start=matchStart(sec);
  return start<0?rawSlot(sec,reel):rawSlot(start,0);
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
bool fever=false,sounded=false;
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
  const int64_t start=matchStart(sec);
  const bool hourly=start>=0 && start%3600==0;
  const bool jackpot=demo?!spinning:(hourly && t.tm_hour==12);
  const int age=demo?elapsed-hitTime:start<0?-1:int(ms-start*1000)-220;
  const bool win=age>=0;
  const bool showPlay=win && playFrame(demo?winner:rawSlot(start,0),age);
  const uint16_t accent=jackpot?0xFFE7:gold;
  canvas.fillSprite(win?(jackpot?0xA045:0x4811):bg);
  if(win){
    const char *msg=jackpot?"JACKPOT!":hourly?"TRIPLE!":"MATCH!";
    const int left=120-6*strlen(msg);
    canvas.setTextSize(2);canvas.setTextColor(accent);
    canvas.setCursor(left,1);canvas.print(msg);
    for(int side:{-1,1}){
      for(int k=0;k<3;k++)sparkle(120+side*(59+18*k),8,2+(age/115+k)%4,k==1?ice:accent);
    }
  }else{
    if(spinning){label(104,5,gold,"SPIN!");}else{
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
    int idx=reelAt(sec,r),prev=reelAt(sec-1,r);
    int delta=idx==prev?54:step;
    if(demo)bonusFrame(elapsed,r,idx,prev,delta);
    int jump=showPlay?2:0;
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
  canvas.fillRect(8,126,224,3,0x2187);
  canvas.fillRect(8,126,1+int((ms%60000)*223/60000),3,win?gold:ice);
}
bool handle(bool pressed,bool tab,bool enter,bool del,bool esc,char c,uint32_t now){

  if(!pressed || (page!=Board && !tab&&!enter&&!del&&!esc&&!c))blocked=false;
  if(page==Board){
    if(saveError && tab && pressed && !blocked){go(Menu);blocked=true;return true;}
    if(blocked)return true;
    if(tab && pressed){
      blocked=true;M5Cardputer.Speaker.stop();isPlaying=false;
      go(base?Clock:Menu);
    }else if(!saveError&&enabled&&base&&!pressed&&!isPlaying&&uint32_t(now-lastKeyTime)>=30000)go(Clock);
    else return false;
  }else if(pressed&&!blocked&&(tab||enter||del||esc||c)){
    blocked=true;key(c,enter,del,tab,esc);paint=0;
    if(page==Board){lastKeyTime=now;renderUI();return true;}
  }
  if(page==Clock && (saveError||(!base&&!online)))go(Menu);
  const int64_t ms=base+esp_timer_get_time()/1000+int64_t(offset)*60000;
  static int64_t lastBucket=-1;
  const bool running=page==Clock&&base;
  // 2 Hz for the colon, 40 Hz for rolling or matched reels.
  const bool motion=running && (ms%1000<250 || matchStart(ms/1000)>=0);
  const int64_t bucket=running?ms/500:0;
  if(!paint || bucket!=lastBucket || (motion && uint32_t(now-paint)>=25)){
    paint=now;lastBucket=bucket;
    if(running)draw(ms);
    else if(page==Clock){canvas.fillSprite(bg);label(12,50,ice,ntp?"Waiting for NTP...":"Connecting Wi-Fi...");label(12,78,gold,"TAB Settings   ESC Back");}
    else panel();
    canvas.pushSprite(0,0);
  }
  return true;
}
}
