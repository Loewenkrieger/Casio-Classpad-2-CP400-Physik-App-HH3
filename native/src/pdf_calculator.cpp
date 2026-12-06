// SPDX-License-Identifier: GPL-3.0-or-later
#include "extensions.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace physik {
namespace {
constexpr const char* ids[]={"Q7_MEQ","Q7_PE","Q7_ANGLE","Q7_SIGV","Q7_N","Q7_L","Q7_BOHR_V","Q7_RYDF","Q7_AFTER","Q7_MIN","Q7_COUL_EP","Q7_BOUND_K","Q7_BOUND_E","Q7_LASER_L","Q7_PULSE","Q7_V"};
constexpr unsigned arities[]={1,1,2,2,3,1,1,2,2,1,1,1,1,2,2,2};
constexpr double eps0=8.8541878188e-12,rydberg=10973731.568157;
bool whole(double x){return x>=1&&x<=4503599627370495.0&&x==std::floor(x);}
#ifndef PHYSIK_DATA_CATALOG
struct Spec {const char* title;const char* formula;std::vector<Parameter> parameters;};
const Spec specs[]={
 {"Photon: Energieaequivalent","m_eq=E_ph/c^2",{{"E_ph","J","eV"}}},
 {"Elektron: Impuls aus U_B","p=sqrt(2*m_e*e*U_B)",{{"U_B","V","V"}}},
 {"Beugungsring: Glanzwinkel","theta=atan(R/D)/2",{{"R Radius","m","cm"},{"D Probe-Schirm","m","cm"}}},
 {"Geschwindigkeitsunschaerfe","sigma_v=sigma_p/m",{{"m","kg","kg"},{"sigma_p","kg*m/s","kg*m/s"}}},
 {"Photonenzahl aus P,t,lambda","N=P*t*lambda/(h*c)",{{"P Lichtleistung","W","W"},{"t","s","s"},{"lambda Vakuum","m","nm"}}},
 {"Bohr: Bahndrehimpuls","L_Bohr=n*hbar",{{"n ganz, >=1","1","1"}}},
 {"Bohr: Kraftgleichgewicht H","v=sqrt(e^2/(4*pi*epsilon0*m_e*r))",{{"r Bohr-Modell","m","nm"}}},
 {"Rydberg: Frequenz H","f=c*R_inf*(1/n_f^2-1/n_i^2)",{{"n_i ganz","1","1"},{"n_f ganz, <n_i","1","1"}}},
 {"Anregungsstoss: Restenergie","E_nach=E_vor-Delta_E",{{"E_kin,vor","J","eV"},{"Delta_E","J","eV"}}},
 {"Anregung: Mindestenergie","E_kin,min=Delta_E; E_kin>=Delta_E",{{"Delta_E","J","eV"}}},
 {"Coulomb-Potenzialenergie H","E_pot=-e^2/(4*pi*epsilon0*r)",{{"r","m","nm"}}},
 {"Bohr: kinetische Energie","E_kin=-E_pot/2",{{"E_pot,C negativ","J","eV"}}},
 {"Bohr: Gesamtenergie","E_Bohr=E_pot/2",{{"E_pot,C negativ","J","eV"}}},
 {"Laser: Resonatorlaenge","L=k*lambda_Medium/2",{{"k ganz, >=1","1","1"},{"lambda im Medium","m","nm"}}},
 {"Lichtpuls: Energie","E_Puls=P_mittel*t",{{"P ueber Puls gemittelt","W","W"},{"t Pulsdauer","s","ns"}}},
 {"Teilchen: v aus E_kin,m","v=sqrt(2*E_kin/m)",{{"m Ruhemasse >0","kg","kg"},{"E_kin","J","eV"}}}
};
#endif
}
std::vector<NativeCategory> pdfCategories(){return {{"Q7_PHYSICS","Quanten/Atom: PDF-Ergaenzungen"}};}
std::vector<Workflow> pdfCatalog(const std::string& category){
  std::vector<Workflow> result;
#ifndef PHYSIK_DATA_CATALOG
  if(category=="Q7_PHYSICS")for(size_t i=0;i<16;++i){const auto& s=specs[i];Workflow w;
    w.calculation={s.title,s.formula,"Ergebnis","",ids[i],s.parameters};result.push_back(std::move(w));}
#else
  (void)category;
#endif
  return result;
}
bool pdfCalculate(const std::string& id,const std::vector<double>& v,NativeResult& r,std::string& error){
  r={};error.clear();
  const auto found=std::find(std::begin(ids),std::end(ids),id);
  if(found==std::end(ids)){error="Unbekannte PDF-Rechnung";return false;}
  const size_t op=found-std::begin(ids);
  if(v.size()!=arities[op]){error="Falsche Anzahl Eingaben";return false;}
  for(double x:v)if(!std::isfinite(x)){error="Nicht endliche Eingabe";return false;}
  r={};double x=v[0],y=v.size()>1?v[1]:0,z=v.size()>2?v[2]:0,a=0;
  const char* name="Ergebnis";const char* unit="";const char* note="";bool valid=true;
  switch(op){
    case 0:valid=x>=0;a=x/light/light;name="m_eq";unit="kg";note="Nur E/c^2; Photon-Ruhemasse ist null. Keine massive Teilchenrechnung.";break;
    case 1:valid=x>=0;a=std::sqrt(2*electronMass*charge)*std::sqrt(x);valid=valid&&a/electronMass<.1*light;name="p";unit="kg*m/s";note="Elektron aus Ruhe, nichtrelativistisch v<0.1c.";break;
    case 2:valid=x>=0&&y>0;a=std::atan2(x,y)/2;name="theta";unit="rad";note="Ebener Schirm: Glanzwinkel theta, Streuwinkel 2theta. R ist Radius.";break;
    case 3:valid=x>0&&y>=0;a=y/x;name="sigma_v";unit="m/s";note="Gleiche Komponente, konstante Masse, nichtrelativistische Standardabweichungen.";break;
    case 4:valid=x>=0&&y>=0&&z>0;a=(x/planck)*(z/light)*y;name="N_ph";unit="1";note="Monochromatisches Licht, passende zeitlich gemittelte Leistung.";break;
    case 5:valid=whole(x);a=x*planck/(2*pi);name="L_Bohr";unit="J*s";note="Historisches Bohr-Modell; keine reale Elektronenbahn.";break;
    case 6:valid=x>0;a=std::sqrt((charge/(4*pi*eps0))*(charge/electronMass)/x);valid=valid&&a<.1*light;name="v_Bohr";unit="m/s";note="Nur Wasserstoff, klassische Kreisbahn. Quantenbedingung zusaetzlich pruefen.";break;
    case 7:valid=whole(x)&&whole(y)&&x>y;a=light*rydberg*((x-y)/x)*((x+y)/x)/y/y;name="f";unit="Hz";note="Wasserstoff mit unendlich schwerem Kern; R_inf, nicht exakt der gerundete 13.6-eV-Schulwert.";break;
    case 8:valid=x>=y&&y>=0;a=x-y;name="E_kin,nach";unit="J";note="Ein erlaubter Anregungsstoss, schweres Atom, Rueckstoss vernachlaessigt.";break;
    case 9:valid=x>=0;a=x;name="E_kin,min";unit="J";note="Nur notwendige Mindestenergie! Tatsaechlich E_kin>=Delta_E, nicht eindeutig bestimmt.";break;
    case 10:valid=x>0;a=-(charge/(4*pi*eps0))*charge/x;name="E_pot,C";unit="J";note="Elektron-Proton-System, Energie-Nullpunkt bei unendlichem Abstand.";break;
    case 11:valid=x<0;a=-x/2;name="E_kin,Bohr";unit="J";note="Gebundene Coulomb-Kreisbahn; quantenmechanisch nur stationaere Erwartungswerte.";break;
    case 12:valid=x<0;a=x/2;name="E_Bohr";unit="J";note="Gebundene Coulomb-Kreisbahn: Gesamtenergie negativ, E_Bohr=-E_kin.";break;
    case 13:valid=whole(x)&&y>0;a=(x/2)*y;name="L_Laser";unit="m";note="Idealer linearer Resonator; Wellenlaenge im Medium, Spiegelphasen vernachlaessigt.";break;
    case 14:valid=x>=0&&y>=0;a=x*y;name="E_Puls";unit="J";note="P ueber genau diese Pulsdauer mitteln; Spitzenleistung nur fuer Rechteckpuls.";break;
    case 15:valid=x>0&&y>=0;a=std::sqrt(2.0)*std::sqrt(y)/std::sqrt(x);valid=valid&&a<.1*light;name="v";unit="m/s";note="Massives Teilchen, nichtrelativistisch v<0.1c; keine Photonen-Ersatzmasse.";break;
  }
  const bool positive=(op==0&&x>0)||(op==3&&y>0)||(op==4&&x>0&&y>0)||(op>=10&&op<=13)||(op==14&&x>0&&y>0)||(op==15&&y>0);
  if(!valid||!std::isfinite(a)||(positive&&a==0)){error=PHYSIK_NOTE(73, "Eingaben oder Modellgrenzen verletzt; Hinweise der Formelkarte beachten.");return false;}
  r.values.push_back({name,a,unit});r.note=note;return nativeFinish(r,error);
}
}
