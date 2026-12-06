// SPDX-License-Identifier: GPL-3.0-or-later
#include "app.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

using namespace physik;
namespace {
unsigned checks=0;
void need(bool yes,const std::string& message){++checks;if(!yes){std::cerr<<"FAIL GENERAL: "<<message<<'\n';std::exit(1);}}
void choose(App& app,const std::string& fragment){
  auto labels=app.labels();auto it=std::find_if(labels.begin(),labels.end(),[&](const auto& s){return s.find(fragment)!=std::string::npos;});
  need(it!=labels.end(),"UI entry: "+fragment);const int index=it-labels.begin();
  for(size_t n=0;app.selected!=index&&n<=labels.size();++n)app.key(app.selected<index?Down:Up);
  need(app.selected==index,"bounded cursor navigation");app.key(Enter);
}
void snapshot(App& app,const char* id){
  std::vector<uint16_t> pixels(320*528);Canvas c(pixels.data());app.draw(c);
  std::filesystem::create_directories("build/preview");
  std::ofstream out(std::string("build/preview/general_")+id+".ppm",std::ios::binary);out<<"P6\n320 528\n255\n";
  for(auto p:pixels){out.put(((p>>11)&31)*255/31);out.put(((p>>5)&63)*255/63);out.put((p&31)*255/31);}
  need(out.good(),"snapshot saved");
}
}
int main(){
  Store store("build/package/");Assistant a;std::string error;need(a.open(store,error),error);
  std::vector<Value> quantities,groups;need(a.rows(store,1,0,0,quantities)&&a.rows(store,2,0,0,groups),"group and quantity records");
  auto q=[&](const char* id)->uint16_t{for(size_t i=0;i<quantities.size();++i)if(quantities[i].items[0].text==id)return i;need(false,std::string("quantity ")+id);return 0;};
  auto g=[&](const char* id)->uint16_t{for(size_t i=0;i<groups.size();++i)if(groups[i].items[0].text==id)return quantities.size()+i;need(false,std::string("group ")+id);return 0;};
  auto name=[&](const char* id){return quantities[q(id)].items[1].text;};
  auto solved=[](const auto& paths){return std::any_of(paths.begin(),paths.end(),[](const auto& p){return p.missing.empty();});};
  auto found=[&](const auto& paths,const char* id){return std::find_if(paths.begin(),paths.end(),[&](const auto& p){return p.goal==q(id);})!=paths.end();};
  need(groups.size()>50,"reviewed groups beyond frequency");
  need(a.group(q("photon.f"))==a.group(q("beat9.f1"))&&a.group(q("lc.f"))==a.group(q("photo.fg")),"frequency includes all physical roles");
  need(a.group(q("photon.f"))!=a.group(q("lc.df")),"frequency and bandwidth distinct");
  need(a.group(q("particle.q"))!=a.group(q("lc.quality")),"charge is not quality");
  need(a.group(q("dc.I"))!=a.group(q("polar.I")),"current is not optical intensity");
  need(a.group(q("gas9.T"))!=a.group(q("osc.T")),"temperature is not period");
  need(a.group(q("particle.m"))!=a.group(q("photon.meq")),"photon energy equivalent is not particle rest mass");
  a.toggle(q("photon.f"));a.toggle(g("frequency"));
  need(a.selected(g("frequency"))&&!a.given[q("photon.f")],"general selection clears concrete members");
  a.toggle(q("osc.f"));need(!a.selected(g("frequency"))&&a.given[q("osc.f")],"concrete selection clears general");
  a.toggle(q("photon.f"));need(a.given[q("osc.f")]&&a.given[q("photon.f")],"independent concrete values allowed");
  a.toggle(g("frequency"));auto paths=a.search(q("photon.E"));
  need(solved(paths)&&std::any_of(paths.begin(),paths.end(),[&](const auto& p){return p.missing.empty()&&p.bindings==std::vector<uint16_t>{q("photon.f")};}),"general frequency gives explicitly assigned photon energy");
  const auto beats=a.search(q("beat9.df"));
  need(std::none_of(beats.begin(),beats.end(),[](const auto& p){return p.missing.empty()&&!p.steps.empty();}),"one generic frequency cannot calculate the difference of two independent signals");
  for(const auto& p:beats)if(p.steps.empty())need(!p.bindings.empty(),"interpreting a given beat frequency remains explicitly unassigned, not calculated");
  auto targets=a.discover();need(found(targets,"photon.E")&&found(targets,"osc.T"),"shared discovery uses alternative interpretations");
  need(!found(targets,"beat9.df"),"discovery rejects conflicting bindings");
  for(const auto& p:targets){
    need(!p.steps.empty()&&p.missing.empty(),"no seed interpretation presented as new calculation");
    std::set<uint16_t> assigned,ready;for(auto input:p.bindings){need(assigned.insert(a.group(input)).second,"one binding per family");ready.insert(input);}
    for(size_t i=0;i<a.given.size();++i)if(a.given[i])ready.insert(i);
    for(auto rule:p.steps){for(auto input:a.inputs(rule))need(ready.count(input),"topological path proof");need(!ready.count(a.output(rule)),"no cyclic or already supplied output");ready.insert(a.output(rule));}
    need(ready.count(p.goal),"goal actually derived");
  }
  need(a.open(store,error),error);a.toggle(g("voltage"));a.toggle(g("current"));paths=a.search(q("dc.R"));
  auto resistance=std::find_if(paths.begin(),paths.end(),[](const auto& p){return p.missing.empty();});
  need(resistance!=paths.end()&&resistance->bindings.size()==2,"two different generic inputs can be combined");
  a.resolve(q("dc.U"));need(!a.selected(g("voltage"))&&a.given[q("dc.U")],"binding confirmation replaces general checkbox");
  a.resolve(q("dc.I"));paths=a.search(q("dc.R"));need(std::any_of(paths.begin(),paths.end(),[](const auto& p){return p.missing.empty()&&p.bindings.empty();}),"confirmed assignment returns ordinary typed path");
  need(a.open(store,error),error);a.toggle(q("photon.lambda"));a.toggle(q("particle.m"));
  need(!solved(a.search(q("particle.v"))),"typed photon wavelength never becomes matter wavelength");
  need(a.open(store,error),error);a.toggle(g("wavelength"));a.toggle(q("particle.m"));
  paths=a.search(q("particle.v"));need(solved(paths),"unassigned wavelength may be matter wavelength under visible assignment");
  for(const auto& p:paths)if(p.missing.empty())need(std::find(p.bindings.begin(),p.bindings.end(),q("particle.lambda"))!=p.bindings.end(),"matter result requires explicit matter-wave interpretation");

  App app("build/package/");choose(app,"Formelassistent");choose(app,"Zielgroesse suchen");
  choose(app,"f - Frequenz, alle Arten");choose(app,name("osc.T"));choose(app,"Weiter:");snapshot(app,"targets");
  const auto targetRows=app.labels();
  need(std::find(targetRows.begin(),targetRows.end(),"Direkt berechenbar | "+name("osc.f"))!=targetRows.end(),"general target lists concrete calculable frequency");
  need(std::any_of(targetRows.begin(),targetRows.end(),[&](const auto& s){return s=="Angaben fehlen | "+name("photon.f");}),"unreachable target variants clearly marked");
  choose(app,name("osc.f"));choose(app,"Direkt");choose(app,"1. f");choose(app,"Formelkarte");need(app.page==App::Article,"general target to existing card");
  app.key(Back);choose(app,"Rechner");need(app.page==App::Form,"general target to existing calculator");
  app.key(Back);app.key(Back);app.key(Back);app.key(Back);app.key(Back);
  need(app.labels()==targetRows,"return restores general target overview");
  app.key(Back);app.key(Back);app.key(Back);choose(app,"Was kann ich berechnen?");
  choose(app,"f - Frequenz, alle Arten");const auto givenCursor=app.selected;snapshot(app,"givens");
  app.touchDown(270,505);app.touchUp();snapshot(app,"discovery");
  const auto discovered=app.labels();need(std::find(discovered.begin(),discovered.end(),"Unter Voraussetzungen | "+name("photon.E"))!=discovered.end(),"generic given never silently shown as unconditionally direct");
  choose(app,name("photon.E"));choose(app,"Unter Voraussetzungen");choose(app,"Vollstaendigen");
  need(app.messageText().find("Zuordnung offen:")!=std::string::npos&&app.messageText().find("Dasselbe Licht/Photon")!=std::string::npos,"path explains generic assignment");app.key(Back);
  choose(app,"Voraussetzungen pruefen");choose(app,"Zuordnen als:");snapshot(app,"assignment");
  const auto stillPending=app.labels();need(std::any_of(stillPending.begin(),stillPending.end(),[](const auto& s){return s.rfind("[ ] Monochromatisches",0)==0;}),"assignment does not silently confirm physical model");
  choose(app,"Monochromatisches");app.key(Back);
  const auto resolved=app.labels();need(std::any_of(resolved.begin(),resolved.end(),[](const auto& s){return s.rfind("Direkt verwendbar",0)==0;}),"binding confirmed and routes recalculated");
  app.key(Back);app.key(Back);
  const auto updatedGivens=app.labels();
  need(std::find(updatedGivens.begin(),updatedGivens.end(),"[ ] f - Frequenz, alle Arten")!=updatedGivens.end(),"general checkbox cleared in saved parent list");
  need(std::find(updatedGivens.begin(),updatedGivens.end(),"[x] "+name("photon.f"))!=updatedGivens.end(),"concrete checkbox set in saved parent list");
  need(app.selected==givenCursor,"given scroll cursor retained after confirmation");
  // Force the state's alternative cap with many independent ambiguous inputs.
  need(a.open(store,error),error);for(size_t i=0;i<a.groupGiven.size();++i)a.toggle(quantities.size()+i);
  targets=a.discover();need(a.limited,"broad ambiguity explicitly bounded");
  for(const auto& p:targets){need(p.limited&&p.missing.empty(),"bounded search still returns only proven results");std::set<uint16_t> seen;for(auto input:p.bindings)need(seen.insert(a.group(input)).second,"bounded path never combines contradictory assignments");}
  App bounds("build/package/");choose(bounds,"Formelassistent");choose(bounds,"Was kann ich berechnen?");
  for(const auto& group:groups)choose(bounds,group.items[1].text);
  choose(bounds,"Ergebnisse anzeigen");const auto boundedRows=bounds.labels();
  need(std::any_of(boundedRows.begin(),boundedRows.end(),[](const auto& row){return row.find("Suchumfang begrenzt")!=std::string::npos;}),"search bound explicitly visible in overview");
  std::ifstream input("build/package/wissen.txt",std::ios::binary);std::string damaged{std::istreambuf_iterator<char>(input),{}};
  const auto label=damaged.find("f - Frequenz, alle Arten");need(label!=std::string::npos,"locate group record");damaged[label]^=1;
  std::filesystem::create_directories("build/general_bad");std::ofstream bad("build/general_bad/wissen.txt",std::ios::binary);bad<<damaged;bad.close();
  Store invalid("build/general_bad/");need(!a.open(invalid,error)&&!error.empty(),"corrupt group data rejected before use");
  std::cout<<"PASS GENERAL: "<<checks<<" checks; "<<groups.size()<<" reviewed groups; consistent bindings, goals, discovery, confirmation, bounds and UI\n";
}
