// Runs the sign's real store, api and screens code on a computer, behind a small web server.
#include <arpa/inet.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <chrono>
#include <random>
#include "../door-sign/src/api.h"
#include "../door-sign/src/page.h"
#include "../door-sign/src/screens.h"
static uint32_t skew=0;
struct Fake:Hardware{ std::mt19937 g{std::random_device{}()}; std::string tr; uint32_t busyTill=0,tryAt=0; bool own=false; std::string tn;
 uint32_t millis()override{return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()+skew;}
 uint32_t random()override{return g();} int batteryMillivolts()override{return 3905;} bool screenBusy()override{return (int32_t)(busyTill-millis())>0;}
 std::string wifiName()override{return own?"Door sign 4F2A":"Home Wi-Fi";} bool ownWifi()override{return own;} std::string nearbyWifi()override{return "[\"Home Wi-Fi\",\"Cafe \\\"5\\\"\"]";}
 void tryWifi(const std::string&n,const std::string&)override{tr="trying";tn=n;tryAt=millis()+1500;} std::string wifiTry()override{if(tr=="trying"&&millis()>tryAt)tr=tn=="Home Wi-Fi"?"ok":"failed";return tr;} };
static void pgm(const char*n,const uint8_t*p){FILE*f=fopen(n,"wb");fprintf(f,"P4\n800 480\n");fwrite(p,1,kPictureBytes,f);fclose(f);}
#define CHECK(x) do{ if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);bad++;} else good++; }while(0)
static int good=0,bad=0;
static void units(const std::string&dir){
 Store s; CHECK(s.begin(dir)); CHECK(s.signs().size()==4); CHECK(s.current()==1);
 std::vector<uint8_t>a(kPictureBytes,0x5A),b(kPictureBytes);
 int id=s.save(0,"  Hi\tthere\n ",a.data()); CHECK(id==5); CHECK(s.find(5)->name=="Hi there"); CHECK(s.load(5,b.data())&&a==b);
 CHECK(s.neighbour(1,-1)==5); CHECK(s.neighbour(5,1)==1); CHECK(s.neighbour(1,-7)==4); CHECK(s.neighbour(99,1)==1);
 CHECK(s.setCurrent(5)); CHECK(!s.setCurrent(77)); CHECK(s.move(5,-1)); CHECK(!s.move(1,-1));
 CHECK(s.set({{"ssid","My = net"},{"pin","1234"}}));
 {Store t; CHECK(t.begin(dir)); CHECK(t.current()==5); CHECK(t.signs()[3].id==5); CHECK(t.get("ssid")=="My = net"); CHECK(t.forget()); CHECK(t.get("pin")==""); CHECK(t.signs().size()==5);
  CHECK(t.remove(5)); CHECK(t.current()==4); CHECK(!t.remove(5)); int n=t.save(0,"x",a.data()); CHECK(n==6);
  // a picture cut short by lost power is left out, and its number isn't used again
  truncate((dir+"/s6.bin").c_str(),100); Store u; CHECK(u.begin(dir)); CHECK(!u.find(6)); CHECK(u.save(0,"y",a.data())==7);
  while(u.signs().size()<Store::kMaxSigns) CHECK(u.save(0,"fill",a.data())); CHECK(u.save(0,"over",a.data())==0); CHECK(u.save(7,"again",b.data())==7);}
 CHECK(Store::tidy(std::string(47,'a')+"\xC3\xA9")==std::string(47,'a')); CHECK(Store::tidy("\n")=="Sign");
 uint8_t o[4]; const uint8_t ok[]={129,7,0,9},over[]={200,7},cut[]={5,1}; CHECK(unpack(ok,4,o,4)&&o[2]==7&&o[3]==9); CHECK(!unpack(over,2,o,4)); CHECK(!unpack(cut,2,o,4)); CHECK(!unpack(ok,4,o,3));
 CHECK(urlDecode("a%20b+c%zz%4")=="a b c%zz%4"); CHECK(batteryPercent(4300)==100&&batteryPercent(3000)==0&&batteryPercent(3800)==50);
 Fake hw; Store f; mkdir((dir+"/2").c_str(),0755); CHECK(f.begin(dir+"/2")); Api api(f,hw); api.startSession(); CHECK(api.code().size()==6);
 Request r; r.method="GET"; r.path="/api/state"; CHECK(api.handle(r).status==401); r.code="ABCDEF"; CHECK(api.handle(r).status==401); r.code=api.code(); CHECK(api.handle(r).status==200);
 auto post=[&](const char*p,std::map<std::string,std::string>m){Request q;q.method="POST";q.path=p;q.form=m;q.code=api.code();q.pass=r.pass;return api.handle(q);};
 CHECK(post("/api/settings",{{"pin","12"}}).status==400); CHECK(post("/api/settings",{{"pin","12a4"}}).status==400); CHECK(post("/api/settings",{{"pin","2468"}}).status==200);
 CHECK(api.handle(r).status==401); CHECK(post("/api/show",{{"id","2"}}).status==401); CHECK(post("/api/done",{}).status==401); CHECK(!api.sessionOver());
 CHECK(post("/api/login",{{"pin","0000"}}).status==403); auto l=post("/api/login",{{"pin","2468"}}); CHECK(l.status==200); r.pass=l.body.substr(9,20); CHECK(api.handle(r).status==200);
 CHECK(post("/api/show",{{"id","2"}}).status==200); CHECK(api.takeShow()==2&&api.takeShow()==0); CHECK(post("/api/show",{{"id","9"}}).status==404);
 for(int i=0;i<5;i++)post("/api/login",{{"pin","1"}}); CHECK(post("/api/login",{{"pin","2468"}}).status==429);
 Request up;up.method="POST";up.path="/api/sign";up.code=api.code();up.pass=r.pass;up.query={{"name","A"},{"show","1"}};up.body=a.data();up.size=47999; CHECK(api.handle(up).status==400); up.size=48000; CHECK(api.handle(up).body=="{\"id\":5}"); CHECK(api.takeShow()==5);
 CHECK(post("/api/wifi",{{"name",""}}).status==400); CHECK(post("/api/wifi",{{"name","x"},{"password","short"}}).status==400);
 CHECK(post("/api/delete",{{"id","5"}}).status==200); CHECK(api.takeShow()!=5);
 for(int i=1;i<=4;i++)post("/api/delete",{{"id",std::to_string(i)}}); CHECK(f.signs().size()==1);
 r.method="PUT"; CHECK(api.handle(r).status==405);
 skew+=2*60000; CHECK(!api.sessionOver()); skew+=61000+60000; CHECK(api.sessionOver()); api.startSession(); CHECK(!api.sessionOver()); 
 for(int i=0;i<21;i++){skew+=60000;api.touch();} CHECK(api.sessionOver());
 printf("%d checks passed, %d failed\n",good,bad);
}
int main(int c,char**v){ std::string dir=v[2]; mkdir(dir.c_str(),0755);
 if(!strcmp(v[1],"units")){units(dir);return bad!=0;}
 if(!strcmp(v[1],"screens")){ std::vector<uint8_t>p(kPictureBytes); Canvas k(p.data()); auto o=[&](const char*n){pgm((dir+"/"+n+".pbm").c_str(),p.data());};
  drawEditScreen(k,"Home Wi-Fi 2.4GHz with a long name","192.168.100.100","K7MQ2X",3);o("edit"); drawSetupScreen(k,"Door sign 4F2A","48213097","192.168.4.1","K7MQ2X","Let's get me online");o("setup"); drawChargeMe(k);o("charge"); drawMessage(k,"All forgotten","The Wi-Fi and PIN are gone. Your saved signs are still here.","Press Edit to set me up again.");o("message"); drawSelfTest(k,"1.0",3905,4);o("test");
  Store s;mkdir((dir+"/st").c_str(),0755);s.begin(dir+"/st");for(auto&g:s.signs()){s.load(g.id,p.data());if(g.id==1)drawLowBatteryBadge(k);o(("starter"+std::to_string(g.id)).c_str());} return 0;}
 Fake hw; Store store; store.begin(dir); Api api(store,hw); api.startSession(); if(c>4)hw.own=true;
 int ls=socket(AF_INET,SOCK_STREAM,0),one=1;setsockopt(ls,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(atoi(v[3]));a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);bind(ls,(sockaddr*)&a,sizeof a);listen(ls,16);
 printf("%s\n",api.code().c_str());fflush(stdout); std::vector<uint8_t>p(kPictureBytes);
 while(true){int s=accept(ls,0,0);if(s<0)continue;std::string d;char b[8192];ssize_t n;size_t h=std::string::npos,len=0;
  while((n=recv(s,b,sizeof b,0))>0){d.append(b,n);if(h==std::string::npos&&(h=d.find("\r\n\r\n"))!=std::string::npos){std::string l=d.substr(0,h);for(auto&x:l)x=tolower(x);size_t q=l.find("content-length:");if(q!=std::string::npos)len=atoi(l.c_str()+q+15);}if(h!=std::string::npos&&d.size()>=h+4+len)break;}
  if(h==std::string::npos){close(s);continue;}
  std::string head=d.substr(0,h),body=d.substr(h+4);auto hdr=[&](std::string k){std::string l=head;for(auto&x:l)x=tolower(x);size_t q=l.find("\r\n"+k+":");if(q==std::string::npos)return std::string();q+=k.size()+3;size_t e=head.find("\r\n",q);std::string r=head.substr(q,e-q);while(!r.empty()&&r[0]==' ')r.erase(0,1);return r;};
  Request r;r.method=head.substr(0,head.find(' '));std::string u=head.substr(r.method.size()+1);u=u.substr(0,u.find(' '));size_t qm=u.find('?');r.path=u.substr(0,qm);if(qm!=std::string::npos)r.query=parseForm(u.substr(qm+1));r.code=hdr("x-code");r.pass=hdr("x-pass");
  if(hdr("content-type").find("urlencoded")!=std::string::npos)r.form=parseForm(body);r.body=(const uint8_t*)body.data();r.size=body.size();
  std::string o;if(r.path=="/"){o="HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\nConnection: close\r\nContent-Length: "+std::to_string(sizeof kPage)+"\r\n\r\n";o.append((const char*)kPage,sizeof kPage);}
  else{Reply y=api.handle(r);if(y.sign){y.body.resize(kPictureBytes);store.load(y.sign,(uint8_t*)&y.body[0]);}o="HTTP/1.1 "+std::to_string(y.status)+" X\r\nContent-Type: "+y.type+"\r\nConnection: close\r\nContent-Length: "+std::to_string(y.body.size())+"\r\n\r\n"+y.body;}
  for(size_t i=0;i<o.size();){ssize_t k=send(s,o.data()+i,o.size()-i,MSG_NOSIGNAL);if(k<=0)break;i+=k;}close(s);
  if(!hw.screenBusy()){if(int id=api.takeShow()){store.load(id,p.data());pgm((dir+"/door.pbm").c_str(),p.data());hw.busyTill=hw.millis()+3000;}}
 }}
