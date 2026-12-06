// SPDX-License-Identifier: GPL-3.0-or-later
#include "assistant.hpp"
#include <algorithm>
#include <cstring>

namespace physik {
namespace {
#include "assistant_index.inc"
uint32_t hash(const std::vector<uint8_t>& data,uint32_t h=2166136261u){for(uint8_t b:data)h=(h^b)*16777619u;return h;}
bool checked(Store& store,Table table,uint32_t expected){
  uint32_t left=table.count*table.width,offset=table.start,h=2166136261u;
  while(left){std::vector<uint8_t> data;const uint32_t n=std::min<uint32_t>(left,8192);
    if(!store.read(0,offset,n,data))return false;
    h=hash(data,h);offset+=n;left-=n;
  }return h==expected;
}
bool same(const AssistantPath& a,const AssistantPath& b){return a.steps==b.steps&&a.missing==b.missing&&a.conditions==b.conditions&&a.bindings==b.bindings;}
}
bool Assistant::open(Store& store,std::string& error){
  rules.clear();conditions.clear();excludes.clear();given.clear();groupOf.clear();groupGiven.clear();confirmed=0;
  error="Formelassistent-Daten fehlen oder passen nicht. Alle drei Dateien gemeinsam austauschen.";
  std::vector<uint8_t> data;
  if(!store.read(0,assistantOffset,std::strlen(assistantMarker),data)||std::string(data.begin(),data.end())!=assistantMarker)return false;
  if(!checked(store,assistantQuantities,assistantQuantitiesChecksum)||!checked(store,assistantConditions,assistantConditionsChecksum)||
     !checked(store,assistantLetters,assistantLettersChecksum)||!checked(store,assistantDetails,assistantDetailsChecksum)||
     !checked(store,assistantRelations,assistantRelationsChecksum)||!checked(store,assistantGroups,assistantGroupsChecksum))return false;
  std::vector<Value> values;
  if(!store.rows(assistantConditions,0,assistantConditions.count,values))return false;
  for(const auto& v:values){
    if(v.type!=Value::Tuple||v.items.size()!=5||v.items[0].type!=Value::Text)return false;
    ConditionMask mask;
    for(unsigned i=0;i<4;++i){const auto& word=v.items[i+1];
      if(word.type!=Value::Integer||word.number<0||word.number>UINT32_MAX)return false;
      mask.words[i]=static_cast<uint32_t>(word.number);
    }
    conditions.push_back(v.items[0].text);excludes.push_back(mask);
  }
  if(conditions.size()>128||assistantRuleCount!=assistantDetails.count||!store.read(0,assistantRuleStart,assistantRuleCount*36,data)||hash(data)!=assistantRuleChecksum)return false;
  for(size_t i=0;i<excludes.size();++i)for(unsigned j=0;j<128;++j)
    if(excludes[i].test(j)&&(j>=excludes.size()||j==i||!excludes[j].test(i)))return false;
  for(size_t pos=0;pos<data.size();pos+=36){
    auto word=[&](size_t i){return static_cast<uint16_t>((data[pos+i]<<8)|data[pos+i+1]);};
    Rule rule{word(0),{},0};const unsigned count=data[pos+2];
    if(rule.output>=assistantQuantities.count||count>8||data[pos+3])return false;
    for(unsigned i=0;i<8;++i){const auto q=word(4+2*i);
      if(i<count){if(q>=assistantQuantities.count||q==rule.output||std::find(rule.inputs.begin(),rule.inputs.end(),q)!=rule.inputs.end())return false;rule.inputs.push_back(q);}
      else if(q!=65535)return false;
    }
    for(unsigned j=0;j<4;++j)for(unsigned i=0;i<4;++i)
      rule.conditions.words[j]=(rule.conditions.words[j]<<8)|data[pos+20+4*j+i];
    for(unsigned i=conditions.size();i<128;++i)if(rule.conditions.test(i))return false;
    if(!compatible(rule.conditions))return false;
    rules.push_back(std::move(rule));
  }
  given.assign(assistantQuantities.count,0);
  for(auto i:assistantConstants)given[i]=2;
  if(!store.rows(assistantGroups,0,assistantGroups.count,values))return false;
  groupOf.assign(given.size(),UINT16_MAX);groupGiven.assign(values.size(),0);
  for(size_t g=0;g<values.size();++g){const auto& row=values[g];
    if(row.type!=Value::Tuple||row.items.size()!=4||row.items[1].type!=Value::Text||row.items[2].type!=Value::Text||row.items[3].type!=Value::Tuple||row.items[3].items.size()<2)return false;
    for(const auto& q:row.items[3].items){
      if(q.type!=Value::Integer||q.number<0||static_cast<size_t>(q.number)>=given.size()||given[q.number]==2||groupOf[q.number]!=UINT16_MAX)return false;
      groupOf[q.number]=g;
    }
  }
  error.clear();return true;
}
bool Assistant::rows(Store& store,int table,uint32_t start,uint32_t count,std::vector<Value>& result){
  const Table t=table==0?assistantLetters:table==2?assistantGroups:assistantQuantities;
  return store.rows(t,start,count?count:t.count,result);
}
bool Assistant::detail(Store& store,uint16_t rule,Value& result){return store.row(assistantDetails,rule,result);}
bool Assistant::quantity(Store& store,uint16_t index,Value& result){return general(index)?store.row(assistantGroups,index-given.size(),result):store.row(assistantQuantities,index,result);}
void Assistant::toggle(uint16_t q){
  if(general(q)){
    const auto g=q-given.size();groupGiven[g]^=1;
    if(groupGiven[g])for(size_t i=0;i<given.size();++i)if(groupOf[i]==g)given[i]=0;
  }else if(q<given.size()&&given[q]!=2){
    given[q]^=1;if(given[q]&&groupOf[q]!=UINT16_MAX)groupGiven[groupOf[q]]=0;
  }
}
void Assistant::resolve(uint16_t q){
  if(q<given.size()&&groupOf[q]!=UINT16_MAX){groupGiven[groupOf[q]]=0;given[q]=1;}
}
bool Assistant::relation(Store& store,uint16_t index,Value& result){return store.row(assistantRelations,index,result);}
bool Assistant::related(Store& store,uint16_t goal,std::vector<std::pair<uint16_t,std::string>>& result){
  result.clear();std::vector<Value> rows;
  if(!store.rows(assistantRelations,0,assistantRelations.count,rows,&assistantRelationsChecksum))return false;
  for(size_t i=0;i<rows.size();++i){const auto& row=rows[i];
    if(row.type!=Value::Tuple||row.items.size()!=5||row.items[0].type!=Value::Text||row.items[4].type!=Value::Tuple)return false;
    for(const auto& q:row.items[4].items)if(q.type!=Value::Integer||q.number<0||static_cast<size_t>(q.number)>=given.size())return false;
    if(goal==UINT16_MAX||std::any_of(row.items[4].items.begin(),row.items[4].items.end(),[&](const Value& q){return q.number==goal;}))
      result.emplace_back(i,row.items[0].text);
  }return true;
}
bool Assistant::compatible(ConditionMask mask)const{
  for(size_t i=0;i<excludes.size();++i)if(mask.test(i)&&(mask&excludes[i]))return false;
  return true;
}
void Assistant::confirm(unsigned c){
  if(c>=conditions.size())return;
  const ConditionMask bit=ConditionMask::bit(c);
  if(confirmed&bit)confirmed&=~bit;
  else {confirmed&=~excludes[c];confirmed|=bit;}
}
std::vector<AssistantPath> Assistant::search(uint16_t goal){
  limited=false;std::vector<AssistantPath> result;
  const bool discover=goal==UINT16_MAX;
  if(!discover&&goal>=given.size())return result;
  if(!discover&&given[goal]){AssistantPath p;p.goal=goal;return {p};}
  std::vector<uint8_t> active(given.size(),discover?1:0);if(!discover)active[goal]=1;
  bool changed=true;
  while(changed){changed=false;for(const auto& r:rules)if(active[r.output])for(auto q:r.inputs)if(!active[q]){active[q]=1;changed=true;}}
  std::vector<std::vector<AssistantPath>> known(given.size());
  for(size_t i=0;i<given.size();++i)if(given[i])known[i].push_back({});
  for(size_t i=0;i<given.size();++i)if(groupOf[i]!=UINT16_MAX&&groupGiven[groupOf[i]]){AssistantPath p;p.bindings.push_back(i);known[i].push_back(std::move(p));}
  auto rank=[&](const AssistantPath& p){return (p.missing.empty()?0:100000)+((p.conditions&~confirmed)||!p.bindings.empty()?10000:0)+static_cast<int>(p.missing.size()*100+p.steps.size());};
  auto collect=[&](AssistantPath p){
    p.goal=goal;
    if(std::none_of(result.begin(),result.end(),[&](const AssistantPath& old){return same(old,p);}))result.push_back(std::move(p));
    for(size_t j=result.size();j>1;--j)if(rank(result[j-1])<rank(result[j-2]))std::swap(result[j-1],result[j-2]);
    if(result.size()>5)result.resize(5);
  };
  auto merge=[&](AssistantPath& to,const AssistantPath& from,uint16_t output){
    to.conditions|=from.conditions;
    if(!compatible(to.conditions|confirmed))return false;
    // One general checkbox supplies exactly one consistently assigned quantity.
    for(auto q:from.bindings){
      if(q==output)return false;
      const auto found=std::find_if(to.bindings.begin(),to.bindings.end(),[&](auto old){return groupOf[old]==groupOf[q];});
      if(found!=to.bindings.end()){if(*found!=q)return false;}
      else to.bindings.insert(std::lower_bound(to.bindings.begin(),to.bindings.end(),q),q);
    }
    for(auto step:from.steps){
      if(rules[step].output==output)return false;
      auto found=std::find_if(to.steps.begin(),to.steps.end(),[&](uint16_t old){return rules[old].output==rules[step].output;});
      if(found!=to.steps.end()){if(*found!=step)return false;}
      else to.steps.push_back(step);
    }return true;
  };
  if(!discover)for(const auto& p:known[goal])if(!p.bindings.empty())collect(p);
  // Each state is a proven acyclic DAG. Unconfirmed assumptions are kept distinct.
  changed=true;unsigned rounds=0,operations=0;
  while(changed&&rounds++<=given.size()){
    changed=false;
    for(uint16_t i=0;i<rules.size();++i){const auto& r=rules[i];
      if(!active[r.output]||given[r.output]||!compatible(r.conditions|confirmed))continue;
      std::vector<AssistantPath> candidates(1);candidates[0].conditions=r.conditions;
      for(auto q:r.inputs){
        std::vector<AssistantPath> next;
        for(const auto& c:candidates){
          if(next.size()>=32||operations>250000){limited=true;break;}
          for(const auto& k:known[q]){
            if(++operations>250000){limited=true;break;}
            auto p=c;if(merge(p,k,r.output))next.push_back(std::move(p));
            if(next.size()>=32){limited=true;break;}
          }
        }
        candidates=std::move(next);if(candidates.empty())break;
      }
      for(auto& p:candidates){p.steps.push_back(i);if(r.output==goal)collect(p);
        auto& states=known[r.output];
        auto old=std::find_if(states.begin(),states.end(),[&](const AssistantPath& s){return s.conditions==p.conditions&&s.bindings==p.bindings;});
        if(old!=states.end()){if(old->steps.size()>p.steps.size()){*old=std::move(p);changed=true;}}
        else if(states.size()<16){states.push_back(std::move(p));changed=true;}
        else limited=true;
      }
      if(operations>250000)break;
    }
    if(operations>250000)break;
  }
  if(discover){
    for(uint16_t q=0;q<known.size();++q){
      if(given[q]||known[q].empty())continue;
      const AssistantPath* best=nullptr;
      for(const auto& candidate:known[q])if(!candidate.steps.empty()&&(!best||rank(candidate)<rank(*best)))best=&candidate;
      if(!best)continue;
      bool usedGiven=!best->bindings.empty();
      for(auto step:best->steps)for(auto input:rules[step].inputs)if(given[input]==1)usedGiven=true;
      if(usedGiven){result.push_back(*best);result.back().goal=q;}
    }
  }else for(uint16_t i=0;i<rules.size();++i){const auto& r=rules[i];
    if(r.output!=goal||!compatible(r.conditions|confirmed))continue;
    AssistantPath p;p.conditions=r.conditions;
    for(auto q:r.inputs){bool reached=false;
      // Prefer already applicable dependencies over hypothetical ones.
      for(unsigned pass=0;pass<2&&!reached;++pass)for(const auto& k:known[q]){
        if(!pass&&((k.conditions&~confirmed)||!k.bindings.empty()))continue;
        auto candidate=p;if(merge(candidate,k,goal)){p=std::move(candidate);reached=true;break;}
      }
      if(!reached)p.missing.push_back(q);
    }
    if(!p.missing.empty()){p.steps.push_back(i);collect(std::move(p));}
  }
  for(auto& p:result)p.limited=limited;
  return result;
}
}
