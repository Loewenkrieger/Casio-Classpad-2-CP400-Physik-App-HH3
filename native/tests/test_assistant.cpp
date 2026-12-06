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
void need(bool ok,const std::string& why){++checks;if(!ok){std::cerr<<"FAIL ASSISTANT: "<<why<<'\n';std::exit(1);}}
uint16_t quantity(Assistant& a,Store& s,const std::string& id){
  static std::vector<Value> quantities;
  if(quantities.empty())need(a.rows(s,1,0,0,quantities),"all quantity records");
  for(size_t i=0;i<quantities.size();++i)if(quantities[i].items[0].text==id)return i;
  need(false,"missing semantic id "+id);return 0;
}
bool solved(const std::vector<AssistantPath>& paths){return std::any_of(paths.begin(),paths.end(),[](const auto& p){return p.missing.empty();});}
void choose(App& app,const std::string& fragment){auto labels=app.labels();auto it=std::find_if(labels.begin(),labels.end(),[&](const auto& s){return s.find(fragment)!=std::string::npos;});need(it!=labels.end(),"UI item "+fragment);const int target=it-labels.begin();while(app.selected<target)app.key(Down);while(app.selected>target)app.key(Up);app.key(Enter);}
void snapshot(App& app,const char* name){
  std::filesystem::create_directories("build/preview");std::vector<uint16_t> pixels(320*528);Canvas canvas(pixels.data());app.draw(canvas);
  need(std::all_of(pixels.begin(),pixels.end(),[](uint16_t p){const int r=(p>>11)&31,g=(p>>5)&63,b=p&31;return r==b&&(g==2*r||g==2*r+1);}),"monochrome UI without green or blue accents");
  std::ofstream out(std::string("build/preview/assistant_")+name+".ppm",std::ios::binary);out<<"P6\n320 528\n255\n";
  for(auto p:pixels){out.put(((p>>11)&31)*255/31);out.put(((p>>5)&63)*255/63);out.put((p&31)*255/31);}need(out.good(),"assistant screenshot");
}
}
int main(){
  Store store("build/package/");Assistant a;std::string error;
  auto reset=[&](){need(a.open(store,error),error);};reset();
  auto q=[&](const char* id){return quantity(a,store,id);};
  auto givens=[&](std::initializer_list<const char*> ids){reset();for(auto id:ids)a.given[q(id)]=1;};
  givens({"dc.U","dc.I"});auto paths=a.search(q("dc.R"));need(solved(paths)&&paths[0].steps.size()==1&&paths[0].conditions==0,"U,I -> R direct");
  givens({"dc.P","dc.R"});paths=a.search(q("dc.I"));need(solved(paths)&&paths[0].steps.size()==1,"P,R -> I direct");
  givens({"photon.P","photon.t","photon.lambda"});paths=a.search(q("photon.N"));need(solved(paths)&&paths.size()<=5,"P,t,lambda -> N");
  need(std::all_of(paths.begin(),paths.end(),[](const auto& p){return p.missing.size()||p.conditions;}),"power assumptions not silently confirmed");
  for(size_t i=0;i<a.conditions.size();++i)a.confirm(i);
  paths=a.search(q("photon.N"));need(solved(paths)&&std::any_of(paths.begin(),paths.end(),[&](const auto& p){return p.missing.empty()&&!(p.conditions&~a.confirmed);}),"explicit assumption confirmation");
  givens({"photon.lambda"});paths=a.search(q("photo.K"));need(!solved(paths),"missing work function not invented");
  need(std::any_of(paths.begin(),paths.end(),[&](const auto& p){return std::find(p.missing.begin(),p.missing.end(),q("photo.W"))!=p.missing.end();}),"work function listed as missing");
  givens({"photon.lambda","particle.m"});need(!solved(a.search(q("particle.v"))),"photon wavelength is not matter wavelength");
  givens({});need(!solved(a.search(q("dc.U"))),"Ohm cycle cannot bootstrap");
  givens({"geo.a","geo.b"});need(!solved(a.search(q("geo.r"))),"rectangle area does not silently imply a circle radius");
  givens({"dc.P","dc.R"});paths=a.search(q("dc.U"));need(solved(paths),"intermediate current makes voltage reachable");
  for(const auto& p:paths)if(p.missing.empty()){
    std::set<uint16_t> outputs;
    for(auto step:p.steps){for(auto input:a.inputs(step))need(a.given[input]||outputs.count(input),"topological working order");need(outputs.insert(a.output(step)).second,"shared intermediate appears once");}
  }
  givens({"unc.sx"});need(!solved(a.search(q("unc.sv"))),"minimum uncertainty is not actual uncertainty");
  givens({"ac.f","ac.L","ac.C","ac.R","ac.U"});
  for(size_t i=0;i<a.conditions.size();++i)if(a.conditions[i].find("Rein ohmsche")!=std::string::npos)a.confirm(i);
  paths=a.search(q("ac.P"));
  need(std::any_of(paths.begin(),paths.end(),[](const auto& p){return p.missing.empty()&&p.steps.size()>5;}),"long routes are not cut off at five steps");
  const auto savedGivens=a.given;a.search(q("ac.Z"));need(a.given==savedGivens,"investigating another goal preserves given data");
  givens({"atom.dE"});need(!solved(a.search(q("atom.before"))),"excitation threshold is not actual incident energy");
  givens({"electron.U"});paths=a.search(q("electron.lambda"));
  need(std::count_if(paths.begin(),paths.end(),[](const auto& p){return p.missing.empty();})>=2,"classical and relativistic alternatives retained");
  size_t classical=0,relativistic=0;
  for(size_t i=0;i<a.conditions.size();++i){if(a.conditions[i]=="Nichtrelativistisches Teilchen")classical=i;if(a.conditions[i]=="Relativistisches Teilchen")relativistic=i;}
  a.confirm(classical);a.confirm(relativistic);need(!a.confirmed.test(classical),"incompatible confirmations exclude each other");
  paths=a.search(q("electron.lambda"));need(std::all_of(paths.begin(),paths.end(),[&](const auto& p){return !p.conditions.test(classical);}),"no contradictory model routes");
  auto pick=[&](App& ui,const char* id){Value v;need(a.quantity(store,q(id),v),"UI quantity label");choose(ui,v.items[1].text);};
  auto checked=[&](App& ui,const char* id){Value v;need(a.quantity(store,q(id),v),"given label");
    const auto labels=ui.labels();return std::find(labels.begin(),labels.end(),"[x] "+v.items[1].text)!=labels.end();};
  auto tap=[](App& ui,int x,int y){ui.touchDown(x,y);ui.touchUp();};
  App app("build/package/");snapshot(app,"home");choose(app,"Formelassistent");
  need(app.labels()==std::vector<std::string>{"Zielgroesse suchen","Was kann ich berechnen?"},"two assistant entry modes");
  snapshot(app,"modes");choose(app,"Zielgroesse suchen");
  need(app.page==App::Assist&&app.labels().size()>400,"all goals directly accessible without letter menus");
  snapshot(app,"goals");pick(app,"dc.R");
  need(app.labels()[0]=="Weiter: Loesungswege anzeigen","goal opens given selection directly");
  const auto relevantCount=app.labels().size();pick(app,"dc.U");
  need(checked(app,"dc.U"),"EXE checks given");pick(app,"dc.I");snapshot(app,"givens");
  app.key(Back);need(app.labels().size()>400,"Back returns to goal list, not a letter menu");app.key(Enter);
  need(checked(app,"dc.U")&&checked(app,"dc.I"),"givens survive goal/back navigation");
  choose(app,"Alle Groessen zeigen");need(app.labels().size()>relevantCount,"all quantities available beyond relevant suggestions");
  need(checked(app,"dc.U"),"changing scope keeps given selection");
  choose(app,"Nur passende");choose(app,"Weiter:");snapshot(app,"results");choose(app,"Direkt");
  choose(app,"Vollstaendigen");need(app.page==App::Message&&app.messageText().find("Gegeben:")!=std::string::npos,"complete route explanation");
  need(app.messageText().find("Voraussetzungen:")==std::string::npos,"no empty assumptions heading");snapshot(app,"route");
  app.key(Back);choose(app,"1. R");choose(app,"Formelkarte");need(app.page==App::Article,"formula card link");
  app.key(Back);need(app.page==App::Assist,"card returns to assistant");
  choose(app,"Rechner");need(app.page==App::Form,"calculator link");app.key(Back);app.key(Back);
  need(app.page==App::Assist,"calculator returns to route");
  tap(app,155,505);need(app.labels()[0]=="Weiter: Loesungswege anzeigen"&&checked(app,"dc.U"),"direct edit-givens shortcut preserves state");
  pick(app,"dc.I");tap(app,260,505);const auto changed=app.labels();
  need(std::none_of(changed.begin(),changed.end(),[](const auto& s){return s.find("Direkt verwendbar")!=std::string::npos;}),"changed givens recalculate instead of displaying old direct route");
  app.key(Back);need(app.selected>=0,"Back from recalculated results restores given selection");

  App touch("build/package/");tap(touch,40,322);need(touch.page==App::Assist,"touch opens redesigned home assistant card");
  tap(touch,40,110);
  pick(touch,"dc.R");tap(touch,150,505);need(touch.labels().size()>400,"touch scope control shows all quantities");
  while(touch.selected>0)touch.key(Up);
  tap(touch,40,198);need(touch.labels()[2].rfind("[x]",0)==0,"touch checks a given without leaving step two");
  snapshot(touch,"touch_given");
  touch.touchDown(100,350);touch.touchMove(100,120);touch.touchUp();need(touch.selected>0,"touch scrolls long assistant list");
  touch.key(Back);touch.key(Enter);const auto selectedLabels=touch.labels();
  need(std::any_of(selectedLabels.begin(),selectedLabels.end(),[](const auto& s){return s.rfind("[x]",0)==0;}),"selection survives going back from a long list");

  App missingUI("build/package/");choose(missingUI,"Formelassistent");choose(missingUI,"Zielgroesse suchen");pick(missingUI,"photo.K");
  pick(missingUI,"photon.lambda");choose(missingUI,"Weiter:");choose(missingUI,"Angaben fehlen");choose(missingUI,"Fehlt: W_A - Austrittsarbeit");
  need(missingUI.page==App::Assist&&missingUI.labels()[0]=="Weiter: Loesungswege anzeigen","missing quantity becomes new goal in step two");
  need(checked(missingUI,"photon.lambda"),"investigating missing quantity preserves givens");
  choose(missingUI,"Weiter:");choose(missingUI,"Angaben fehlen");choose(missingUI,"Vollstaendigen");
  need(missingUI.messageText().find("Gesucht: W_A")!=std::string::npos,"retargeted results use new goal, not a stale old route");

  App conditionsUI("build/package/");choose(conditionsUI,"Formelassistent");choose(conditionsUI,"Zielgroesse suchen");pick(conditionsUI,"electron.lambda");
  pick(conditionsUI,"electron.U");choose(conditionsUI,"Weiter:");choose(conditionsUI,"Unter Voraussetzungen");choose(conditionsUI,"Voraussetzungen pruefen");
  need(!conditionsUI.labels().empty()&&conditionsUI.labels().size()<a.conditions.size(),"only relevant route assumptions are shown");
  const auto count=conditionsUI.labels().size();for(size_t i=0;i<count;++i){while(conditionsUI.selected<static_cast<int>(i))conditionsUI.key(Down);conditionsUI.key(Enter);}
  snapshot(conditionsUI,"conditions");conditionsUI.key(Back);
  const auto confirmedLabels=conditionsUI.labels();
  need(std::any_of(confirmedLabels.begin(),confirmedLabels.end(),[](const auto& s){return s.find("Direkt verwendbar")!=std::string::npos;}),"confirming assumptions automatically recalculates results");
  choose(conditionsUI,"Direkt");choose(conditionsUI,"Vollstaendigen");need(conditionsUI.messageText().find("[ ]")==std::string::npos,"confirmed route no longer contains unconfirmed assumptions");

  App exit("build/package/");while(exit.selected<App::ExitMenu)exit.key(Down);snapshot(exit,"exit_focus");
  need(exit.running,"highlighting Beenden does not exit");tap(exit,260,505);need(!exit.running,"touch Beenden remains directly available");
  std::filesystem::create_directories("build/assistant_reload");
  const auto reloadFile="build/assistant_reload/wissen.txt";
  auto restore=[&](){std::filesystem::copy_file("build/package/wissen.txt",reloadFile,std::filesystem::copy_options::overwrite_existing);};
  restore();App reload("build/assistant_reload/");choose(reload,"Formelassistent");choose(reload,"Zielgroesse suchen");pick(reload,"electron.lambda");
  pick(reload,"electron.U");choose(reload,"Weiter:");const auto oldResultCount=reload.labels().size();
  choose(reload,"Unter Voraussetzungen");choose(reload,"Voraussetzungen pruefen");reload.key(Enter);
  std::filesystem::resize_file(reloadFile,0);reload.key(Back);
  need(reload.page==App::Message,"data failure during result refresh is reported");reload.key(Back);
  need(reload.labels().size()==oldResultCount,"failed refresh does not partially replace results");
  for(size_t i=0;i+1<oldResultCount;++i){while(reload.selected<static_cast<int>(i))reload.key(Down);
    reload.key(Enter);need(reload.page==App::Message&&reload.messageText().find("geaendert")!=std::string::npos,"stale route remains safely blocked after a read failure");reload.key(Back);}
  restore();tap(reload,150,505);tap(reload,260,505);need(reload.page==App::Assist,"restoring data recovers without restarting the app");
  for(unsigned bit:{0u,31u,32u,63u,64u,95u,96u,127u}){
    const auto m=ConditionMask::bit(bit);need(m.test(bit)&&static_cast<bool>(m),"128-bit boundary present");
    need(!(m&~m)&&((m|~m)&ConditionMask::bit(127)).test(127),"128-bit complement and union");
  }
  need(!ConditionMask::bit(128),"condition index 128 out of bounds");
  givens({"fizeau9.d","fizeau9.N","fizeau9.f"});
  size_t dark=0,light=0;
  for(size_t i=0;i<a.conditions.size();++i){if(a.conditions[i].find("Erste Fizeau-Verdunkelung")!=std::string::npos)dark=i;if(a.conditions[i].find("Erstes Fizeau-Wiedererscheinen")!=std::string::npos)light=i;}
  need(dark>=64&&light>=64,"new incompatible models cross old 64-bit limit");
  paths=a.search(q("fizeau9.c"));need(solved(paths),"new Fizeau paths reachable under explicit models");
  a.confirm(dark);a.confirm(light);need(!a.confirmed.test(dark)&&a.confirmed.test(light),"high-bit incompatible assumptions exclude each other");
  paths=a.search(q("fizeau9.c"));need(std::none_of(paths.begin(),paths.end(),[&](const auto& p){return p.conditions.test(dark);}),"high-bit contradiction blocks dark route");
  givens({"dark9.lambda","dark9.L","dark9.x","dark9.j","dark9.n"});
  need(solved(a.search(q("dark9.b"))),"minimum location -> theta -> d -> b multistep");
  givens({"travel.T","const.c"});need(!solved(a.search(q("travel.lambda"))),"medium velocity never silently replaced with vacuum c");
  givens({"atom.before","photon.lambda"});paths=a.search(q("collision9.v"));
  need(solved(paths),"photon from direct return -> excitation -> remaining kinetic energy -> post-collision speed");
  size_t directPhoton=0;
  for(size_t i=0;i<a.conditions.size();++i)if(a.conditions[i].find("keine Kaskade")!=std::string::npos)directPhoton=i;
  need(std::all_of(paths.begin(),paths.end(),[&](const auto& p){return !p.missing.empty()||p.conditions.test(directPhoton);}),"visible cascade photon is not silently equated with full excitation energy");
  givens({"paths9.L","paths9.m","travel.lambda"});
  need(solved(a.search(q("paths9.x"))),"source geometry and interference order form a checked multistep path");
  givens({"gas9.p","gas9.V","gas9.T"});
  need(!solved(a.search(q("gas9.m"))),"material-specific gas constant is not silently supplied");
  givens({"gas9.p","gas9.V","gas9.T","gas9.R"});
  need(solved(a.search(q("gas9.m"))),"explicit ideal-gas mass route");
  size_t isochor=0,isobar=0;
  for(size_t i=0;i<a.conditions.size();++i){
    if(a.conditions[i].find("Genau dieser Gasschritt ist isochor")!=std::string::npos)isochor=i;
    if(a.conditions[i].find("Genau dieser Gasschritt ist isobar")!=std::string::npos)isobar=i;
  }
  need(isochor>=64&&isobar>=64,"additional task models use expanded mask");
  a.confirm(isochor);a.confirm(isobar);
  need(!a.confirmed.test(isochor)&&a.confirmed.test(isobar),"same step cannot silently mix isobar and isochor");
  givens({"molecule9.L","molecule9.d","molecule9.k","photon.lambda"});
  need(!solved(a.search(q("molecule9.x"))),"photon wavelength is not molecule wavelength");
  givens({"molecule9.L","molecule9.d","molecule9.k","particle.lambda"});
  need(solved(a.search(q("molecule9.x"))),"matter-wave wavelength reaches molecule screen position");
  App relationsUI("build/package/");choose(relationsUI,"Formelassistent");choose(relationsUI,"Zielgroesse suchen");pick(relationsUI,"multipath9.N");
  choose(relationsUI,"Weiter:");choose(relationsUI,"Weitere Beziehungen");choose(relationsUI,"Mehrfachspaltfaktor");
  choose(relationsUI,"Erklaerung");need(relationsUI.page==App::Message&&relationsUI.messageText().find("Standardabweichung")!=std::string::npos,"nonalgebraic relation explains limits without fabricating a solution");
  relationsUI.key(Back);choose(relationsUI,"Formelkarte");need(relationsUI.page==App::Article,"relation opens associated theory/formula card");
  // Independent monotone closure checks every goal, not just selected routes.
  for(unsigned scenario=0;scenario<8;++scenario){
    reset();if(scenario&1)for(size_t i=0;i<a.conditions.size();++i)a.confirm(i);
    uint32_t seed=0x91570u+scenario;
    for(auto& given:a.given)if(given!=2){seed=1664525u*seed+1013904223u;given=(seed%9)<1+scenario/3;}
    auto reachable=a.given;bool changed=true;
    while(changed){changed=false;for(uint16_t r=0;r<a.ruleCount();++r){
      if((a.ruleConditions(r)&~a.confirmed)||reachable[a.output(r)])continue;
      if(std::all_of(a.inputs(r).begin(),a.inputs(r).end(),[&](uint16_t input){return reachable[input]!=0;})){reachable[a.output(r)]=1;changed=true;}
    }}
    for(uint16_t goal=0;goal<a.given.size();++goal){const auto ways=a.search(goal);
      const bool found=std::any_of(ways.begin(),ways.end(),[&](const auto& p){return p.missing.empty()&&!(p.conditions&~a.confirmed);});
      need(!found||reachable[goal],"no fabricated solution against reference closure");
      if(!a.limited)need(found==static_cast<bool>(reachable[goal]),"reference reachability scenario "+std::to_string(scenario)+" goal "+std::to_string(goal));
    }
  }
  std::filesystem::create_directories("build/assistant_bad");
  Store missing("build/assistant_bad/");need(!a.open(missing,error)&&!error.empty(),"missing data reported");
  std::ifstream input("build/package/wissen.txt",std::ios::binary);std::string data{std::istreambuf_iterator<char>(input),{}};
  data.back()^=1;std::ofstream out("build/assistant_bad/wissen.txt",std::ios::binary);out<<data;out.close();need(!a.open(missing,error)&&!error.empty(),"corrupt graph rejected");
  std::cout<<"PASS ASSISTANT: "<<checks<<" checks; direct, multistep, missing, cycles, models, units, UI and corrupt data\n";
}
