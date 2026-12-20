#pragma once
// All game deadlines use unsigned relative milliseconds. Only the carry uses civil time.
struct Carry {
 int64_t at=0;
 int face[3]={};
 bool valid(int64_t s)const{return at>0&&s>=at&&s/3600==at/3600;}
 mutable int64_t cachedAt=-1;
 mutable int key=-1;
 mutable uint8_t minutes[60]={};
 int get(int64_t s,int r)const{
   int l=face[0],m=face[1],v=(face[2]+s-at)%36;
   if(!r)return l;
   int tag=(l*36+m)*36+face[2];
   int baseMinute=at/60%1440,minute=s/60%1440;
   int first=(l+72-face[2]+int(at%60))%36;
   if(cachedAt!=at||key!=tag){
     cachedAt=at;key=tag;
     for(int k=baseMinute;k/60==baseMinute/60;k++){
       minutes[k%60]=m;
       if(k!=baseMinute&&k!=671&&k!=1342&&m==l&&first<24)m=(m+1)%36;
       m=(m+1)%36;first=(first+12)%36;
     }
   }
   m=minutes[minute%60];
   first=(l+72-face[2]+int(at%60)+(minute-baseMinute)*12)%36;
   if(minute!=baseMinute&&minute!=671&&minute!=1342&&m==l&&first<24&&s%60>=first+4)m=(m+1)%36;
   if(r==1)return m;
   if(s>at&&l==m&&v==l&&(s/60==at/60||s%3600>=3597||s/60%1440==671||s/60%1440==1342))return (v+1)%36;
   return v;
 }
} carry;
struct SlotGame {
 enum Stage {Idle,Spin,Slip,Pause,Chance,Upgrade,Result};
 Stage stage=Idle;
 int stop[3]={},n=0,origin[3]={},speed=100,steps=0;
 uint32_t since=0,turn=0,deadline=0;
 bool automatic=false;
 bool won=false,sevenWin=false;
 // Display only. Keep the chosen symbol independent of the spring motion.
 uint32_t landed[3]={};
 int bounce(int r,uint32_t now)const{
   static constexpr int8_t y[]={0,1,3,2,-1,-1};
   if(r>=n||stage==Upgrade||(r==2&&(stage==Slip||stage==Chance)))return 0;
   uint32_t elapsed=now-landed[r];
   return elapsed<150?y[elapsed/25]:0;
 }
 bool reach()const{return n==2&&stop[0]==stop[1];}
 bool active()const{return stage!=Idle;}
 void begin(uint32_t now,int a,int b,int c){
   *this=SlotGame{};stage=Spin;since=turn=now;deadline=3000;
   origin[0]=a;origin[1]=b;origin[2]=c;
 }
 int position(int r,uint32_t now,int &delta)const{
   delta=54;
   uint32_t t=now-since;
   if(stage==Upgrade||(stage==Result&&sevenWin)){
     if(stage==Upgrade)delta=int(t<220?t:220)*54/220;
     return 36;
   }
   if(r==2&&stage==Slip){delta=int(t<200?t:200)*54/200;return (stop[2]+1)%36;}
   if(r==2&&stage==Chance){
     int left=1800-int(t<1800?t:1800);
     int q=steps*540-(steps*540LL*left*left/3240000);
     delta=q%540/10;
     return (stop[2]+q/540+1)%36;
   }
   if(r<n)return stop[r];
   uint32_t u=now-turn;
   delta=int(u%speed)*54/speed;
   return (origin[r]+u/speed+1)%36;
 }
 int centered(int r,uint32_t now)const{
   int d,i=position(r,now,d);
   return (i+35+(d>=27))%36;
 }
 void finish(uint32_t now,bool promote){
   since=now;won=stop[0]==stop[1]&&stop[1]==stop[2];
   stage=won&&promote?Upgrade:Result;
 }
 void update(uint32_t now,bool press,int roll,int bonus,int miss=0){
   uint32_t t=now-since;
   switch(stage){
    case Spin:{
      if(automatic&&n&&now-landed[n-1]<125)return;
      if(!press&&t<deadline)return;
      automatic=t>=deadline;
      uint32_t when=t>=deadline?since+deadline:now;
      landed[n]=now;stop[n]=centered(n,when);++n;
      if(n==1)deadline=5000;
      if(n==2){
        deadline=7000;
        if(reach()){uint32_t phase=when-turn;origin[2]=(origin[2]+phase/100)%36;turn=when-(phase%100*160+50)/100;speed=160;deadline=when-since+6000;}
      }
      if(n==3){
        if(stop[0]==stop[1]&&stop[1]==stop[2])finish(now,bonus==0);
        else {since=now;stage=roll<15?Slip:Pause;}
      }
      break;
    }
    case Slip:if(t>=200){landed[2]=now;stop[2]=(stop[2]+1)%36;stage=Pause;since=now;}break;
    case Pause:if(t>=800){
      if(stop[0]==stop[1]&&stop[2]!=stop[0]&&roll<40){
        stage=Chance;since=now;
        int target=(stop[0]+36-stop[2])%36;
        int other=1+miss%34;
        steps=36+(bonus<4?target:other+(other>=target));
      }else finish(now,bonus==0);
    }break;
    case Chance:if(t>=1800){landed[2]=now;stop[2]=(stop[2]+steps)%36;finish(now,bonus==0);}break;
    case Upgrade:if(t>=220){for(auto &stamp:landed)stamp=now;stage=Result;sevenWin=true;since=now;}break;
    case Result:if(t>=(won?4000U:900U))stage=Idle;break;
    default:break;
   }
 }
} game;
