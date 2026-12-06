// Frozen Beta.11 unit definitions; checked against its source backup.
#pragma once
#include "calculator.hpp"
namespace beta11_units {
using physik::Unit;using physik::Parameter;using physik::pi;using physik::charge;
std::vector<Unit> unitOptions(const std::string& unit){
  if(unit=="m")return {{"m",1},{"nm",1e-9},{"pm",1e-12},{"um",1e-6},{"mm",1e-3}};
  if(unit=="J")return {{"J",1},{"eV",charge},{"keV",charge*1000}};
  if(unit=="V")return {{"V",1},{"kV",1000}};
  if(unit=="s")return {{"s",1},{"ns",1e-9},{"ps",1e-12},{"fs",1e-15}};
  if(unit=="Hz")return {{"Hz",1},{"THz",1e12}};
  return {{unit,1}};
}
std::vector<Unit> nativeUnits(const Parameter& p){
  const auto& u=p.unit;
  if(u=="m")return {{"m",1},{"km",1000},{"cm",.01},{"mm",.001},{"um",1e-6},{"nm",1e-9},{"pm",1e-12}};
  if(u=="m^2")return {{"m^2",1},{"cm^2",1e-4},{"mm^2",1e-6}};
  if(u=="m^3")return {{"m^3",1},{"cm^3",1e-6},{"mm^3",1e-9},{"l",.001}};
  if(u=="s")return {{"s",1},{"min",60},{"h",3600},{"ms",.001},{"us",1e-6},{"ns",1e-9},{"ps",1e-12},{"fs",1e-15}};
  if(u=="m/s")return {{"m/s",1},{"km/h",1/3.6},{"cm/s",.01}};
  if(u=="m/s^2")return {{"m/s^2",1},{"g",9.81}};
  if(u=="kg")return {{"kg",1},{"g",.001},{"mg",1e-6},{"ug",1e-9},{"u",1.66053906892e-27}};
  if(u=="rad")return {{"rad",1},{"deg",pi/180}};
  if(u=="Hz")return {{"Hz",1},{"kHz",1e3},{"MHz",1e6},{"GHz",1e9},{"THz",1e12}};
  if(u=="V")return {{"V",1},{"mV",.001},{"kV",1000}};
  if(u=="A")return {{"A",1},{"mA",.001},{"uA",1e-6},{"nA",1e-9}};
  if(u=="C")return {{"C",1},{"mC",.001},{"uC",1e-6},{"nC",1e-9},{"pC",1e-12},{"e",charge}};
  if(u=="F")return {{"F",1},{"mF",.001},{"uF",1e-6},{"nF",1e-9},{"pF",1e-12}};
  if(u=="H")return {{"H",1},{"mH",.001},{"uH",1e-6}};
  if(u=="Ohm"||u=="ohm")return {{u,1},{"kOhm",1000},{"MOhm",1e6},{"mOhm",.001}};
  if(u=="T")return {{"T",1},{"mT",.001},{"uT",1e-6}};
  if(u=="N")return {{"N",1},{"kN",1000},{"mN",.001},{"uN",1e-6},{"nN",1e-9}};
  if(u=="J")return {{"J",1},{"kJ",1000},{"mJ",.001},{"eV",charge},{"keV",charge*1000},{"MeV",charge*1e6}};
  if(u=="W")return {{"W",1},{"kW",1000},{"mW",.001}};
  if(u=="N/C"||u=="V/m")return {{u,1},{"kV/m",1000},{"V/cm",100}};
  if(u=="kg/m^3")return {{"kg/m^3",1},{"g/cm^3",1000}};
  if(u=="Ohm*m")return {{"Ohm*m",1},{"Ohm*mm^2/m",1e-6}};
  if(u=="Wb")return {{"Wb",1},{"mWb",.001},{"uWb",1e-6}};
  return unitOptions(u);
}
std::vector<Unit> kinematicsUnits(const Parameter& parameter){
  if(parameter.unit=="m")return {{"m",1},{"km",1000},{"cm",.01},{"mm",.001}};
  if(parameter.unit=="s")return {{"s",1},{"min",60},{"h",3600},{"ms",.001}};
  if(parameter.unit=="m/s")return {{"m/s",1},{"km/h",1/3.6}};
  return unitOptions(parameter.unit);
}
}
