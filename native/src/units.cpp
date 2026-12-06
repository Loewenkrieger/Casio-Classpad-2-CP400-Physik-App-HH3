// SPDX-License-Identifier: GPL-3.0-or-later
#include "calculator.hpp"
#include <algorithm>

namespace physik {
namespace {
#include "units_index.inc"
#ifdef PHYSIK_HH3
std::string directory="\\fls0\\";
#else
std::string directory="build/package/";
#endif
std::string cachedBase,unitError;
std::vector<Unit> cachedUnits;
}
void unitDataDirectory(const std::string& value){
  if(directory!=value){cachedBase.clear();cachedUnits.clear();}
  directory=value;unitError.clear();
}
const std::string& unitDataError(){return unitError;}
std::vector<Unit> unitOptions(const std::string& base){
  unitError.clear();if(!cachedUnits.empty()&&cachedBase==base)return cachedUnits;
  unitError="Einheitendaten fehlen oder passen nicht.";
  Store store(directory);std::vector<Value> rows;
  if(!store.marker(0,unitOffset,unitMarker)||!store.rows(unitDirectory,0,unitDirectory.count,rows,&unitDirectoryChecksum)){
    unitError+="\n"+store.error();return {};
  }
  const Value* entry=nullptr;
  for(const auto& row:rows){
    if(row.type!=Value::Tuple||row.items.size()!=5||row.items[0].type!=Value::Text)return {};
    for(size_t i=1;i<5;++i)if(row.items[i].type!=Value::Integer||row.items[i].number<0||row.items[i].number>UINT32_MAX)return {};
    if(row.items[0].text==base)entry=&row;
  }
  if(!entry){unitError.clear();return {{base,1}};}
  const auto& v=entry->items;
  const uint32_t start=v[1].number,count=v[2].number,width=v[3].number,crc=v[4].number;
  if(!count||count>16||!width||width>128)return {};
  std::vector<Value> choices;
  if(!store.rows({0,count,start,width},0,count,choices,&crc)){unitError+="\n"+store.error();return {};}
  std::vector<Unit> result;
  for(const auto& option:choices){
    if(option.type!=Value::Tuple||option.items.size()!=2||option.items[0].type!=Value::Text||option.items[1].type!=Value::Text)return {};
    double scale=0;std::string ignored;
    if(!parseNumber(option.items[1].text,1,scale,ignored)||scale<=0)return {};
    if(std::any_of(result.begin(),result.end(),[&](const auto& u){return u.name==option.items[0].text;}))return {};
    result.push_back({option.items[0].text,scale});
  }
  cachedBase=base;cachedUnits=std::move(result);unitError.clear();return cachedUnits;
}
}
