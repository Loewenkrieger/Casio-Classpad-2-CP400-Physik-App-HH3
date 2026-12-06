// SPDX-License-Identifier: GPL-3.0-or-later
#include "extensions.hpp"
#include "catalog_data.hpp"
#include <algorithm>
#include <cmath>

namespace physik {
std::vector<NativeCategory> nativeCategories(){
#ifdef PHYSIK_DATA_CATALOG
  return dataCategories();
#else
  std::vector<NativeCategory> result;
  for(auto fn:{mechanicsCategories,fieldsCategories,opticsCategories,analysisCategories,simulationCategories,pdfCategories}){
    auto part=fn();result.insert(result.end(),part.begin(),part.end());
  }
  return result;
#endif
}
std::vector<Workflow> nativeCatalog(const std::string& category){
#ifdef PHYSIK_DATA_CATALOG
  return dataCatalog(category);
#else
  for(auto fn:{mechanicsCatalog,fieldsCatalog,opticsCatalog,analysisCatalog,simulationCatalog,pdfCatalog}){
    auto part=fn(category);if(!part.empty())return part;
  }
  return {};
#endif
}
bool nativeWorkflow(const std::string& id,Workflow& result){
#ifdef PHYSIK_DATA_CATALOG
  return dataWorkflow(id,result);
#else
  for(const auto& category:nativeCategories())for(const auto& workflow:nativeCatalog(category.id)){
    if(workflow.calculation.id==id){result=workflow;return true;}
  }
  result={};return false;
#endif
}
void expandWorkflow(const Workflow& workflow,unsigned count,std::vector<Parameter>& parameters,
                    std::vector<std::string>& defaults){
  parameters=workflow.calculation.parameters;defaults=workflow.defaults;
  defaults.resize(parameters.size());
  if(!workflow.maxCount)return;
  if(count<workflow.minCount||count>workflow.maxCount)return;
  for(unsigned i=0;i<count;++i)for(size_t j=0;j<workflow.repeated.size();++j){
    auto parameter=workflow.repeated[j];parameter.name=std::to_string(i+1)+": "+parameter.name;
    parameters.push_back(std::move(parameter));
    defaults.push_back(j<workflow.repeatedDefaults.size()?workflow.repeatedDefaults[j]:"");
  }
}
std::vector<Unit> nativeUnits(const Parameter& p){
  return unitOptions(p.unit);
}
bool nativeValidate(const Workflow& w,const std::vector<double>& v,std::string& error){
  error.clear();size_t expected=w.calculation.parameters.size();
  if(w.maxCount){
    if(v.empty()||!std::isfinite(v[0])||v[0]!=std::floor(v[0])||v[0]<w.minCount||v[0]>w.maxCount){
      error="Anzahl ausserhalb des erlaubten Bereichs";return false;
    }
    expected+=static_cast<size_t>(v[0])*w.repeated.size();
  }
  if(v.size()!=expected){error="Falsche Anzahl Eingaben";return false;}
  for(double x:v)if(!std::isfinite(x)){error="Nicht endliche Eingabe";return false;}
  return true;
}
bool nativeFinish(NativeResult& r,std::string& error){
  bool valid=r.values.size()<=512&&r.plots.size()<=12;
  for(const auto& v:r.values)valid=valid&&std::isfinite(v.value);
  for(const auto& p:r.plots){
    valid=valid&&p.points.size()<=400&&p.model.size()<=400;
    for(const auto& series:{&p.points,&p.model})for(auto [x,y]:*series)valid=valid&&std::isfinite(x)&&std::isfinite(y);
  }
  if(!valid){r={};error="Ergebnis ausserhalb des Zahlen- oder Speicherbereichs";return false;}
  return true;
}
bool nativeCalculate(const Workflow& w,const std::vector<double>& v,NativeResult& r,std::string& error){
  r={};if(!nativeValidate(w,v,error))return false;
  const auto& id=w.calculation.id;bool ok=false;
  if(id.rfind("Q7_",0)==0)ok=pdfCalculate(id,v,r,error);
  else if(id.rfind("M_",0)==0)ok=mechanicsCalculate(id,v,r,error);
  else if(id.rfind("E_",0)==0)ok=fieldsCalculate(id,v,r,error);
  else if(id.rfind("O_",0)==0)ok=opticsCalculate(id,v,r,error);
  else if(id.rfind("A_",0)==0)ok=analysisCalculate(id,v,r,error);
  else if(id.rfind("S_",0)==0)ok=simulationCalculate(id,v,r,error);
  else error="Unbekannter nativer Rechner";
  if(!ok){r={};if(error.empty())error="Rechnung nicht moeglich";return false;}
  return nativeFinish(r,error);
}
}
