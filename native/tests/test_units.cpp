// SPDX-License-Identifier: GPL-3.0-or-later
#include "app.hpp"
#include "units_beta11.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <tuple>

using namespace physik;
namespace {
unsigned checks=0;
void need(bool yes,const std::string& message){++checks;if(!yes){std::cerr<<"FAIL UNITS: "<<message<<'\n';std::exit(1);}}
bool close(double a,double b){return a==b||(b!=0&&std::abs(a/b-1)<3e-14);}
void choose(App& app,const std::string& label){
  const auto labels=app.labels();const auto found=std::find(labels.begin(),labels.end(),label);
  need(found!=labels.end(),"item "+label);const int index=found-labels.begin();
  for(size_t n=0;app.selected!=index&&n<=labels.size();++n)app.key(app.selected<index?Down:Up);
  need(app.selected==index,"bounded list navigation");app.key(Enter);
}
void type(App& app,const std::string& text){for(char c:text)app.key(c);}
void type(App& app,double x){char b[64];std::snprintf(b,sizeof(b),"%.17g",x);type(app,std::string(b));}
void unit(App& app,const std::string& name){app.key('U');need(app.page==App::UnitSelect,"unit chooser opens");choose(app,name);need(app.page==App::Form,"selection returns to input");}
std::vector<uint16_t> render(App& app){std::vector<uint16_t> pixels(320*528);Canvas c(pixels.data());app.draw(c);return pixels;}
void snapshot(App& app,const char* name){
  const auto pixels=render(app);std::filesystem::create_directories("build/preview");
  std::ofstream out(std::string("build/preview/units_")+name+".ppm",std::ios::binary);out<<"P6\n320 528\n255\n";
  for(auto p:pixels){out.put(((p>>11)&31)*255/31);out.put(((p>>5)&63)*255/63);out.put((p&31)*255/31);}need(out.good(),"preview saved");
}
bool status(App& app,const std::string& text){
  auto actual=render(app);std::vector<uint16_t> expected(320*528,0xf7be);Canvas c(expected.data());
  const auto lines=c.wrap(text,304,true);for(size_t i=0;i<std::min<size_t>(2,lines.size());++i)c.text(8,218+i*16,lines[i],0,true);
  return std::equal(actual.begin()+218*320,actual.begin()+250*320,expected.begin()+218*320);
}
std::vector<Calculation> legacy;
void open(App& app,const std::string& id){
  for(unsigned n=0;app.page!=App::Home&&n<16;++n)app.key(Back);
  need(app.page==App::Home&&app.running,"return home");choose(app,"Physik-Rechner");
  const auto found=std::find_if(legacy.begin(),legacy.end(),[&](const auto& c){return c.id==id;});
  if(found!=legacy.end()){
    const size_t index=found-legacy.begin();std::vector<Value> categories;need(app.store.rows(calcCategories,0,calcCategories.count,categories),"legacy categories");
    for(const auto& row:categories){const auto& v=row.items;if(index>=static_cast<size_t>(v[1].number)&&index<static_cast<size_t>(v[1].number+v[2].number)){choose(app,v[0].text);choose(app,found->title);return;}}
  }
  for(const auto& c:kinematicsCatalog())if(c.id==id){choose(app,"Kinematik: beschleunigt");choose(app,c.title);return;}
  for(const auto& cat:nativeCategories())for(const auto& w:nativeCatalog(cat.id))if(w.calculation.id==id){choose(app,cat.title);choose(app,w.calculation.title);return;}
  need(false,"calculator "+id);
}
}
int main(){
  nativeDataDirectory("build/package/");Store store("build/package/");std::vector<Value> rows;std::string error;
  need(store.rows(calculations,0,calculations.count,rows),"legacy calculator records");
  for(const auto& row:rows){Calculation c;need(calculationRecord(row,c,error),error);legacy.push_back(std::move(c));}
  std::set<std::string> ids,baseUnits;unsigned fields=0;
  auto inspect=[&](const Parameter& p){
    ++fields;baseUnits.insert(p.unit);const auto options=unitOptions(p.unit);need(!options.empty(),"options "+p.unit);
    need(std::any_of(options.begin(),options.end(),[&](const auto& u){return u.name==p.defaultUnit;}),"default "+p.unit+" / "+p.defaultUnit);
    std::set<std::string> names;for(const auto& u:options)need(names.insert(u.name).second&&std::isfinite(u.scale)&&u.scale>0,"unique positive options");
    for(const auto& old: {beta11_units::unitOptions(p.unit),beta11_units::nativeUnits(p),beta11_units::kinematicsUnits(p)})for(const auto& item:old){
      auto now=std::find_if(options.begin(),options.end(),[&](const auto& u){return u.name==item.name;});
      need(now!=options.end()&&close(now->scale,item.scale),"preserved old unit factor: "+p.unit+" / "+item.name);
    }
    const auto native=nativeUnits(p),kin=kinematicsUnits(p);
    need(native.size()==options.size()&&kin.size()==options.size(),"one common list for all calculator kinds");
    for(size_t i=0;i<options.size();++i)need(native[i].name==options[i].name&&native[i].scale==options[i].scale&&kin[i].name==options[i].name&&kin[i].scale==options[i].scale,"shared unit names and scales");
  };
  for(const auto& calc:legacy){need(ids.insert(calc.id).second,"unique legacy ID");for(const auto& p:calc.parameters)inspect(p);}
  for(const auto& calc:kinematicsCatalog()){need(ids.insert(calc.id).second,"unique kinematics ID");for(const auto& p:calc.parameters)inspect(p);}
  std::string areaId;size_t areaField=0;
  for(const auto& cat:nativeCategories())for(const auto& w:nativeCatalog(cat.id)){
    need(ids.insert(w.calculation.id).second,"unique native ID");for(const auto& p:w.calculation.parameters)inspect(p);
    if(w.maxCount){for(unsigned count:{w.minCount,w.maxCount}){std::vector<Parameter> p;std::vector<std::string> d;expandWorkflow(w,count,p,d);for(const auto& parameter:p)inspect(parameter);}}
    if(areaId.empty()&&!w.maxCount)for(size_t i=0;i<w.calculation.parameters.size();++i)if(w.calculation.parameters[i].unit=="m^2"){areaId=w.calculation.id;areaField=i;break;}
  }
  need(ids.size()==449,"all 449 workflows audited");
  for(const auto& x:std::vector<std::tuple<std::string,std::string,std::string,double>>{
      {"m","nm","500",5e-7},{"m","pm","1",1e-12},{"m","pm","54.8474",54.8474e-12},
      {"J","eV","2",3.204353268e-19},{"m^2","cm^2","1",1e-4},{"m^3","cm^3","1",1e-6},
      {"rad","deg","180",pi},{"m/s","km/h","36",10}}){
    const auto& [base,name,input,expected]=x;const auto options=unitOptions(base);auto it=std::find_if(options.begin(),options.end(),[&](const auto& u){return u.name==name;});
    double result=0;need(it!=options.end()&&parseNumber(input,it->scale,result,error)&&close(result,expected),"independent conversion "+name);
  }
  const auto angular=unitOptions("rad/s");need(std::none_of(angular.begin(),angular.end(),[](const auto& u){return u.name=="Hz";}),"Hz not silently equated with angular frequency");

  App app("build/package/");open(app,"Q_EL");type(app,"500");need(status(app,"SI: 5e-07 m"),"500 nm SI preview");snapshot(app,"nanometres");
  const auto original=render(app);app.touchDown(270,444);app.touchUp();need(app.page==App::UnitSelect,"touch opens unit list");snapshot(app,"picker");
  const auto choices=app.labels();need(std::find(choices.begin(),choices.end(),"pm")!=choices.end(),"picometres offered for wavelength");
  app.key(Back);need(render(app)==original&&app.page==App::Form,"cancel preserves number, unit and input position");
  app.key('U');const auto labels=app.labels();const auto pm=std::find(labels.begin(),labels.end(),"pm")-labels.begin();
  app.touchDown(40,58+pm*48+15);app.touchUp();need(app.page==App::Form&&status(app,"SI: 5e-10 m"),"touch chooses pm without changing 500");
  app.key(Enter);need(app.messageText().find("2479.68 eV")!=std::string::npos,"500 pm computes with exactly one conversion");
  app.key(Back);type(app,"1");need(status(app,"SI: 1e-12 m"),"1 pm preview");snapshot(app,"picometres");
  open(app,"Q_VK");type(app,"2");need(status(app,"SI: 3.20435e-19 J"),"2 eV SI preview");snapshot(app,"electronvolts");
  app.key(Enter);const auto electronResult=app.messageText();need(app.page==App::Message&&electronResult.find("v_max")!=std::string::npos,"eV input computes");
  app.key(Back);unit(app,"J");need(status(app,"SI: 2 J"),"unit switch reinterprets unchanged number");
  type(app,"3.204353268E-19");app.key(Enter);need(app.messageText()==electronResult,"equivalent J and eV give identical result");
  open(app,"Q_COMP");type(app,"180");need(status(app,"SI: 3.14159 rad"),"legacy degree mask previews radians");app.key(Enter);const auto compton=app.messageText();
  app.key(Back);unit(app,"rad");type(app,pi);app.key(Enter);need(app.messageText()==compton,"radian input preserves old degree-based formula semantics");
  open(app,areaId);for(size_t i=0;i<areaField;++i){app.key(127);type(app,"1");app.key(Enter);}app.key(127);type(app,"1");unit(app,"cm^2");
  need(status(app,"SI: 0.0001 m^2"),"area prefix squared");snapshot(app,"area");
  open(app,"T_FROM_F");type(app,"0");app.key(Enter);const auto invalid=app.messageText();need(app.page==App::Message,"invalid physical value rejected");app.key(Back);
  need(status(app,invalid),"error takes priority over SI preview");

  for(const auto& fitId:{"FIT_F2","FIT_FN","FIT_L2","FIT_LN"}){
    open(app,fitId);const std::string id=fitId;const bool wavelengths=id[4]=='L',many=id.back()=='N';const int count=many?3:2;
    if(many){app.key('U');need(app.page==App::Form,"count has no unit chooser");type(app,"3");app.key(Enter);}
    for(int i=0;i<count;++i){const double f=(600+i*50)*1e12,energy=planck*f-2*charge;
      if(wavelengths){unit(app,i%2?"m":"pm");type(app,(light/f)/(i%2?1:1e-12));app.key(Enter);unit(app,i%2?"eV":"J");type(app,energy/(i%2?charge:1));app.key(Enter);}
      else {unit(app,i%2?"Hz":"GHz");type(app,f/(i%2?1:1e9));app.key(Enter);unit(app,i%2?"kV":"mV");type(app,(energy/charge)/(i%2?1e3:1e-3));app.key(Enter);}
    }
    need(app.page==App::Message&&app.messageText().find("6.62607e-34")!=std::string::npos&&app.messageText().find("2 eV")!=std::string::npos,"mixed-unit Planck fit without double conversion: "+id);
  }
  std::filesystem::create_directories("build/units_bad");const auto target="build/units_bad/wissen.txt";
  std::filesystem::copy_file("build/package/wissen.txt",target,std::filesystem::copy_options::overwrite_existing);
  App broken("build/units_bad/");open(broken,"Q_EL");type(broken,"500");
  std::ifstream input(target,std::ios::binary);std::string data{std::istreambuf_iterator<char>(input),{}};input.close();
  const auto marker=data.find("PCUNITS12 ");need(marker!=std::string::npos,"unit package marker");
  unitOptions("J");auto damaged=data;damaged[marker]^=1;{std::ofstream out(target,std::ios::binary);out<<damaged;}
  broken.key('U');need(broken.page==App::Form&&!unitDataError().empty(),"bad unit package keeps editor and blocks selection");
  broken.key('=');need(broken.page==App::Form,"bad units cannot compute a wrong result");
  {std::ofstream out(target,std::ios::binary);out<<data;}broken.key('U');need(broken.page==App::UnitSelect,"restored package recovers");choose(broken,"nm");
  need(status(broken,"SI: 5e-07 m"),"recovery preserves selected nm and number");
  unitDataDirectory("build/units_missing/");need(unitOptions("J").empty()&&!unitDataError().empty(),"missing units reported without fallback scale");
  nativeDataDirectory("build/package/");
  std::cout<<"PASS UNITS: "<<checks<<" checks; 449 calculators, "<<fields<<" fields, "<<baseUnits.size()<<" input families; pm, SI previews, chooser, fits, cancellation and data errors\n";
}
