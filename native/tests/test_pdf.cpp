// SPDX-License-Identifier: GPL-3.0-or-later
#include "extensions.hpp"
#include "catalog_data.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace physik;
namespace {
unsigned checks=0;
void need(bool ok,const std::string& why){++checks;if(!ok){std::cerr<<"FAIL PDF7: "<<why<<'\n';std::exit(1);}}
void expect(const char* id,std::vector<double> args,double expected,const char* unit){
  NativeResult r;std::string error;need(pdfCalculate(id,args,r,error),std::string(id)+" "+error);
  need(r.values.size()==1&&r.values[0].unit==unit,"result shape and unit");
  need(expected==0?r.values[0].value==0:std::abs(r.values[0].value/expected-1)<=2e-12,"independent reference "+std::string(id));
}
void reject(const char* id,std::vector<double> args){NativeResult r;std::string e;need(!pdfCalculate(id,args,r,e)&&!e.empty()&&r.values.empty(),std::string(id)+" rejects input");}
}
int main(){
  nativeDataDirectory("build/package/");
  expect("Q7_MEQ",{1.602176634e-19},1.7826619216278976e-36,"kg");
  expect("Q7_PE",{500},1.2080911280425298e-23,"kg*m/s");
  expect("Q7_ANGLE",{1,1},pi/8,"rad");
  expect("Q7_SIGV",{2,6},3,"m/s");
  expect("Q7_N",{1,1,500e-9},2.5170582837713546e18,"1");
  expect("Q7_L",{2},2.109143635292313e-34,"J*s");
  expect("Q7_BOHR_V",{5.29177210544e-11},2187691.2621547133,"m/s");
  expect("Q7_RYDF",{3,2},4.569224944791667e14,"Hz");
  expect("Q7_AFTER",{10,4},6,"J");expect("Q7_AFTER",{4,4},0,"J");
  expect("Q7_MIN",{4},4,"J");
  expect("Q7_COUL_EP",{5.29177210544e-11},-4.3597447222011975e-18,"J");
  expect("Q7_BOUND_K",{-4},2,"J");expect("Q7_BOUND_E",{-4},-2,"J");
  expect("Q7_LASER_L",{4,500e-9},1e-6,"m");expect("Q7_PULSE",{2,3},6,"J");
  expect("Q7_V",{2,9},3,"m/s");
  expect("Q7_V",{1e300,1e-300},1.4142135623730951e-300,"m/s");
  NativeResult tiny;std::string why;need(pdfCalculate("Q7_PE",{1e-300},tiny,why)&&tiny.values[0].value>0,"small momentum does not underflow through its square");
  tiny.values={{"stale",123,"J"}};need(!pdfCalculate("unknown",{},tiny,why)&&tiny.values.empty(),"invalid request clears previous result");
  for(const char* id:{"Q7_MEQ","Q7_PE","Q7_ANGLE","Q7_SIGV","Q7_N","Q7_L","Q7_BOHR_V","Q7_RYDF","Q7_AFTER","Q7_MIN","Q7_COUL_EP","Q7_BOUND_K","Q7_BOUND_E","Q7_LASER_L","Q7_PULSE","Q7_V"}){
    reject(id,{});reject(id,{std::numeric_limits<double>::infinity()});
  }
  reject("Q7_PE",{3000});reject("Q7_V",{1,1e20});reject("Q7_BOHR_V",{1e-15});
  reject("Q7_AFTER",{1,2});reject("Q7_AFTER",{1,-1});reject("Q7_MIN",{-1});
  reject("Q7_L",{1.5});reject("Q7_RYDF",{2,3});reject("Q7_RYDF",{3,0});
  reject("Q7_ANGLE",{1,0});reject("Q7_SIGV",{0,1});reject("Q7_N",{1,1,0});
  reject("Q7_COUL_EP",{0});reject("Q7_BOUND_E",{1});reject("Q7_BOUND_K",{0});
  reject("Q7_LASER_L",{0,1});reject("Q7_LASER_L",{1,-1});reject("Q7_PULSE",{1,-1});
  const auto catalog=nativeCatalog("Q7_PHYSICS");need(catalog.size()==16,"16 fixed additions");
  for(const auto& w:catalog){Workflow copy;need(nativeWorkflow(w.calculation.id,copy),"catalog lookup");need(copy.calculation.formula==w.calculation.formula,"catalog descriptors preserved");}
  std::cout<<"PASS PDF7: "<<checks<<" checks; 16 new fixed calculators; independent values and invalid domains\n";
}
