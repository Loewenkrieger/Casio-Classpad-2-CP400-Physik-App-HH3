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
void need(bool ok,const std::string& why){++checks;if(!ok){std::cerr<<"FAIL DISCOVERY: "<<why<<'\n';std::exit(1);}}
void choose(App& app,const std::string& text){
  const auto labels=app.labels();const auto it=std::find_if(labels.begin(),labels.end(),[&](const auto& s){return s.find(text)!=std::string::npos;});
  need(it!=labels.end(),"UI item "+text);const int index=it-labels.begin();
  for(unsigned n=0;app.selected!=index&&n<=labels.size();++n)app.key(app.selected<index?Down:Up);
  need(app.selected==index,"cursor reaches item");app.key(Enter);
}
void image(App& app,const char* name){
  std::vector<uint16_t> pixels(320*528);Canvas canvas(pixels.data());app.draw(canvas);
  std::filesystem::create_directories("build/preview");
  std::ofstream out(std::string("build/preview/discovery_")+name+".ppm",std::ios::binary);out<<"P6\n320 528\n255\n";
  for(auto p:pixels){out.put(((p>>11)&31)*255/31);out.put(((p>>5)&63)*255/63);out.put((p&31)*255/31);}
  need(out.good(),"preview saved");
}
}
int main(){
  Store store("build/package/");Assistant assistant;std::string error;
  need(assistant.open(store,error),error);std::vector<Value> quantities;
  need(assistant.rows(store,1,0,0,quantities),"quantity table");
  auto q=[&](const char* id)->uint16_t{
    for(size_t i=0;i<quantities.size();++i)if(quantities[i].items[0].text==id)return i;
    need(false,std::string("quantity ")+id);return 0;
  };
  auto label=[&](const char* id){return quantities[q(id)].items[1].text;};
  auto given=[&](std::initializer_list<const char*> ids){need(assistant.open(store,error),error);for(const auto* id:ids)assistant.given[q(id)]=1;};
  auto find=[&](const std::vector<AssistantPath>& rows,const char* id){return std::find_if(rows.begin(),rows.end(),[&](const auto& p){return p.goal==q(id);});};
  given({});need(assistant.discover().empty(),"constants alone are not new user-dependent results");
  given({"dc.U","dc.I"});auto targets=assistant.discover();
  auto r=find(targets,"dc.R"),p=find(targets,"dc.P");
  need(r!=targets.end()&&r->steps.size()==1&&!r->conditions,"U,I -> R direct");
  need(p!=targets.end()&&p->steps.size()==1,"U,I -> P direct");
  need(find(targets,"dc.U")==targets.end()&&find(targets,"dc.I")==targets.end(),"given values excluded");
  std::set<uint16_t> unique;
  for(const auto& target:targets){
    need(unique.insert(target.goal).second&&!assistant.given[target.goal],"one new result per quantity");
    need(target.missing.empty()&&!target.steps.empty(),"only proven results");
    std::set<uint16_t> reached;bool usesGiven=false;ConditionMask mask;
    for(auto rule:target.steps){
      for(auto input:assistant.inputs(rule)){need(assistant.given[input]||reached.count(input),"topological proof");usesGiven|=assistant.given[input]==1;}
      need(reached.insert(assistant.output(rule)).second,"no cyclic or duplicate intermediate");mask|=assistant.ruleConditions(rule);
    }
    need(usesGiven&&reached.count(target.goal)&&mask==target.conditions,"proof depends on selected data");
  }
  given({"dc.P","dc.R"});targets=assistant.discover();
  auto voltage=find(targets,"dc.U");need(voltage!=targets.end()&&voltage->steps.size()>1,"P,R -> U through intermediate current");
  given({"photon.lambda"});targets=assistant.discover();need(find(targets,"photo.K")==targets.end(),"work function not invented");
  need(find(targets,"particle.v")==targets.end(),"photon wavelength not a matter wavelength");
  given({"photon.P","photon.t","photon.lambda"});targets=assistant.discover();
  need(find(targets,"photon.N")!=targets.end(),"multistep photon count");
  given({"geo.a","geo.b"});targets=assistant.discover();need(find(targets,"geo.r")==targets.end(),"unrelated geometry is not silently equated");
  given({});targets=assistant.discover();need(find(targets,"dc.U")==targets.end(),"Ohm cycle cannot bootstrap");
  given({"fizeau9.d","fizeau9.N","fizeau9.f"});
  size_t dark=0,light=0;
  for(size_t i=0;i<assistant.conditions.size();++i){
    if(assistant.conditions[i].find("Erste Fizeau-Verdunkelung")!=std::string::npos)dark=i;
    if(assistant.conditions[i].find("Erstes Fizeau-Wiedererscheinen")!=std::string::npos)light=i;
  }
  targets=assistant.discover();auto speed=find(targets,"fizeau9.c");
  need(speed!=targets.end()&&static_cast<bool>(speed->conditions),"unconfirmed models remain conditional");
  assistant.confirm(dark);assistant.confirm(light);targets=assistant.discover();speed=find(targets,"fizeau9.c");
  need(speed!=targets.end()&&!speed->conditions.test(dark)&&speed->conditions.test(light),"mutually exclusive models never combined");
  // Independent closure checks all outputs, including quantities with no UI examples.
  unsigned bounded=0;std::vector<uint8_t> boundedGivens;
  for(unsigned scenario=0;scenario<16;++scenario){
    given({});
    if(scenario<8)for(size_t i=0;i<assistant.conditions.size();++i)assistant.confirm(i);
    uint32_t seed=0x670a0u+scenario;
    for(auto& value:assistant.given)if(value!=2){seed=1664525u*seed+1013904223u;value=seed%9<1+scenario/3;}
    auto reachable=assistant.given;bool progress=true;
    while(progress){progress=false;for(uint16_t rule=0;rule<assistant.ruleCount();++rule){
      if(reachable[assistant.output(rule)]||(scenario<8&&(assistant.ruleConditions(rule)&~assistant.confirmed)))continue;
      if(std::all_of(assistant.inputs(rule).begin(),assistant.inputs(rule).end(),[&](auto input){return reachable[input]!=0;})){
        reachable[assistant.output(rule)]=1;progress=true;
      }
    }}
    targets=assistant.discover();bounded+=assistant.limited;
    if(scenario>=8&&assistant.limited&&boundedGivens.empty())boundedGivens=assistant.given;
    for(const auto& target:targets){
      need(target.missing.empty()&&!assistant.given[target.goal],"no incomplete or given result in broad search");
      need(reachable[target.goal],"discovered goal independently reachable");
      need(target.limited==assistant.limited,"bounds propagated to result");
    }
    if(scenario<8&&!assistant.limited)for(uint16_t goal=0;goal<reachable.size();++goal)
      need((std::find_if(targets.begin(),targets.end(),[&](const auto& target){return target.goal==goal;})!=targets.end())==
        static_cast<bool>(reachable[goal]&&!assistant.given[goal]),"complete unbounded forward closure");
  }

  App app("build/package/");choose(app,"Formelassistent");image(app,"modes");
  need(app.labels()==std::vector<std::string>{"Zielgroesse suchen","Was kann ich berechnen?"},"two entry modes");
  app.touchDown(60,157);app.touchUp();need(app.labels().front()=="Ergebnisse anzeigen","touch opens given-only mode");
  choose(app,"Ergebnisse anzeigen");need(app.page==App::Message&&app.messageText().find("zuerst")!=std::string::npos,"empty selection gets instruction");app.key(Back);
  choose(app,label("dc.U"));choose(app,label("dc.I"));image(app,"givens");
  const auto beforeGivens=app.labels();const auto givenCursor=app.selected;
  app.touchDown(270,505);app.touchUp();image(app,"results");
  need(!app.labels().empty(),"results shown");
  const auto resultLabels=app.labels();
  need(std::any_of(resultLabels.begin(),resultLabels.end(),[&](const auto& s){return s=="Direkt berechenbar | "+label("dc.R");}),"typed direct result displayed");
  choose(app,label("dc.R"));const auto routeLabels=app.labels();image(app,"paths");
  choose(app,"Direkt");choose(app,"1. R");choose(app,"Formelkarte");need(app.page==App::Article,"discovery to formula card");
  app.key(Back);choose(app,"Rechner");need(app.page==App::Form,"discovery to existing calculator");
  app.key(Back);app.key(Back);app.key(Back);app.key(Back);
  need(app.labels()==routeLabels,"return from calculator preserves route list");
  app.key(Back);need(app.labels()==resultLabels&&app.selected==std::find(resultLabels.begin(),resultLabels.end(),"Direkt berechenbar | "+label("dc.R"))-resultLabels.begin(),"return restores discovery list and selected result");
  std::vector<uint16_t> beforePixels(320*528),afterPixels(320*528);Canvas beforeCanvas(beforePixels.data()),afterCanvas(afterPixels.data());app.draw(beforeCanvas);
  app.touchDown(150,505);app.touchUp();need(app.labels()==beforeGivens,"Angaben shortcut restores checkboxes");
  app.touchDown(270,505);app.touchUp();app.draw(afterCanvas);
  need(beforePixels==afterPixels,"Angaben shortcut preserves result focus and viewport");
  app.key(Back);need(app.labels()==beforeGivens&&app.selected==givenCursor,"Back preserves given checkboxes and cursor");
  choose(app,label("dc.I"));choose(app,"Ergebnisse anzeigen");
  const auto changed=app.labels();need(std::none_of(changed.begin(),changed.end(),[&](const auto& s){return s.find(" | "+label("dc.R"))!=std::string::npos;}),"changed givens remove obsolete resistance");
  app.key(Back);app.key(Back);choose(app,"Zielgroesse suchen");choose(app,label("dc.R"));
  const auto retained=app.labels();need(std::find(retained.begin(),retained.end(),"[x] "+label("dc.U"))!=retained.end(),"switching modes preserves selected data");

  App models("build/package/");choose(models,"Formelassistent");choose(models,"Was kann ich berechnen?");
  choose(models,label("electron.U"));choose(models,"Ergebnisse anzeigen");
  const auto conditional="Unter Voraussetzungen | "+label("electron.lambda");
  const auto modelLabels=models.labels();need(std::find(modelLabels.begin(),modelLabels.end(),conditional)!=modelLabels.end(),"unconfirmed result explicitly conditional");
  choose(models,conditional);choose(models,"Unter Voraussetzungen");choose(models,"Voraussetzungen pruefen");
  const auto assumptions=models.labels().size();
  for(size_t i=0;i<assumptions;++i){while(models.selected<static_cast<int>(i))models.key(Down);models.key(Enter);}
  models.key(Back);models.key(Back);
  const auto refreshed=models.labels();
  need(std::find(refreshed.begin(),refreshed.end(),"Direkt berechenbar | "+label("electron.lambda"))!=refreshed.end(),"confirmation refreshes discovery classification on return");
  image(models,"confirmed");

  std::filesystem::create_directories("build/discovery_reload");
  const auto reloadFile="build/discovery_reload/wissen.txt";
  std::filesystem::copy_file("build/package/wissen.txt",reloadFile,std::filesystem::copy_options::overwrite_existing);
  App reload("build/discovery_reload/");choose(reload,"Formelassistent");choose(reload,"Was kann ich berechnen?");
  choose(reload,label("electron.U"));choose(reload,"Ergebnisse anzeigen");const auto oldResults=reload.labels();
  choose(reload,conditional);choose(reload,"Unter Voraussetzungen");choose(reload,"Voraussetzungen pruefen");reload.key(Enter);
  std::filesystem::resize_file(reloadFile,0);reload.key(Back);need(reload.page==App::Message,"route refresh read failure reported");
  reload.key(Back);reload.key(Back);need(reload.page==App::Message,"discovery refresh read failure reported");
  reload.key(Back);need(reload.labels()==oldResults,"failed discovery refresh preserves complete old list");
  reload.key(Enter);need(reload.page==App::Message,"stale discovery result cannot open after failure");reload.key(Back);
  std::filesystem::copy_file("build/package/wissen.txt",reloadFile,std::filesystem::copy_options::overwrite_existing);
  reload.key(Enter);need(reload.page==App::Assist,"restored file recovers by refreshing discovery");
  if(!boundedGivens.empty()){
    App limitUI("build/package/");choose(limitUI,"Formelassistent");choose(limitUI,"Was kann ich berechnen?");
    for(size_t i=0;i<boundedGivens.size();++i)if(boundedGivens[i]==1)choose(limitUI,quantities[i].items[1].text);
    choose(limitUI,"Ergebnisse anzeigen");const auto rows=limitUI.labels();
    need(std::any_of(rows.begin(),rows.end(),[](const auto& s){return s.find("Suchumfang begrenzt")!=std::string::npos;}),"bounded forward pass explicitly marked in overview");
    choose(limitUI,"Suchumfang begrenzt");need(limitUI.page==App::Message,"limit notice opens explanation");
  }
  std::cout<<"PASS DISCOVERY: "<<checks<<" checks; shared forward pass, typed results, models, navigation, touch, data failures; "<<bounded<<" bounded scenarios\n";
}
