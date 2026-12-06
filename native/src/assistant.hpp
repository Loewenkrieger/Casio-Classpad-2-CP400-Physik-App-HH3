// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "store.hpp"

namespace physik {
struct ConditionMask {
  uint32_t words[4]{};
  constexpr ConditionMask(uint64_t low=0):words{static_cast<uint32_t>(low),static_cast<uint32_t>(low>>32),0,0}{}
  static constexpr ConditionMask bit(unsigned i){ConditionMask m;if(i<128)m.words[i/32]=uint32_t{1}<<(i%32);return m;}
  constexpr bool test(unsigned i)const{return i<128&&(words[i/32]&(uint32_t{1}<<(i%32)));}
  constexpr explicit operator bool()const{return words[0]||words[1]||words[2]||words[3];}
  constexpr bool operator==(const ConditionMask&)const=default;
  constexpr ConditionMask& operator|=(ConditionMask b){for(unsigned i=0;i<4;++i)words[i]|=b.words[i];return *this;}
  constexpr ConditionMask& operator&=(ConditionMask b){for(unsigned i=0;i<4;++i)words[i]&=b.words[i];return *this;}
  friend constexpr ConditionMask operator|(ConditionMask a,ConditionMask b){return a|=b;}
  friend constexpr ConditionMask operator&(ConditionMask a,ConditionMask b){return a&=b;}
  friend constexpr ConditionMask operator~(ConditionMask a){for(auto& w:a.words)w=~w;return a;}
};
struct AssistantPath {
  std::vector<uint16_t> steps,missing,bindings;
  ConditionMask conditions;
  uint16_t goal=0;
  uint32_t revision=0;
  bool limited=false;
};
class Assistant {
public:
  bool open(Store& store,std::string& error);
  bool rows(Store& store,int table,uint32_t start,uint32_t count,std::vector<Value>& rows);
  bool detail(Store& store,uint16_t rule,Value& result);
  bool quantity(Store& store,uint16_t index,Value& result);
  bool relation(Store& store,uint16_t index,Value& result);
  bool related(Store& store,uint16_t goal,std::vector<std::pair<uint16_t,std::string>>& result);
  const std::vector<uint16_t>& inputs(uint16_t rule)const{return rules[rule].inputs;}
  uint16_t output(uint16_t rule)const{return rules[rule].output;}
  size_t ruleCount()const{return rules.size();}
  ConditionMask ruleConditions(uint16_t rule)const{return rules[rule].conditions;}
  std::vector<AssistantPath> search(uint16_t goal);
  std::vector<AssistantPath> discover(){return search(UINT16_MAX);}
  bool general(uint16_t q)const{return q>=given.size()&&q<given.size()+groupGiven.size();}
  bool selected(uint16_t q)const{return general(q)?groupGiven[q-given.size()]:q<given.size()&&given[q];}
  uint16_t group(uint16_t q)const{return q<groupOf.size()?groupOf[q]:UINT16_MAX;}
  void toggle(uint16_t q);
  void resolve(uint16_t q);
  void confirm(unsigned condition);
  std::vector<uint8_t> given;
  std::vector<uint8_t> groupGiven;
  std::vector<std::string> conditions;
  ConditionMask confirmed;
  bool limited=false;
private:
  struct Rule {uint16_t output;std::vector<uint16_t> inputs;ConditionMask conditions;};
  std::vector<Rule> rules;
  std::vector<uint16_t> groupOf;
  std::vector<ConditionMask> excludes;
  bool compatible(ConditionMask mask)const;
};
}
