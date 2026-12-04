"""M511 geometry does not change persisted models or other printers' stock."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = r'''
#include <cstring>
#include "services/brady.h"
#include "services/label_printer.cpp"
#include "services/label_media.cpp"
BleWriteResult tsplPrint(const char*,const LabelRaster&,uint16_t,uint16_t,BleProgressFn){return BLE_WRITE_FAILED;}
#include <map>
static std::map<std::string,int> ints;
static std::map<std::string,std::string> strings;
static bool save_ok=true;
String prefsGetString(const char* k,const char* d){return strings.count(k)?strings[k]:d;}
int prefsGetInt(const char* k,int d){return ints.count(k)?ints[k]:d;}
bool prefsPutInt(const char* k,int v){if(save_ok)ints[k]=v;return save_ok;}
bool prefsPutString(const char* k,const char* v){if(save_ok)strings[k]=v;return save_ok;}
bool prefsGetBool(const char*,bool d){return d;}
#include <cassert>
static int opened=0, printed=0, closed=0;
static bool enabled=true;
static BradyResult outcome=BRADY_OK, close_result=BRADY_OK;
static const char* part="M5C-1500-5";
bool bleEnabled(){return enabled;}
bool bleStackAvailable(){return true;}
bool bleStackStuck(){return false;}
BradyResult bradyOpen(const char*,const BradyOwnership&,BradySession& s,BradyModel model,BleProgressFn){
 ++opened;assert(model==BRADY_M511);s.open=true;s.status.model=model;
 s.status.width=1500;s.status.x=206;s.status.valid=0x7fff;return BRADY_OK;
}
const char* bradyPartName(const BradyStatus&){return part;}
BradyResult bradyPrint(BradySession& s,const LabelRaster& image,const char*,const BradyStatus*){
 ++printed;assert(s.status.model==BRADY_M511 && image.width==450 && image.height==340);return outcome;
}
BradyResult bradyClose(BradySession& s){++closed;s.open=false;return close_result;}
NiimbotResult niimbotPrint(const char*,const LabelRaster&,NiimbotClass,BleProgressFn,NiimbotJobInfo*){return NB_PRN_BUSY;}
BleWriteResult phomemoMSeriesPrint(PhomemoModel,const char*,const LabelRaster&,BleProgressFn){return BLE_WRITE_FAILED;}
int main() {
  const auto model = static_cast<LabelPrinterModel>(13);
  const auto& p = labelPrinterProfile(model);
  assert(p.model == model && p.dpi == 300 && !p.direct_thermal && p.experimental);
  assert(p.protocol == static_cast<LabelPrinterProtocol>(4));
  assert(labelPrinterTakesMedia(model,38,30));
  assert(!labelPrinterTakesMedia(model,40,30));
  assert(!labelPrinterTakesMedia(model,38,50));
  assert(labelPrinterRasterWidth(model,38) == 450);
  assert(labelPrinterContentWidth(model,38) == 450);
  assert(labelPrinterRasterHeight(model,30) == 340);
  assert(labelPrinterRasterHeight(LP_MODEL_M220,30) == 240);
  assert(bradyContinuousRows(1500)==432);
  assert(bradyContinuousRows(500)==144);
  assert(bradyContinuousRows(250)==72);
  for (int i=1;i<=9;++i) {
    auto old = static_cast<LabelPrinterModel>(i);
    assert(labelPrinterProfile(old).model == old);
    assert(labelPrinterTakesMedia(old,38,30) == (old != LP_MODEL_NIIMBOT_M2));
  }
  assert(labelPrinterRasterWidth(LP_MODEL_M220,40)==576);
  assert(labelPrinterTakesMedia(LP_MODEL_M220,40,30));
  assert(labelPrinterTakesMedia(LP_MODEL_NIIMBOT_M2,50,30));
  LabelPrinterConfig c{}; c.model=LP_MODEL_M220; c.media_width_mm=50; c.media_length_mm=30;
  labelPrinterNextMedia(c);
  assert(c.media_width_mm==60 && c.media_length_mm==30);
  c.model=model; labelPrinterNextMedia(c);
  assert(c.media_width_mm==38 && c.media_length_mm==30);
  uint8_t pixels[57*340]{};
  LabelRaster image{450,340,57,pixels,sizeof(pixels),450};
  assert(labelPrinterRasterFits(model,image,38,30));
  strcpy(c.address,"00:11:22:33:44:55");
  assert(labelPrinterPrint(c,image,nullptr)==LP_OK);
  assert(opened==1 && printed==1 && closed==1);
  part=nullptr;
  assert(labelPrinterPrint(c,image,nullptr)==LP_MEDIA_MISMATCH);
  assert(printed==1 && closed==2);
  assert(labelPrintResultString(bradyResult(BRADY_TRANSPORT, false)) == STR_PRN_ERR_BRADY_CONNECT);
  assert(labelPrintResultString(LP_BLE_CONNECT) == STR_PRN_ERR_CONNECT);
  part="M5C-1500-5";outcome=BRADY_UNCONFIRMED;
  assert(labelPrinterPrint(c,image,nullptr)==LP_SENT_UNCONFIRMED);
  assert(printed==2 && closed==3);
  assert(labelPrinterObservedStatus(c).result==LP_SENT_UNCONFIRMED);
  labelPrinterRefreshStatus(c);
  auto observed=labelPrinterObservedStatus(c);
  assert(observed.result==LP_OK && strcmp(observed.part,"M5C-1500-5")==0);
  LabelPrinterConfig other=c;strcpy(other.address,"00:11:22:33:44:66");
  assert(labelPrinterObservedStatus(other).result==LP_NO_PRINTER);
  assert(labelPrinterObservedStatus(c).result==LP_NO_PRINTER);
  labelPrinterRefreshStatus(c);
  enabled=false;
  assert(labelPrinterObservedStatus(c).result==LP_BLE_OFF);
  assert(labelPrinterPrint(c,image,nullptr)==LP_BLE_OFF && opened==5);
  enabled=true;
  assert(labelPrinterObservedStatus(c).result==LP_NO_PRINTER);
  enabled=true;outcome=BRADY_OK;close_result=BRADY_TRANSPORT;
  assert(labelPrinterPrint(c,image,nullptr)==LP_BLE_STUCK);
  assert(labelPrinterObservedStatus(c).result==LP_BLE_STUCK);
  assert(!labelPrinterObservedStatus(c).part[0]);
  labelPrinterRefreshStatus(c);
  assert(labelPrinterObservedStatus(c).result==LP_BLE_STUCK);
  close_result=BRADY_OK;
  uint8_t old_pixels[72*240]{};
  LabelRaster old_image{576,240,72,old_pixels,sizeof(old_pixels),320};
  c.model=LP_MODEL_M220;c.media_width_mm=40;c.media_length_mm=30;
  assert(labelPrinterPrint(c,old_image,nullptr)==LP_BLE_WRITE);
  uint8_t nb_pixels[71*354]{};
  old_image={568,354,71,nb_pixels,sizeof(nb_pixels),568};
  c.model=LP_MODEL_NIIMBOT_M2;c.media_width_mm=50;
  assert(labelPrinterPrint(c,old_image,nullptr)==LP_PRN_BUSY);
  image.height=354;
  assert(!labelPrinterRasterFits(model,image,38,30));
  static_assert(LP_MODEL_NIIMBOT_D110==10 && LP_MODEL_PM241==11 && LP_MODEL_NIIMBOT_B1PRO==12);
  static_assert(LP_PROTO_TSPL==3 && LP_PROTO_BRADY==4);
  assert(labelPrinterIsTape(LP_MODEL_NIIMBOT_D110) && !labelPrinterIsTape(model));
  assert(!labelMediaChecked(38,30)); // retain measured capacity
  for(int id=1;id<=13;++id){
    ints[LP_KEY_MODEL]=id;s_loaded=false;
    assert(labelPrinterLoadConfig().model==id);
  }
  ints[LP_KEY_MODEL]=LP_MODEL_M220;ints[LP_KEY_W]=40;ints[LP_KEY_H]=30;s_loaded=false;
  c=labelPrinterLoadConfig();c.media_width_mm=38;c.media_length_mm=30;
  strcpy(c.address,"00:11:22:33:44:55");
  assert(labelPrinterSaveConfig(c));
  assert(ints[LP_KEY_CUSTOM_W]==38 && ints[LP_KEY_CUSTOM_L]==30);
  c.media_width_mm=60;c.media_length_mm=40;assert(labelPrinterSaveConfig(c));
  c=labelPrinterLoadConfig();c.model=model;assert(labelPrinterSaveConfig(c));
  c=labelPrinterLoadConfig();assert(c.media_width_mm==38 && c.media_length_mm==30);
  labelPrinterRefreshStatus(c);assert(labelPrinterObservedStatus(c).result==LP_OK);
  save_ok=false;other=c;other.model=LP_MODEL_M220;
  assert(!labelPrinterSaveConfig(other));assert(labelPrinterObservedStatus(c).result==LP_OK);
  save_ok=true;assert(labelPrinterSaveConfig(other));
  c=labelPrinterLoadConfig();assert(c.media_width_mm==60 && c.media_length_mm==40);
  assert(labelPrinterObservedStatus(c).result==LP_NO_PRINTER);
  c.model=model;assert(labelPrinterSaveConfig(c));c=labelPrinterLoadConfig();
  labelPrinterRefreshStatus(c);assert(labelPrinterForget());
  assert(labelPrinterObservedStatus(labelPrinterLoadConfig()).result==LP_NO_PRINTER);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    (tmp / 'Arduino.h').write_text('#pragma once\n#include <string>\nusing String = std::string;\n')
    (tmp / 'hardware').mkdir()
    (tmp / 'hardware/sd_logger.h').write_text('#pragma once\ninline void logSDf(const char*,...) {}\n')
    (tmp / 'test.cpp').write_text(source)
    subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-Wno-missing-field-initializers','-ffunction-sections','-fdata-sections',
                    '-I',str(tmp),'-I',str(root/'src'),str(tmp/'test.cpp'),'-Wl,--gc-sections',
                    '-o',str(tmp/'test')],check=True)
    subprocess.run([str(tmp/'test')],check=True)
print('Brady profile tests passed')
