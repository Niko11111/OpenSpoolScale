"""M511 paper-tested dropdown uses experimental, preserving other model warnings."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
text = (root / 'src/web/web_printer_select.cpp').read_text()
start = text.index('void webPrinterModelOptions(')
end = text.index('\n}', start) + 2
source = r'''
#include <string>
#include <cassert>
#define F(s) s
struct String : std::string {
  using std::string::string;
  explicit String(int n) : std::string(std::to_string(n)) {}
};
enum LabelPrinterModel { LP_MODEL_M220=1, LP_MODEL_M110=2, LP_MODEL_BRADY_M511=13 };
struct LabelPrinterConfig { LabelPrinterModel model; };
struct LabelPrinterProfile { const char* brand; const char* name; bool experimental; };
const LabelPrinterModel LABEL_PRINTER_MODELS[]={LP_MODEL_M220,LP_MODEL_M110,LP_MODEL_BRADY_M511};
const int LABEL_PRINTER_MODEL_COUNT=3;
const LabelPrinterProfile& labelPrinterProfile(LabelPrinterModel m) {
  static const LabelPrinterProfile tested={"PHOMEMO","M220",false};
  static const LabelPrinterProfile untested={"PHOMEMO","M110",true};
  static const LabelPrinterProfile brady={"BRADY","M511",true};
  return m==LP_MODEL_BRADY_M511?brady:m==LP_MODEL_M110?untested:tested;
}
enum { STR_PRN_EXPERIMENTAL, STR_PRN_TAG_EXPERIMENTAL };
const char* T(int id) { return id==STR_PRN_EXPERIMENTAL?"(experimental, untested)":"experimental"; }
'''
source += text[start:end]
screen = (root / 'src/ui/printer_screen.cpp').read_text()
a = screen.index('    if (p.experimental) snprintf(buf_s')
b = screen.index('\n    lv_obj_t *btn', a)
source += '\n#include <cstdio>\nstd::string modelRow(LabelPrinterModel model) {\n'
source += 'LabelPrinterConfig c{model}; const auto& p=labelPrinterProfile(model); char buf_s[64];\n'
source += screen[a:b] + '\nreturn buf_s;\n}\n'
source += r'''
int main() {
  assert(modelRow(LP_MODEL_BRADY_M511)=="BRADY M511  experimental");
  assert(modelRow(LP_MODEL_M110)=="PHOMEMO M110  (experimental, untested)");
  assert(modelRow(LP_MODEL_M220)=="PHOMEMO M220");
  String out;
  webPrinterModelOptions(out,{LP_MODEL_BRADY_M511});
  assert(out.find("<option value='13' selected>BRADY M511 experimental</option>")!=out.npos);
  assert(out.find("<option value='2'>PHOMEMO M110 (experimental, untested)</option>")!=out.npos);
  assert(out.find("<option value='1'>PHOMEMO M220</option>")!=out.npos);
}
'''
with tempfile.TemporaryDirectory(prefix='model-options-') as directory:
    tmp = Path(directory)
    (tmp / 'test.cpp').write_text(source)
    subprocess.run(['c++', '-std=c++17', str(tmp / 'test.cpp'), '-o', str(tmp / 'test')], check=True)
    subprocess.run([str(tmp / 'test')], check=True)
print('Printer model dropdown tests passed')
