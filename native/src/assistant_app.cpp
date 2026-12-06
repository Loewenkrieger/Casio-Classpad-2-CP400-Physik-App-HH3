// SPDX-License-Identifier: GPL-3.0-or-later
#include "app.hpp"
#include <algorithm>

namespace physik {
namespace {
enum Action {Goal,ToggleGiven,Results,AllGiven,Path,Explain,Assumptions,ToggleCondition,Step,Card,Calc,Missing,Related,Relation,RelationCard,RelatedAll,TargetMode,Explore,Discover,ExploreGoal,ExploreInfo,ResolveBinding};
Value text(const std::string& s){Value v;v.type=Value::Text;v.text=s;return v;}
Value num(uint32_t n){Value v;v.number=n;return v;}
Value row(const std::string& s,Action action,uint32_t arg=0){Value v;v.type=Value::Tuple;v.items={text(s),num(action),num(arg)};return v;}
const char* status(const AssistantPath& p,ConditionMask confirmed){return !p.missing.empty()?"Angaben fehlen":((p.conditions&~confirmed)||!p.bindings.empty())?"Unter Voraussetzungen":p.steps.size()<=1?"Direkt verwendbar":"Ueber Zwischenschritte";}
bool nameAfter(const std::string& a,size_t offset,const std::string& b){
  size_t i=0;for(;offset+i<a.size()&&i<b.size();++i){
    char x=a[offset+i],y=b[i];if(x>='A'&&x<='Z')x+='a'-'A';if(y>='A'&&y<='Z')y+='a'-'A';
    if(x!=y)return x>y;
  }return offset+i<a.size();
}
}
void App::assistantMenu(AssistView view,const std::string& heading,std::vector<Value> rows,bool replace){
  if(replace){menus.back().title=heading;menus.back().rows=std::move(rows);page=Assist;ensureVisible();dirty=true;}
  else if(!showMenu(Assist,heading,std::move(rows)))return;
  // Assist menus reuse the node field for their screen type, not a data offset.
  menus.back().node=view;
}
void App::openAssistant(){
  assistantPaths.clear();assistantRevision=0;assistantAll=false;assistantExplore=false;
  assistantExploreFocus=UINT16_MAX;assistantExploreFirst=0;
  assistantFamilyGoal=UINT16_MAX;
  if(!assistant.open(store,error)){notify(error,Home,"Formelassistent");return;}
  assistantMenu(AssistModes,"Arbeitsweise waehlen",{row("Zielgroesse suchen",TargetMode),row("Was kann ich berechnen?",Explore)});
}
unsigned App::assistantGivenCount()const{return std::count(assistant.given.begin(),assistant.given.end(),uint8_t{1})+std::count(assistant.groupGiven.begin(),assistant.groupGiven.end(),uint8_t{1});}
void App::assistantUpdateChecks(){
  for(auto& menu:menus)if(menu.page==Assist&&menu.node==AssistGivens)for(auto& item:menu.rows)
    if(item.items[1].number==ToggleGiven)item.items[0].text.replace(0,4,assistant.selected(item.items[2].number)?"[x] ":"[ ] ");
  dirty=true;
}
std::string App::assistantName(uint16_t index){
  Value v;if(!assistant.quantity(store,index,v)||v.type!=Value::Tuple||v.items.size()!=4)return "Unlesbare Groesse";
  return v.items[1].text+" ["+v.items[2].text+"]";
}
void App::assistantQuantities(bool given,bool replace){
  std::vector<Value> values,rows;
  if(!assistant.rows(store,1,0,0,values)){notify(store.error(),page,"Formelassistent");return;}
  std::vector<uint8_t> relevant(values.size(),0);
  if(given){
    if(!assistantExplore){
      if(assistantFamilyGoal!=UINT16_MAX){for(size_t q=0;q<values.size();++q)if(assistant.group(q)==assistantFamilyGoal-values.size())relevant[q]=1;}
      else relevant[assistantGoal]=1;
    }
    bool changed=true;
    while(changed){changed=false;for(uint16_t r=0;r<assistant.ruleCount();++r)if(relevant[assistant.output(r)])
      for(auto q:assistant.inputs(r))if(!relevant[q]){relevant[q]=1;changed=true;}}
    if(assistantExplore)rows={row("Ergebnisse anzeigen",Discover)};
    else rows={row(PHYSIK_NOTE(349,"Weiter: Loesungswege anzeigen"),Results),row(assistantAll?PHYSIK_NOTE(350,"Nur passende Groessen zeigen"):"Alle Groessen zeigen",AllGiven)};
  }
  for(size_t i=0;i<values.size();++i){
    if(assistant.given[i]==2||(given&&!assistantAll&&!relevant[i]&&!assistant.given[i]))continue;
    rows.push_back(row((given?(assistant.given[i]?"[x] ":"[ ] "):"")+values[i].items[1].text,given?ToggleGiven:Goal,i));
  }
  std::vector<Value> groups;
  if(!assistant.rows(store,2,0,0,groups)){notify(store.error(),page,"Formelassistent");return;}
  const auto actions=given?(assistantExplore?1:2):0;
  for(size_t g=0;g<groups.size();++g){
    const auto index=static_cast<uint16_t>(values.size()+g);
    if(given&&!assistantAll&&!assistant.selected(index)){
      bool useful=false;for(size_t q=0;q<values.size();++q)if(assistant.group(q)==g&&relevant[q])useful=true;
      if(!useful)continue;
    }
    const auto& name=groups[g].items[1].text;
    const auto pos=std::find_if(rows.begin()+actions,rows.end(),[&](const auto& item){return nameAfter(item.items[0].text,given?4:0,name);});
    rows.insert(pos,row((given?(assistant.selected(index)?"[x] ":"[ ] "):"")+name,given?ToggleGiven:Goal,index));
  }
  assistantMenu(given?AssistGivens:AssistGoals,given?(assistantExplore?"1 Gegeben":"2 Gegeben"):"1 Gesucht",std::move(rows),replace);
}
void App::assistantDiscover(bool replace){
  if(assistantExplore&&!assistantGivenCount()){notify(PHYSIK_NOTE(351,"Bitte zuerst vorhandene Groessen markieren."),Assist,"Gegeben");return;}
  auto targets=assistant.discover();std::vector<Value> quantities,rows;
  if(!assistant.rows(store,1,0,0,quantities)){notify(store.error(),Assist);return;}
  if(!assistantExplore&&assistantFamilyGoal!=UINT16_MAX)for(uint16_t q=0;q<assistant.given.size();++q){
    if(assistant.group(q)!=assistantFamilyGoal-assistant.given.size())continue;
    if(std::any_of(targets.begin(),targets.end(),[&](const auto& p){return p.goal==q;}))continue;
    AssistantPath p;p.goal=q;
    if(!assistant.given[q]){
      if(assistant.groupGiven[assistant.group(q)])p.bindings.push_back(q);
      else p.missing.push_back(q);
    }
    targets.push_back(std::move(p));
  }
  for(unsigned group=0;group<4;++group)for(const auto& p:targets){
    if(!assistantExplore&&assistant.group(p.goal)!=assistantFamilyGoal-assistant.given.size())continue;
    const unsigned kind=!p.missing.empty()?3:((p.conditions&~assistant.confirmed)||!p.bindings.empty())?2:p.steps.size()>1?1:0;
    if(kind==group)rows.push_back(row(std::string(kind==3?"Angaben fehlen":assistant.given[p.goal]?"Bereits gegeben":kind==0?"Direkt berechenbar":kind==1?"Ueber Zwischenschritte":"Unter Voraussetzungen")+" | "+quantities[p.goal].items[1].text,ExploreGoal,p.goal));
  }
  if(assistant.limited)rows.push_back(row(PHYSIK_NOTE(304,"Suchumfang begrenzt; weitere Ergebnisse moeglich"),ExploreInfo));
  if(rows.empty())rows.push_back(row(PHYSIK_NOTE(352,"Keine weiteren Groessen gefunden"),ExploreInfo));
  assistantExploreRevision=assistantRevision;
  assistantMenu(AssistExplore,assistantExplore?"2 Berechenbare Groessen":"3 Zielarten",std::move(rows),replace);
  if(assistantExploreFocus!=UINT16_MAX){
    const auto& items=menus.back().rows;
    for(size_t i=0;i<items.size();++i)if(items[i].items[1].number==ExploreGoal&&items[i].items[2].number==assistantExploreFocus)selected=i;
    first=assistantExploreFirst;ensureVisible();
  }
}
void App::assistantResults(bool replace){
  if(assistantFamilyGoal!=UINT16_MAX&&assistantView()==AssistGivens){assistantDiscover(replace);return;}
  auto paths=assistant.search(assistantGoal);std::vector<Value> rows;
  for(size_t i=0;i<paths.size();++i){auto& p=paths[i];Value v;p.revision=assistantRevision;
    if(assistantExplore&&!p.missing.empty())continue;
    std::string label=status(p,assistant.confirmed);
    if(!p.steps.empty()){
      if(!assistant.detail(store,p.steps.back(),v)){notify(store.error(),Assist,"Formelassistent");return;}
      label+=" | "+v.items[0].text;
    }
    else label+=p.bindings.empty()?PHYSIK_NOTE(353," | Groesse bereits gegeben / Naturkonstante"):PHYSIK_NOTE(354," | Zuordnung der allgemeinen Angabe");
    rows.push_back(row(label,Path,i));
  }
  if(rows.empty())rows.push_back(row(assistant.limited?PHYSIK_NOTE(355,"Weitere Beziehungen (Suchumfang begrenzt)"):PHYSIK_NOTE(356,"Weitere Beziehungen (kein Weg gefunden)"),Related));
  else rows.push_back(row("Weitere Beziehungen",Related));
  assistantPaths=std::move(paths);assistantMenu(AssistResults,"3 Loesungswege",std::move(rows),replace);
}
std::string App::assistantDescription(const AssistantPath& p){
  std::string body="Gesucht: "+assistantName(p.goal)+"\n"+status(p,assistant.confirmed)+"\n\n";
  if(p.limited)body+=PHYSIK_NOTE(305,"Suchumfang begrenzt; weitere Wege moeglich.\n\n");
  if(p.steps.empty())body+=p.bindings.empty()?PHYSIK_NOTE(306,"Diese Groesse ist bereits gegeben. Keine Herleitung erforderlich.\n"):PHYSIK_NOTE(307,"Die Angabe ist noch keiner konkreten Art zugeordnet.\n");
  for(auto q:p.bindings)body+="Zuordnung offen: "+assistantName(assistant.given.size()+assistant.group(q))+"\nals: "+assistantName(q)+"\n\n";
  for(size_t n=0;n<p.steps.size();++n){const auto step=p.steps[n];Value v;
    if(!assistant.detail(store,step,v))return store.error();
    body+=std::to_string(n+1)+". "+v.items[0].text+"\nErgebnis: "+assistantName(assistant.output(step))+"\n";
    for(auto q:assistant.inputs(step))body+=(assistant.given[q]?"Gegeben: ":std::find(p.bindings.begin(),p.bindings.end(),q)!=p.bindings.end()?"Zuordnung offen: ":std::find(p.missing.begin(),p.missing.end(),q)!=p.missing.end()?"Fehlt: ":"Herleiten: ")+assistantName(q)+"\n";
    body+="Geltung: "+v.items[4].text+"\n\n";
  }
  if(p.conditions)body+="Voraussetzungen:\n";
  for(size_t i=0;i<assistant.conditions.size();++i)if(p.conditions.test(i))body+=(assistant.confirmed.test(i)?"[x] ":"[ ] ")+assistant.conditions[i]+"\n";
  if((p.conditions&~assistant.confirmed)||!p.bindings.empty())body+=PHYSIK_NOTE(308,"\nVoraussetzungen im Wegmenue pruefen und bestaetigen.\n");
  if(!p.missing.empty())body+=PHYSIK_NOTE(309,"\nFehlende Groessen lassen sich im Wegmenue als neues Ziel untersuchen. Die Angaben bleiben erhalten.\n");
  return body;
}
bool App::assistantBack(){
  if((assistantView()==AssistExplore||assistantView()==AssistResults)&&assistantFamilyGoal!=UINT16_MAX)assistantGoalLabel=assistantName(assistantFamilyGoal);
  if(assistantView()==AssistResults&&menus.size()>1&&menus[menus.size()-2].node==AssistExplore){
    menus.pop_back();selected=menus.back().selected;first=menus.back().first;
    if(assistantExploreRevision!=assistantRevision)assistantDiscover(true);
    else {page=Assist;dirty=true;}
    return true;
  }
  if(assistantView()!=AssistConditions)return false;
  while(assistantView()!=AssistResults)menus.pop_back();
  selected=first=0;assistantResults(true);return true;
}
void App::assistantFooter(int button){
  const auto view=assistantView();
  if(button==0){back();return;}
  if(view==AssistModes){if(button==2)activate();}
  else if(view==AssistGoals){if(button==1){key(Right);return;}activate();}
  else if(view==AssistGivens){
    if(assistantExplore){if(button==1)key(Right);else assistantDiscover();}
    else if(button==1){assistantAll=!assistantAll;assistantQuantities(true,true);}
    else assistantResults();
  }else if(button==1){
    while(assistantView()!=AssistGivens){
      if(assistantView()==AssistExplore){
        const auto& item=menus.back().rows[static_cast<size_t>(view==AssistExplore?selected:menus.back().selected)];
        if(item.items[1].number==ExploreGoal)assistantExploreFocus=item.items[2].number;
        assistantExploreFirst=view==AssistExplore?first:menus.back().first;
      }
      menus.pop_back();
    }
    page=Assist;selected=menus.back().selected;first=menus.back().first;
    if(assistantFamilyGoal!=UINT16_MAX)assistantGoalLabel=assistantName(assistantFamilyGoal);
    dirty=true;
  }else if(view==AssistConditions)assistantBack();
  else activate();
}
void App::assistantActivate(){
  const auto value=menus.back().rows[static_cast<size_t>(selected)];
  if(value.items.size()!=3){notify(PHYSIK_NOTE(357,"Ungueltiger Assistenteneintrag"),Assist);return;}
  const auto action=static_cast<Action>(value.items[1].number);const uint32_t arg=value.items[2].number;
  if((action==Path||action==Explain)&&assistantPaths[arg].revision!=assistantRevision){notify(PHYSIK_NOTE(358,"Angaben geaendert. Loesungswege neu anzeigen."),Assist,"Suche aktualisieren");return;}
  std::vector<Value> rows;
  if(action==TargetMode||action==Explore){
    assistantExplore=action==Explore;assistantAll=assistantExplore;assistantGoalLabel.clear();assistantFamilyGoal=UINT16_MAX;
    assistantPaths.clear();assistantQuantities(assistantExplore);
  }else if(action==Discover)assistantDiscover();
  else if(action==ExploreInfo)notify(PHYSIK_NOTE(310,"Nur nachweisbare Ergebnisse werden gezeigt. Weitere Angaben oder andere passende Voraussetzungen koennen weitere Groessen erschliessen."),Assist,"Berechenbare Groessen");
  else if(action==ExploreGoal){
    if(assistantExploreRevision!=assistantRevision){assistantDiscover(true);return;}
    assistantExploreFocus=arg;assistantExploreFirst=first;
    assistantGoal=arg;assistantGoalLabel=assistantName(arg);assistantResults();
  }else if(action==Goal||action==Missing){
    if(action==Missing){while(assistantView()!=AssistGoals)menus.pop_back();selected=menus.back().selected;first=menus.back().first;}
    assistantGoal=arg;assistantFamilyGoal=assistant.general(arg)?arg:UINT16_MAX;
    assistantGoalLabel=assistantName(arg);assistantAll=false;assistantExploreFocus=UINT16_MAX;assistantPaths.clear();assistantQuantities(true);
  }else if(action==ToggleGiven){
    assistant.toggle(arg);++assistantRevision;assistantUpdateChecks();
  }else if(action==Results)assistantResults();
  else if(action==AllGiven){assistantAll=!assistantAll;assistantQuantities(true,true);}
  else if(action==ToggleCondition){
    assistant.confirm(arg);++assistantRevision;
    for(auto& item:menus.back().rows){if(item.items[1].number!=ToggleCondition)continue;const unsigned index=item.items[2].number;
      item.items[0].text=(assistant.confirmed.test(index)?"[x] ":"[ ] ")+assistant.conditions[index];}
    dirty=true;
  }else if(action==ResolveBinding){
    assistant.resolve(arg);++assistantRevision;assistantUpdateChecks();
    menus.back().rows[selected].items[0].text="[x] Als gegeben: "+assistantName(arg);
  }else if(action==Assumptions){
    for(size_t i=0;i<assistant.conditions.size();++i)if(assistantPaths[arg].conditions.test(i))
      rows.push_back(row((assistant.confirmed.test(i)?"[x] ":"[ ] ")+assistant.conditions[i],ToggleCondition,i));
    for(auto q:assistantPaths[arg].bindings)rows.push_back(row("[ ] Zuordnen als: "+assistantName(q),ResolveBinding,q));
    assistantMenu(AssistConditions,"Voraussetzungen",std::move(rows));
  }else if(action==Path){
    const auto& p=assistantPaths[arg];rows.push_back(row("Vollstaendigen Weg lesen",Explain,arg));
    if(p.conditions||!p.bindings.empty())rows.push_back(row("Voraussetzungen pruefen",Assumptions,arg));
    for(size_t i=0;i<p.steps.size();++i){Value d;if(!assistant.detail(store,p.steps[i],d)){notify(store.error(),Assist);return;}
      rows.push_back(row(std::to_string(i+1)+". "+d.items[0].text,Step,p.steps[i]));}
    for(auto q:p.missing)rows.push_back(row("Fehlt: "+assistantName(q),Missing,q));
    assistantMenu(AssistPath,status(p,assistant.confirmed),std::move(rows));
  }else if(action==Explain)notify(assistantDescription(assistantPaths[arg]),Assist,"Loesungsweg");
  else if(action==Related||action==RelatedAll){
    std::vector<std::pair<uint16_t,std::string>> relations;
    if(!assistant.related(store,action==RelatedAll?UINT16_MAX:assistantGoal,relations)){notify(store.error(),Assist);return;}
    if(action==Related)rows.push_back(row(PHYSIK_NOTE(359,"Alle weiteren Beziehungen anzeigen"),RelatedAll));
    if(rows.empty()&&relations.empty()){notify(PHYSIK_NOTE(293,"Kein algebraischer Weg mit diesen Angaben gefunden. Angaben pruefen oder weitere Groessen markieren. Definitionen, Ungleichungen und Messverfahren bleiben in den Formelkarten nachlesbar."),Assist,"Weitere Beziehungen");return;}
    for(const auto& r:relations)rows.push_back(row(r.second,Relation,r.first));
    assistantMenu(AssistPath,"Weitere Beziehungen",std::move(rows));
  }else if(action==Relation){
    Value d;if(!assistant.relation(store,arg,d)){notify(store.error(),Assist);return;}
    rows.push_back(row(PHYSIK_NOTE(360,"Erklaerung und Voraussetzungen"),RelationCard,arg));
    rows.push_back(row("Zugehoerige Formelkarte",RelationCard,arg+65536));
    assistantMenu(AssistStep,d.items[0].text,std::move(rows));
  }else if(action==RelationCard){
    Value d;if(!assistant.relation(store,arg%65536,d)){notify(store.error(),Assist);return;}
    if(arg<65536)notify(d.items[0].text+"\n\n"+d.items[3].text,Assist,PHYSIK_NOTE(361,"Beziehung, keine eindeutige Loesung"));
    else {Value v;v.type=Value::Tuple;v.items={text(d.items[0].text),d.items[2]};
      if(d.items[1].number)v.items[1]=text("KN_"+std::to_string(d.items[2].number));
      openArticle(v);}
  }
  else if(action==Step){
    Value d;if(!assistant.detail(store,arg,d)){notify(store.error(),Assist);return;}
    rows.push_back(row("Formelkarte oeffnen",Card,arg));
    if(!d.items[3].text.empty())rows.push_back(row(PHYSIK_NOTE(362,"Passenden Rechner oeffnen"),Calc,arg));
    assistantMenu(AssistStep,d.items[0].text,std::move(rows));
  }else if(action==Card||action==Calc){
    Value d;if(!assistant.detail(store,arg,d)){notify(store.error(),Assist);return;}
    if(action==Card){Value v;v.type=Value::Tuple;v.items={text(d.items[0].text),d.items[2]};
      if(d.items[1].number)v.items[1]=text("KN_"+std::to_string(d.items[2].number));
      openArticle(v);
    }else {
      std::vector<Value> values;Value calc;bool native=true;
      if(!store.rows(calculations,0,calculations.count,values)){notify(store.error(),Assist);return;}
      for(const auto& v:values){Calculation c;std::string ignored;if(calculationRecord(v,c,ignored)&&c.id==d.items[3].text){calc=v;native=false;break;}}
      if(native){calc.type=Value::Tuple;calc.items={text(d.items[0].text),d.items[3]};}
      if(showMenu(Calcs,"Rechnerverweis",{calc},native))beginCalculation(calc);
    }
  }
}
}
