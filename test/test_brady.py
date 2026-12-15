"""Host assertions for the actual Brady encoder, parser and bounded session."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r'''
#include "services/brady.cpp"
#include <cassert>
#include <vector>
#include <string>
#include <algorithm>
static bool connected=false;
static std::vector<uint8_t> incoming;
static std::string selected;
static unsigned sends=0, ownership_sends=0;
static std::string opened_write;
static bool fail_send=false;
static int terminal=0;
static bool change_during_print=false, change_early=false;
static unsigned print_sends=0;
static BradySession* active_session=nullptr;
static void queueStatus(const char* text);
bool bleTalkConnected(){return connected;}
bool bleTalkRxOverflowed(){return false;}
BleWriteResult bleTalkOpen(const char*,const BleTalkEndpoint& ep,BleProgressFn){
 assert(ep.retry_connect_timeout==(std::string(ep.write_uuid)==BRADY_REQUEST));
 opened_write=ep.write_uuid;connected=true;return BLE_WRITE_OK;
}
BleWriteResult bleTalkClose(){connected=false;return BLE_WRITE_OK;}
bool bleTalkSelectWrite(const char* uuid,bool){selected=uuid;return connected;}
bool bleTalkSend(const uint8_t* data,size_t){
 ++sends;
 if(selected==BRADY_SESSION) ++ownership_sends;
 if(selected==BRADY_PRINT){
  ++print_sends;
  if(change_early){
   const char json[]="{\"PropertyGetResponses\":[{\"ID\":\"004D\",\"Value\":\"654321\",\"Status\":\"Successful\"}]}";
   uint8_t frame[256];size_t n=bradyPiclPacket(json,frame,sizeof(frame));incoming.insert(incoming.end(),frame,frame+n);
  }
 }
 if(terminal && selected==BRADY_PRINT && data[0]==3){
 std::string text = (terminal==1 || terminal==3) ? std::string(active_session->job_name)+": Successful" : "old: Successful";
 if(change_during_print){
  const char json[]="{\"PropertyGetResponses\":[{\"ID\":\"000C\",\"Value\":\"149\",\"Status\":\"Successful\"}]}";
  uint8_t frame[256];size_t n=bradyPiclPacket(json,frame,sizeof(frame));incoming.insert(incoming.end(),frame,frame+n);
 }
 queueStatus(text.c_str());
 if(terminal==3){
  const char json[]="{\"PropertyGetResponses\":[{\"ID\":\"0005\",\"Value\":\"True\",\"Status\":\"Successful\"}]}";
  uint8_t frame[256];size_t n=bradyPiclPacket(json,frame,sizeof(frame));incoming.insert(incoming.end(),frame,frame+n);
 }
 }
 return connected && !fail_send;
}
size_t bleTalkMaxWrite(){return 182;}
size_t bleTalkRead(uint8_t* out,size_t n,uint32_t){
 n=std::min(n,incoming.size());memcpy(out,incoming.data(),n);incoming.erase(incoming.begin(),incoming.begin()+n);return n;
}
void bleTalkSetPhase(BleSessionPhase){}
void bleTalkSetProgress(size_t,size_t){}
static std::vector<uint8_t> packet(const char* text){
 std::vector<uint8_t> p(20+strlen(text));
 assert(bradyPiclPacket(text,p.data(),p.size())==p.size());return p;
}
static void queueStatus(const char* text){
 char json[256];snprintf(json,sizeof(json),"{\"PropertyGetResponses\":[{\"ID\":\"0029\",\"Value\":\"%s\",\"Status\":\"Successful\"}]}",text);
 auto p=packet(json);incoming.insert(incoming.end(),p.begin(),p.end());
}
static void property(BradySession& s,const char* id,const char* value,const char* status="Successful"){
 char json[256];snprintf(json,sizeof(json),"{\"PropertyGetResponses\":[{\"ID\":\"%s\",\"Value\":\"%s\",\"Status\":\"%s\"}]}",id,value,status);
 auto p=packet(json);assert(bradyReceive(s,p.data(),p.size()));
}
int main(){
 assert(bradyModelFromName(nullptr)==BRADY_UNKNOWN);
 for(auto name:{"", "Brady", "M211 M511"}) assert(bradyModelFromName(name)==BRADY_UNKNOWN);
 assert(bradyModelFromName("Brady M211 ABC")==BRADY_M211);
 assert(bradyModelFromName("M511-123")==BRADY_M511);
 BradySession media{};media.status.model=BRADY_M511;
 property(media,"004D","5153508");
 assert(strcmp(media.status.y_number,"5153508")==0);
 const auto generation=media.media_generation;
 property(media,"0006","True");
 assert(media.refresh_needed && media.media_generation>generation);
 property(media,"0066","True");assert(media.status.locked_open);
 property(media,"0066","False");assert(!media.status.locked_open && media.refresh_needed);
 media.refreshing=true;media.refresh_needed=false;media.status.valid=0x7fff;
 property(media,"004D","999");assert(media.refresh_needed && !bradyReady(media.status));
 media.refreshing=true;media.refresh_needed=false;media.status.valid=0x7fff;media.status.errors=0;
 property(media,"0006","True");assert(media.refresh_needed && !bradyReady(media.status));
 media.refreshing=false;media.refresh_needed=false;media.status.valid=0x7fff;media.status.cartridge[0]=0;
 property(media,"002A","Invalid Value","Property Not Found");assert(!media.refresh_needed);
 uint8_t guid[17];
 const uint8_t want[]={0x33,0x22,0x11,0,0x55,0x44,0x77,0x66,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff,1};
 assert(bradyOwnershipBytes({"00112233-4455-6677-8899-aabbccddeeff",true},guid));
 assert(memcmp(guid,want,17)==0);
 assert(bradyOwnershipBytes({"00112233-4455-6677-8899-aabbccddeeff",false},guid)&&guid[16]==0);
 for(auto bad:{"", "00112233445566778899aabbccddeeff","00112233-4455-6677-8899-aabbccddeefg","00112233-4455-6677-8899-aabbccddeeff0"})
 assert(!bradyOwnershipBytes({bad,false},guid));
 std::vector<uint8_t> data(4200,0xaa); uint8_t out[151]; BradyChunks c{};
 assert(bradyChunksBegin(c,{data.data(),data.size()},182));
 unsigned count=0;size_t n;
 while((n=bradyChunkNext(c,out,sizeof(out)))){
 assert(n<=151 && out[1]==(count&255) && out[2]==(count>>8));
 if(count==27)assert(out[0]==2);
 else if(count==28)assert(out[0]==3 && n==59);
 else assert(out[0]==1);
 ++count;
 }
 assert(count==29);
 assert(!bradyChunksBegin(c,{data.data(),0},182));
 assert(!bradyChunksBegin(c,{data.data(),BRADY_MAX_JOB_BYTES+1},182));
 assert(!bradyChunksBegin(c,{data.data(),20},3));
 data.resize(4400);
 assert(bradyChunksBegin(c,{data.data(),4400},20));
 for(unsigned i=0;i<=256;++i){assert(bradyChunkNext(c,out,sizeof(out))<=20); if(i==256)assert(out[1]==0&&out[2]==1);}
 auto p=packet("{}");
 const uint8_t prefix[]={0x96,0xc2,0xf7,0x4a,0x1d,0x21,0x42,0x32,0x86,0x78,0x20,0xef,0xe9,0x7b,0xc2,0xd3,2,0,0,0};
 assert(memcmp(p.data(),prefix,20)==0);
 BradySession s{};
 p=packet("{\"PropertyGetResponses\":[{\"ID\":\"000C\",\"Value\":\"125\",\"Status\":\"Successful\"}]}");
 assert(bradyReceive(s,p.data(),19)&&s.status.valid==0);
 assert(bradyReceive(s,p.data()+19,p.size()-19)&&s.status.width==125);
 auto q=p;q.insert(q.end(),p.begin(),p.end());assert(bradyReceive(s,q.data(),q.size()));
 for(auto bad:{"-1","12junk","999999999999999999","0","1.5"," 125"}){
 property(s,"000C",bad);assert(!bradyReady(s.status));assert(!(s.status.valid&1));
 }
 property(s,"000C","75"); property(s,"000D","0"); property(s,"000E","0"); property(s,"000F","0");
 for(auto id:{"0005","0006","0009","000A","0021","0025","0027"})property(s,id,"False");
 assert(!bradyReady(s.status));
 property(s,"0013","False");property(s,"002A","72");
 property(s,"002A","","Failed");assert(!bradyReady(s.status));
 property(s,"002A","72");
 assert(bradyReady(s.status) && !s.status.die_cut && strcmp(s.status.cartridge,"72")==0);
 property(s,"0013","True");assert(s.status.die_cut && !bradyReady(s.status));
 property(s,"0013","unknown");assert(!bradyReady(s.status));
 property(s,"0013","False");
 property(s,"000C","95");assert(!bradyReady(s.status));property(s,"000C","75");
 property(s,"000D","20");assert(!bradyReady(s.status));property(s,"000D","0");
 property(s,"0005","False","Failed");assert(!bradyReady(s.status));
 property(s,"0005","False");assert(bradyReady(s.status));
 property(s,"0025","True");assert(!bradyReady(s.status));property(s,"0025","False");
 strcpy(s.job_name,"new-job");
 property(s,"0029","old-job: Successful");assert(s.status.job==BRADY_JOB_PENDING);
 property(s,"0029","old-job: Failed");assert(s.status.job==BRADY_JOB_PENDING);
 property(s,"0029","new-job:Successful");assert(s.status.job==BRADY_JOB_SUCCESS);
 s.status.job=BRADY_JOB_PENDING;
 for(auto bad:{"new-job-extra:Successful","new-job:  Successful","new-job:Successful junk","new:Successful","new-job"}){
 property(s,"0029",bad);assert(s.status.job==BRADY_JOB_PENDING);
 }
 property(s,"0029","new-job: Successful");assert(s.status.job==BRADY_JOB_SUCCESS);
 property(s,"0029","new-job:Failed");assert(s.status.job==BRADY_JOB_FAILED);
 property(s,"0029","new-job: Failed");assert(s.status.job==BRADY_JOB_FAILED);
 for(auto entry:{
 "{\"ID\":\"000C\",\"Value\":\"125\\u0000junk\",\"Status\":\"Successful\"}",
 "{\"ID\":\"0025\",\"Value\":\"False\\u0000True\",\"Status\":\"Successful\"}",
 "{\"ID\":\"0029\",\"Value\":\"new-job: Successful\\u0000junk\",\"Status\":\"Successful\"}"}){
 BradySession bad{};auto text=std::string("{\"PropertyGetResponses\":[")+entry+"]}";
 auto invalid=packet(text.c_str());assert(!bradyReceive(bad,invalid.data(),invalid.size()));
 }
 BradySession malformed{};p=packet("{}");p[16]=0xff;p[17]=0xff;
 assert(!bradyReceive(malformed,p.data(),p.size())&&malformed.status.valid==0);
 malformed={};p=packet("{}");p[0]=0;assert(!bradyReceive(malformed,p.data(),p.size()));
 uint8_t pixels[]={0x80,0x80,0,0};LabelRaster image{9,2,2,pixels,4,9,false};
 BradyStatus geometry=s.status;geometry.width=9;geometry.height=2;geometry.x=0;geometry.y=0;geometry.die_cut=true;
 std::vector<uint8_t> vgl(BRADY_MAX_JOB_BYTES);
 const char* wire="0123456789abcdef0123456789abcdef";
 n=bradyVgl(image,geometry,wire,vgl.data(),vgl.size());assert(n);
 const uint8_t expected[]={2,'K',0,10,
 '0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f',
 '0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f',13,
 2,'K',0,9,'M','2','1','-','7','5','0',13,
 2,'p','+','0','0',2,'o','+','0','0',2,'O','+','0','0',2,'b','+','0','0',
 2,'M',1,2,'K',0,12,'0','0','0','9','0','0','0','2',2,'W',0,2,'A',2,'Q',2,'a',
 2,'I','B','U','l','b','l','0',13,'X',0,0,'Y',0,0,
 0x81,3,0x80,6,0x80,0x81,1,8,'Y',2,0,255,255,13,2,'a',2,'G',2,'A',2,'K',0,11};
 assert(n==sizeof(expected) && memcmp(vgl.data(),expected,n)==0);
 assert(!bradyVgl(image,geometry,wire,vgl.data(),n-1));
 assert(bradyVgl(image,geometry,wire,vgl.data(),n)==n);
 assert(!bradyVgl(image,geometry,"bad\rname",vgl.data(),vgl.size()));
 assert(!bradyVgl(image,geometry,wire,vgl.data(),10));
 pixels[1]=0x81;assert(!bradyVgl(image,geometry,wire,vgl.data(),vgl.size()));pixels[1]=0x80;
 image.width=0;assert(!bradyVgl(image,geometry,wire,vgl.data(),vgl.size()));image.width=9;
 image.length=BRADY_MAX_JOB_BYTES+1;assert(!bradyVgl(image,geometry,wire,vgl.data(),vgl.size()));image.length=4;
 uint8_t wide_pixels[19*56]{};LabelRaster wide{152,56,19,wide_pixels,sizeof(wide_pixels),152,false};
 BradyStatus converted{};converted.width=152;strcpy(converted.cartridge,"72");
 n=bradyVgl(wide,converted,wire,vgl.data(),vgl.size());assert(n);
 const uint8_t dims[]={2,'K',0,12,'0','1','5','2','0','0','5','6'};
 assert(memcmp(vgl.data()+72,dims,sizeof(dims))==0);
 const uint8_t blank_row[]={0x81,2,127,23};
 assert(memcmp(vgl.data()+108,blank_row,sizeof(blank_row))==0);
 BradyStatus other=converted;strcpy(other.cartridge,"different-chip");
 size_t other_n=bradyVgl(wide,other,wire,vgl.data(),vgl.size());assert(other_n);
 const uint8_t no_part[]={13,2,'p','+','0','0'};
 assert(memcmp(vgl.data()+37,no_part,sizeof(no_part))==0);
 const uint8_t known_part[]={2,'K',0,9,'M','2','1','-','7','5','0'};
 assert(std::search(vgl.begin(),vgl.begin()+other_n,std::begin(known_part),std::end(known_part))==vgl.begin()+other_n);
 memset(wide_pixels,0xff,sizeof(wide_pixels));
 n=bradyVgl(wide,converted,wire,vgl.data(),vgl.size());assert(n);
 const uint8_t black_row[]={0x81,2,255,151};
 assert(memcmp(vgl.data()+108,black_row,sizeof(black_row))==0);
 std::vector<uint8_t> noisy(19*300,0xaa);LabelRaster large{152,300,19,noisy.data(),noisy.size(),152,false};
 assert(!bradyVgl(large,converted,wire,vgl.data(),100));
 assert(!bradyVgl(large,converted,wire,vgl.data(),vgl.size()));
 converted.x=2;converted.y=3;
 assert(bradyVgl(wide,converted,wire,vgl.data(),vgl.size()));
 assert(vgl[103]==2 && vgl[104]==0 && vgl[106]==3 && vgl[107]==0);
 const uint8_t offset_page[]={2,'K',0,12,'0','1','5','4','0','0','5','9'};
 assert(memcmp(vgl.data()+72,offset_page,sizeof(offset_page))==0);
 assert(vgl[n-16]=='Y' && vgl[n-15]==59 && vgl[n-14]==0);
 converted.x=41;assert(!bradyVgl(wide,converted,wire,vgl.data(),vgl.size()));
 converted.x=0;converted.y=1;assert(bradyVgl(wide,converted,wire,vgl.data(),vgl.size()));
 converted.y=0;converted.die_cut=true;converted.height=56;
 assert(bradyVgl(wide,converted,wire,vgl.data(),vgl.size()));
 wide.height=55;assert(!bradyVgl(wide,converted,wire,vgl.data(),vgl.size()));
 wide.height=56;converted.height=0;converted.die_cut=false;
 geometry=converted;BradyStatus rawPrint{};rawPrint.width=75;rawPrint.valid=REQUIRED;
 unsigned before=sends;assert(bradyPrint(s,wide,"offline")==BRADY_TRANSPORT&&sends==before);
 connected=true;s.open=true;s.status={};assert(bradyPrint(s,image,"unsafe")==BRADY_INVALID_STATUS&&sends==before);
 bradyClose(s);assert(!connected&&!s.open);
 connected=true;s.open=true;s.status=rawPrint;
 std::string harmless="{\"PropertyGetResponses\":[]}";harmless.resize(236,' ');
 auto queued=packet(harmless.c_str());incoming=queued;
 auto error=packet("{\"PropertyGetResponses\":[{\"ID\":\"0025\",\"Value\":\"True\",\"Status\":\"Successful\"}]}");
 incoming.insert(incoming.end(),error.begin(),error.end());before=sends;
 assert(bradyPrint(s,image,"unsafe-queue")==BRADY_INVALID_STATUS&&sends==before);
 s.status=rawPrint;incoming=queued;incoming.insert(incoming.end(),error.begin(),error.end());
 assert(bradyCut(s)==BRADY_INVALID_STATUS&&sends==before);
 s.status=rawPrint;
 incoming=packet("{\"PropertyGetResponses\":[{\"ID\":\"000C\",\"Value\":\"76\",\"Status\":\"Successful\"}]}");
 assert(bradyPrint(s,wide,"changed-media",&geometry)==BRADY_INVALID_STATUS && sends==before);
 s.status=rawPrint;terminal=1;active_session=&s;
 assert(bradyPrint(s,wide,"fresh")==BRADY_OK);
 s.status=rawPrint;before=sends;
 incoming=packet("{\"PropertyGetResponses\":[{\"ID\":\"002A\",\"Value\":\"OTHER\",\"Status\":\"Successful\"}]}");
 assert(bradyPrint(s,wide,"cartridge-change")==BRADY_INVALID_STATUS && sends==before);
 s.status=rawPrint;
 const std::string first_name=s.job_name;
 assert(first_name.size()==32 && first_name.find_first_not_of("0123456789abcdef")==std::string::npos);
 s.status=rawPrint;
 assert(bradyPrint(s,wide,"mapped",&geometry)==BRADY_OK && s.status.width==75);
 s.status=rawPrint;
 assert(bradyPrint(s,wide,"other")==BRADY_OK);
 assert(bradyPrint(s,wide,"fresh")==BRADY_OK);
 assert(first_name!=s.job_name);
 bradyClose(s);s={};s.open=true;connected=true;s.status=rawPrint;
 assert(bradyPrint(s,wide,"fresh")==BRADY_OK && first_name!=s.job_name);
 terminal=3;assert(bradyPrint(s,wide,"device-error")==BRADY_DEVICE_ERROR);s.status=rawPrint;
 terminal=2;assert(bradyPrint(s,wide,"newer")==BRADY_UNCONFIRMED);
 fail_send=true;before=sends;assert(bradyPrint(s,wide,"ambiguous")==BRADY_UNCONFIRMED&&sends==before+1);
 bradyClose(s);fail_send=false;
 assert(bradyOpen("address",{"00112233-4455-6677-8899-aabbccddeeff",false},s)==BRADY_INVALID_STATUS);
 assert(s.open);bradyClose(s);
 fail_send=true;
 assert(bradyOpen("address",{"00112233-4455-6677-8899-aabbccddeeff",false},s)==BRADY_OWNERSHIP);
 assert(!connected&&!s.open);
 fail_send=false;const unsigned claims=ownership_sends;
 static unsigned ticks=0;
 assert(bradyOpen("address",{nullptr,false},s,BRADY_M511,[](){++ticks;})==BRADY_INVALID_STATUS);
 assert(ticks>2); // Progress must advance inside the session, not just before/after it.
 assert(s.open && s.status.model==BRADY_M511 && ownership_sends==claims && opened_write==BRADY_REQUEST);
 s.status.width=1500;s.status.x=206;s.status.valid=0x0fff;
 assert(!bradyReady(s.status));
 property(s,"002A","Invalid Value","Property Not Found");
 property(s,"004D","5153508");property(s,"0066","False");
 assert(bradyReady(s.status));
 bradyClose(s);
 before=sends;assert(bradyOpen("address",{nullptr,false},s,BRADY_UNKNOWN)==BRADY_INVALID_STATUS);
 assert(!s.open && !connected && sends==before);
 BradyStatus m511{};m511.model=BRADY_M511;m511.width=450;strcpy(m511.cartridge,"72");
 strcpy(m511.y_number,"5153508");
 std::vector<uint8_t> mp(57,0);LabelRaster mr{450,1,57,mp.data(),mp.size(),450,false};
 for(unsigned kind=0;kind<3;++kind){
  std::fill(mp.begin(),mp.end(),kind==0?0:kind==1?255:170);mp.back()&=0xc0;
  n=bradyVgl(mr,m511,wire,vgl.data(),vgl.size());assert(n);
  assert(std::search(vgl.begin(),vgl.begin()+n,std::begin(known_part),std::end(known_part))==vgl.begin()+n);
  const uint8_t m511_settings[]={13,2,'K',0,9,'M','5','C','-','1','5','0','0','-','5',13,
   2,'D','+','0','0','0','1',2,'C','+','0','0','0','1',2,'c',0,
   2,'p','+','0','0',2,'o','+','0','0',2,'O','+','0','0',2,'b','+','0','0',2,'M',0,
   2,'K',0,12,'0','4','5','0','0','0','0','1',2,'A',2,'Q',2,'a',2,'I','B','U','l','b','l','0',13,'X',0,0,'Y',0,0};
  assert(memcmp(vgl.data()+36,m511_settings,sizeof(m511_settings))==0);
  const uint8_t m511_end[]={255,255,13,2,'a',2,'G',2,'A',2,'K',0,11};
  assert(memcmp(vgl.data()+n-sizeof(m511_end),m511_end,sizeof(m511_end))==0);
  size_t pos=125; // M511 captured command structure, generated raster.
  if(kind==2){assert(vgl[pos]==0x80 && vgl[pos+1]==57);assert(memcmp(vgl.data()+pos+2,mp.data(),57)==0);}
  else {assert(vgl[pos]==0x81 && vgl[pos+1]==4);assert(vgl[pos+2]==(kind?255:127));assert(vgl[pos+5]==(kind?193:65));}
  assert(!bradyVgl(mr,m511,wire,vgl.data(),n-1));
 }
 strcpy(m511.y_number,"unknown");
 assert(!bradyVgl(mr,m511,wire,vgl.data(),vgl.size()));
 m511.y_number[0]=0;
 assert(!bradyVgl(mr,m511,wire,vgl.data(),vgl.size()));
 strcpy(m511.y_number,"5153508");
 for(unsigned width:{255u,256u}){
  mp.assign((width+7)/8,0xaa);if(width%8)mp.back()&=0xfe;
  mr={uint16_t(width),1,uint16_t(mp.size()),mp.data(),mp.size(),uint16_t(width),false};m511.width=width;
  n=bradyVgl(mr,m511,wire,vgl.data(),vgl.size());assert(n);
  assert(vgl[125]==(width==255?0x81:0x80) && vgl[126]==(width==255?255:32));
 }
 mp.assign(57,0xaa);mp.back()&=0xc0;mr={450,1,57,mp.data(),mp.size(),450,false};m511.width=450;
 mp.back()|=1;assert(!bradyVgl(mr,m511,wire,vgl.data(),vgl.size()));mp.back()&=0xc0;
 connected=true;s.open=true;s.status=m511;s.status.width=1500;s.status.valid=0x7fff;s.refreshing=false;s.refresh_needed=false;
 terminal=1;assert(bradyPrint(s,mr,"m511")==BRADY_OK);
 before=sends;
 incoming=packet("{\"PropertyGetResponses\":[{\"ID\":\"004D\",\"Value\":\"123456\",\"Status\":\"Successful\"}]}");
 assert(bradyPrint(s,mr,"identity-before-send")==BRADY_INVALID_STATUS && sends==before);
 s.refresh_needed=false;strcpy(s.status.y_number,"5153508");
 change_early=true;const unsigned sent_before=print_sends;
 std::vector<uint8_t> many(57*10,0xaa);for(unsigned i=56;i<many.size();i+=57)many[i]&=0xc0;
 LabelRaster multi{450,10,57,many.data(),many.size(),450,false};
 assert(bradyPrint(s,multi,"early-change")==BRADY_UNCONFIRMED && print_sends==sent_before+1);
 change_early=false;s.refresh_needed=false;strcpy(s.status.y_number,"5153508");
 change_during_print=true;assert(bradyPrint(s,mr,"media-during-print")==BRADY_UNCONFIRMED);
 change_during_print=false;s.status.width=1500;s.refresh_needed=false;
 terminal=2;assert(bradyPrint(s,mr,"stale")==BRADY_UNCONFIRMED);
 fail_send=true;before=sends;assert(bradyPrint(s,mr,"no-replay")==BRADY_UNCONFIRMED && sends==before+1);
 fail_send=false;before=sends;
 incoming=packet("{\"PropertyGetResponses\":[{\"ID\":\"000C\",\"Value\":\"149\",\"Status\":\"Successful\"}]}");
 assert(bradyPrint(s,mr,"changed")==BRADY_INVALID_STATUS && sends==before);
 bradyClose(s);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    (tmp / "Arduino.h").write_text('#pragma once\n#include <cstdint>\ninline uint32_t ticks=0;\ninline uint32_t millis(){return ticks++;}\ninline void delay(uint32_t n){ticks+=n;}\n')
    (tmp / "esp_random.h").write_text('#pragma once\n#include <cstdint>\ninline uint32_t esp_random(){return 0x12345678;}\n')
    (tmp / "hardware").mkdir()
    (tmp / "hardware/sd_logger.h").write_text('#pragma once\ninline void logSD(const char*){}\ntemplate<class... T> void logSDf(const char*,T...){}\n')
    (tmp / "test.cpp").write_text(source)
    json_dir = root / ".pio/libdeps/wt32-sc01-plus/ArduinoJson/src"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(tmp),
                    "-I", str(root / "src"), "-I", str(json_dir), str(tmp / "test.cpp"),
                    "-o", str(tmp / "test")], check=True)
    subprocess.run([str(tmp / "test")], check=True)
print("Brady protocol tests passed")
