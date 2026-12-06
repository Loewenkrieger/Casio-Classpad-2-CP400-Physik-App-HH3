"""Own mathematical diagrams, in the device's existing vector command format."""
import math

BLACK, GREY, LIGHT = 0, 33808, 50712


class Sketch:
    def __init__(self, key, title, caption="Eigenes Schema; keine Originalmessung."):
        self.key, self.title, self.caption = "b9_"+key, title, caption
        self.commands = []

    def line(self, x, y, xx, yy, color=BLACK):
        self.commands.append(f"L {round(x)} {round(y)} {round(xx)} {round(yy)} {color}")

    def text(self, x, y, value, color=BLACK):
        assert value.isascii() and "\n" not in value
        self.commands.append(f"T {round(x)} {round(y)} {color} {value}")

    def arrow(self, x, y, xx, yy, color=BLACK):
        self.line(x, y, xx, yy, color)
        a = math.atan2(yy-y, xx-x)
        for turn in (-.45, .45):
            self.line(xx, yy, xx-7*math.cos(a+turn), yy-7*math.sin(a+turn), color)

    def rect(self, x, y, w, h, color=BLACK):
        for a,b,c,d in [(x,y,x+w,y),(x+w,y,x+w,y+h),(x+w,y+h,x,y+h),(x,y+h,x,y)]:
            self.line(a,b,c,d,color)

    def curve(self, points, color=BLACK):
        points=list(points)
        for p,q in zip(points,points[1:]):
            self.line(*p,*q,color)

    def ellipse(self, x, y, rx, ry, color=BLACK):
        self.curve(((x+rx*math.cos(i*math.tau/96),y+ry*math.sin(i*math.tau/96)) for i in range(97)),color)

    def dashed(self,x,y,xx,yy,color=GREY):
        n=max(1,math.ceil(math.hypot(xx-x,yy-y)/5))
        for i in range(0,n,2):
            j=min(i+1,n)
            self.line(x+(xx-x)*i/n,y+(yy-y)*i/n,x+(xx-x)*j/n,y+(yy-y)*j/n,color)

    def plot(self, func, x=30, y=140, w=250, h=65, lo=0, hi=1, color=BLACK, points=240):
        self.curve(((x+w*i/points,y-h*func(lo+(hi-lo)*i/points)) for i in range(points+1)),color)

    def axes(self,x,y,w,h,xlabel,ylabel,above=False):
        self.arrow(x,y,x+w,y);self.arrow(x,y+8,x,y-h)
        if xlabel:self.text(x+max(0,w-max(90,8*len(xlabel))),y-22 if above else y+12,xlabel)
        self.text(4,y-h-24,ylabel)

    def payload(self):
        return ("\n".join(self.commands)+"\n").encode("ascii")


def diagrams():
    result=[]
    def page(key,title,caption="Eigenes Schema; keine Originalmessung."):
        s=Sketch(key,title,caption);result.append(s);return s

    for space in (False,True):
        s=page("wave_space" if space else "wave_time","Ortsdiagramm t=0" if space else "Zeitdiagramm x=0",
               "Mathematische Sinuskurve: A=5 cm, T=2 s, c_W=2 m/s, phi0=0.")
        s.text(8,8,"t = 0 s fest" if space else "x = 0 m fest")
        s.axes(35,140,245,80,"x / m" if space else "t / s","y / cm",above=True)
        s.plot(lambda u:(-1 if space else 1)*math.sin(math.tau*u),35,140,232,65)
        for i,label in enumerate(["0","1","2","3","4"] if space else ["0","0.5","1","1.5","2"]):
            xx=35+58*i;s.line(xx,137,xx,144);s.text(xx-5,160,label)
        s.text(8,65,"+5");s.text(8,198,"-5")
        s.arrow(35,235,267,235);s.arrow(267,235,35,235)
        s.text(75,248,"lambda = 4 m" if space else "T = 2 s")
        s.text(8,282,"A = 5 cm; Berg-Tal = 10 cm")

    s=page("phasors","Phase an verschiedenen Orten")
    s.text(8,8,"Gleicher Zeitpunkt, Welle nach +x")
    for i,(a,label) in enumerate([(0,"x"),(-math.pi/2,"x+l/4"),(-math.pi,"x+l/2"),(-math.tau,"x+l")]):
        xx=39+74*i;s.ellipse(xx,110,27,27,GREY);s.dashed(xx-30,110,xx+30,110)
        s.arrow(xx,110,xx+25*math.cos(a),110-25*math.sin(a));s.text(xx-30,155,label)
    s.text(8,207,"l steht hier fuer lambda.")
    s.text(8,235,"Projektion nach oben: y = A sin(phi)")
    s.text(8,263,"Delta_phi = -2 pi Delta_x / l")
    s=page("phasor_sum","Vektorsumme gleicher Frequenzen")
    s.axes(50,220,235,160,"Bezugsachse","Projektion y")
    s.arrow(50,220,145,220);s.arrow(145,220,200,100,GREY);s.arrow(50,220,200,100)
    s.dashed(200,100,50,100);s.text(92,225,"A1");s.text(210,145,"A2");s.text(92,125,"A_res")
    s.text(8,275,"Nur gleiche omega: feste Summenphase")

    s=page("paths","Zwei Quellen und ein Beobachter")
    for yy,name in [(70,"Q1"),(230,"Q2")]:
        s.ellipse(45,yy,5,5);s.text(8,yy-27,name);s.arrow(51,yy,265,145)
    s.ellipse(265,145,5,5);s.text(273,145,"P");s.text(140,70,"s1");s.text(140,205,"s2")
    s.text(8,268,"Delta_s = s2 - s1")
    s.text(8,291,"Phase = Quelle - 2 pi Delta_s/lambda")
    s=page("interference_equal","Gleiche Frequenz: Phasenlage")
    for yy,phase,title in [(90,0,"in Phase: A_res=2A"),(225,math.pi,"Gegenphase: A_res=0")]:
        s.text(8,yy-65,title);s.line(25,yy,285,yy,GREY)
        s.plot(lambda u:math.sin(math.tau*u),25,yy,255,22,color=GREY)
        s.plot(lambda u,p=phase:math.sin(math.tau*u)+math.sin(math.tau*u+p),25,yy,255,22)
    s.text(8,287,"Grau: Einzelwelle; schwarz: Summe")
    s=page("beat_inputs","Schwebung: beide Eingangssignale","Modellbeispiel mit Anfangsphasen null.")
    for yy,f,a in [(95,440,.1),(225,432,.3)]:
        s.text(8,yy-65,f"f = {f} Hz; A = {a} mm");s.line(25,yy,285,yy,GREY)
        s.plot(lambda t,f=f,a=a:(a/.3)*math.sin(math.tau*f*t),25,yy,255,35,0,.025,points=600)
        s.text(25,yy+42,"0");s.text(200,yy+42,"25 ms")
    for unequal in (False,True):
        a,b=(1,3) if unequal else (1,1)
        scale=a+b
        s=page("beat_unequal" if unequal else "beat_equal","Schwebung: ungleiche Amplituden" if unequal else "Schwebung: gleiche Amplituden",
               f"Modell: f1=440 Hz, f2=432 Hz, A1=0.1 mm, A2={0.3 if unequal else 0.1} mm.")
        s.text(8,8,"y / mm; Huelle grau")
        s.line(25,150,285,150,GREY)
        s.plot(lambda t:(a*math.sin(math.tau*440*t)+b*math.sin(math.tau*432*t))/scale,25,150,255,70,0,.25,points=2000)
        for sign in (-1,1):
            s.plot(lambda t,sg=sign:sg*math.sqrt(a*a+b*b+2*a*b*math.cos(math.tau*8*t))/scale,25,150,255,70,0,.25,color=GREY)
        s.text(25,230,"0");s.text(130,230,"125");s.text(242,230,"250 ms")
        s.arrow(25,265,152,265);s.arrow(152,265,25,265);s.text(55,282,"T_S = 125 ms")

    s=page("slit_geometry","d, b, L und einseitiges x")
    for y1,y2 in [(45,88),(115,175),(202,240)]:s.line(55,y1,55,y2)
    s.line(265,30,265,240);s.dashed(55,145,265,145);s.arrow(55,145,265,65)
    s.arrow(20,102,20,188);s.arrow(20,188,20,102);s.text(4,139,"d")
    s.line(45,88,65,88);s.line(45,115,65,115);s.text(67,92,"b")
    s.arrow(280,145,280,65);s.text(285,100,"x")
    s.text(135,122,"theta")
    s.arrow(55,255,265,255);s.arrow(265,255,55,255);s.text(150,267,"L")
    s.text(8,294,"d: Mittenabstand; b: Oeffnungsbreite")
    s=page("slit_envelope","Interferenz unter der Spalthuelle","Mathematisches Fernfeldmodell, b/d=0.2; senkrechter Einfall, gleiche Spalte.")
    s.axes(25,240,260,190,"sin(theta) / (lambda/b)","I / I(0)")
    def envelope(u):return (math.sin(math.pi*u)/(math.pi*u))**2 if u else 1
    s.plot(envelope,25,240,255,160,-2,2,color=GREY,points=500)
    s.plot(lambda u:envelope(u)*math.cos(5*math.pi*u)**2,25,240,255,160,-2,2,points=1000)
    s.text(22,268,"-2");s.text(145,268,"0");s.text(268,268,"2")
    s.text(8,294,"Grau: Huelle; schwarz: Doppelspalt")

    s=page("roemer","Roemer: Aenderung des Lichtwegs")
    s.ellipse(35,100,14,14);s.text(8,55,"Io/Jupiter")
    s.ellipse(180,100,8,8);s.ellipse(275,180,8,8)
    s.arrow(50,100,170,100);s.arrow(50,105,265,177,GREY)
    s.text(142,125,"Erde nah");s.text(218,204,"fern")
    s.text(8,252,"Delta_s: Differenz der Wege")
    s.text(8,281,"c = Delta_s / Delta_t")
    s=page("fizeau","Fizeau: erste Verdunkelung")
    s.text(8,12,"Quelle     Zahnrad        Spiegel")
    s.ellipse(112,105,30,30)
    for i in range(12):
        a=i*math.tau/12;s.line(112+30*math.cos(a),105+30*math.sin(a),112+39*math.cos(a),105+39*math.sin(a))
    s.line(274,65,274,160);s.arrow(15,96,266,96);s.arrow(265,120,15,120,GREY)
    s.text(12,160,"Rueckweg trifft benachbarten Zahn")
    s.arrow(112,200,274,200);s.arrow(274,200,112,200);s.text(175,213,"d")
    s.text(8,253,"Delta_t = 2d/c = 1/(2 N f_rot)");s.text(8,282,"c = 4 d N f_rot")
    s=page("foucault","Foucault: Drehung und Messbild")
    s.text(8,8,"Drehspiegel           fester Spiegel")
    s.line(85,75,115,125);s.line(275,55,275,145)
    s.arrow(15,100,90,100);s.arrow(108,94,270,94);s.arrow(270,112,114,112,GREY)
    s.arrow(102,115,35,215);s.dashed(100,115,55,220)
    s.line(15,225,100,225);s.text(10,239,"Bild: Delta_x")
    s.text(158,149,"d (einfach)");s.text(8,273,"Normalendrehung alpha; Strahl 2alpha")
    s.text(8,295,"c ~ 4 d L omega / Delta_x")
    s=page("pulse","Pulsmethode: Abstand statt Breite")
    s.axes(25,215,260,180,"Zeit / ns","Detektorsignal (Schema)")
    for lo in (10,90):
        s.curve([(25+lo*2,215),(25+lo*2,95),(25+(lo+25)*2,95),(25+(lo+25)*2,215)])
    s.arrow(45,65,205,65);s.arrow(205,65,45,65);s.text(70,35,"80 ns Abstand")
    s.text(8,250,"Pulsbreite 25 ns; 50 ns/cm")
    s.text(8,277,"d = c Delta_t/2 = 11.99 m")
    s=page("phase_method","Phase der Intensitaetsmodulation")
    for yy,phi,label in [(100,0,"Referenz"),(225,-math.pi/2,"verzoegert")]:
        s.text(8,yy-65,label);s.line(25,yy,285,yy,GREY)
        s.plot(lambda t,p=phi:math.sin(math.tau*t+p),25,yy,255,38,0,2)
    s.text(8,282,"Delta_t = Delta_phi / (2 pi f_mod)")
    s.text(8,302,"Nur bei bekannter Periodenzuordnung")

    s=page("holo_record","Holografie: Aufnahme")
    s.text(8,8,"Kohaerente Teilstrahlen eines Lasers")
    s.arrow(10,155,90,155);s.line(82,140,103,170);s.text(8,177,"Laser")
    s.arrow(95,150,95,60);s.arrow(95,60,265,60);s.arrow(265,60,265,205)
    s.arrow(101,155,165,155);s.ellipse(175,155,10,15);s.arrow(186,160,255,213)
    s.line(245,230,282,194);s.text(177,242,"Fotoplatte")
    s.text(115,31,"Referenz");s.text(130,180,"Objekt");s.text(8,287,"Interferenz speichert relative Phase")
    s=page("holo_play","Holografie: Wiedergabe")
    s.arrow(12,30,132,70);s.line(140,70,140,210);s.text(90,235,"Hologramm")
    for yy,out in [(90,20),(140,140),(190,260)]:
        s.arrow(140,yy,280,out);s.dashed(140,yy,40,140)
    s.ellipse(40,140,3,3);s.text(8,165,"virtuelles");s.text(8,186,"Bild")
    s.text(205,268,"zum Auge");s.text(8,295,"Rekonstruierte Objektwellenfront")
    s=page("holo_depth","Punkthologramm: Zentrum und Tiefe")
    for xx,radii in [(80,[10,23,33,41]),(225,[10,18,24,29,34,38,42])]:
        for r in radii:s.ellipse(xx,125,r,r)
    s.text(30,195,"Tiefe 1");s.text(185,195,"Tiefe 2")
    s.text(8,245,"Andere Tiefe: andere Ringabstaende")
    s.text(8,273,"Seitliche Lage: anderes Ringzentrum")
    s=page("michelson","Michelson: zwei Hin-und-Rueckwege")
    s.arrow(8,155,135,155);s.line(125,140,150,170)
    s.line(95,45,180,45);s.line(267,115,267,190)
    s.arrow(132,147,132,52);s.arrow(145,52,145,145,GREY)
    s.arrow(148,150,260,150);s.arrow(260,165,151,165,GREY)
    s.arrow(139,177,139,240);s.text(108,250,"Schirm")
    s.text(8,8,"Spiegel 1");s.text(190,85,"Spiegel 2")
    s.arrow(244,205,287,205);s.text(232,220,"Delta_x")
    s.text(8,287,"2 abs(Delta_x) = N lambda")
    s=page("newton_section","Newton: Querschnitt am Kontakt")
    s.text(8,8,"Linse auf ebener Glasplatte")
    s.curve(((x,150-(x-152)**2/200) for x in range(25,280)))
    s.line(25,150,280,150);s.line(25,162,280,162)
    for xx in (60,110,195,245):s.arrow(xx,25,xx,55)
    s.text(104,178,"Kontakt: d=0");s.text(14,213,"Luftschicht d ~ r^2/(2 R)")
    s.text(8,252,"Reflexion: ein relativer pi-Sprung")
    s.text(8,282,"Zentrum ideal dunkel")
    s=page("newton_top","Newton: dunkle Ringe in Reflexion","Geometrische Ringradien r_m proportional sqrt(m), ideale Luftschicht.")
    for m in range(1,8):s.ellipse(152,140,math.sqrt(m)*32,math.sqrt(m)*32)
    s.ellipse(152,140,2,2);s.text(8,255,"r_m^2 = m lambda R; m = 0,1,2,...")
    s.text(8,283,"Abstaende in r werden kleiner")
    s=page("lcd","LCD: Beispiel verdrillter Zelle")
    for yy,active in [(90,False),(225,True)]:
        s.text(8,yy-58,"U=0: hell" if not active else "U gross: dunkel")
        for xx,label in [(45,"P"),(140,"LC"),(235,"A")]:
            s.rect(xx-14,yy-20,28,40);s.text(xx-10,yy+30,label)
        s.arrow(7,yy,30,yy);s.line(36,yy,54,yy);s.arrow(62,yy,115,yy)
        s.line(235,yy-13,235,yy+13)
        if not active:s.line(140,yy-13,140,yy+13);s.arrow(160,yy,213,yy);s.arrow(254,yy,290,yy)
        else:s.line(132,yy,150,yy);s.arrow(160,yy,213,yy);s.text(261,yy-6,"X")
    s.text(8,292,"P: Polarisator, LC: Zelle, A: Analysator")
    s=page("optical_activity","Optische Aktivitaet: Referenz/Probe")
    s.text(8,8,"Polarisator -> Kuevette -> Analysator")
    for yy,name,angle in [(95,"Referenz",0),(225,"Probe",math.pi/6)]:
        s.text(8,yy-48,name);s.rect(65,yy-25,70,50);s.arrow(8,yy,58,yy);s.arrow(143,yy,204,yy)
        s.ellipse(241,yy,28,28);s.line(241-25*math.sin(angle),yy-25*math.cos(angle),241+25*math.sin(angle),yy+25*math.cos(angle))
    s.text(8,282,"Vergleich der Dunkelstellungen: beta")

    s=page("multislit_paths","Pfadlaengen am ersten Hauptmaximum")
    for i in range(6):
        yy=45+31*i;s.arrow(35,yy,130+8*i,yy);s.text(8,yy-7,str(i));s.text(184,yy-7,"l0" if not i else f"l0+{i} lambda")
    s.text(8,256,"N gleich gewichtete Pfade")
    s.text(8,285,"sigma_l = lambda sqrt((N^2-1)/12)")
    s=page("multislit_peaks","2 und 6 Spalte: gleiches Hauptmaximum","Mathematischer idealer Mehrfachspaltfaktor, jeweils auf Peakhoehe 1 normiert.")
    s.axes(25,230,260,175,"Phasenabstand / 2pi","I / I_max")
    def peak(u,n):
        a=math.pi*u
        return (math.sin(n*a)/(n*math.sin(a)))**2 if abs(a)>1e-12 else 1
    s.plot(lambda u:peak(u,2),25,230,255,150,-.55,.55,GREY,500)
    s.plot(lambda u:peak(u,6),25,230,255,150,-.55,.55,BLACK,500)
    s.text(8,275,"Grau: 2; schwarz: 6 Spalte")
    s.text(8,297,"Lage bleibt; Breite nimmt ab")
    s=page("nickel_setup","Davisson-Germer: Winkel zur Normalen")
    s.line(45,160,255,160);s.text(60,180,"Nickeloberflaeche")
    s.arrow(150,20,150,150);s.dashed(150,160,150,270)
    s.arrow(150,160,246,78);s.ellipse(249,75,8,8);s.text(195,40,"Detektor")
    s.curve(((150+43*math.cos(a),160+43*math.sin(a)) for a in [-math.pi/2+i*math.radians(50)/30 for i in range(31)]))
    s.text(165,94,"phi");s.text(8,244,"Oberflaechenmodell: d sin(phi)=lambda")
    s.text(8,274,"Nicht der Bragg-Glanzwinkel theta")
    s=page("nickel_curve","Nickel: schematische Winkelverteilung")
    s.axes(28,235,255,170,"phi / Grad","Zaehlrate (relativ)")
    s.plot(lambda x:.12+.85*math.exp(-((x-50.9)/8)**2),28,235,250,145,0,90)
    s.text(160,65,"~51 Grad");s.text(8,280,"U=54 V: lambda ~167 pm")

    for n in (2,4):
        s=page(f"box_n{n}",f"Topf n={n}: psi und Dichte","Mathematische normierte Funktionen, u=x/L; Skalierung psi*sqrt(L), rho*L.")
        s.text(8,5,f"n={n}, u=x/L; Waende bei 0 und 1")
        s.text(8,32,"psi sqrt(L)");s.line(30,105,280,105,GREY)
        s.plot(lambda u:math.sin(n*math.pi*u),30,105,245,37)
        s.text(8,162,"rho L = 2 sin(n pi u)^2");s.line(30,265,280,265,GREY)
        s.plot(lambda u:math.sin(n*math.pi*u)**2,30,265,245,60)
        for j in range(n+1):
            xx=30+245*j/n;s.dashed(xx,187,xx,267,LIGHT)
        s.text(25,282,"0");s.text(137,282,"1/2");s.text(265,282,"1")
    s=page("radial_curves","Radiale Dichten: Modellkurven","Eigene qualitative Kurven; keine berechneten Coulomb-Eigenfunktionen.")
    curves=[(25,100,"Kein Knoten",lambda u:36*u*u*math.exp(-10*u)),
            (170,100,"Ein Knoten",lambda u:360*u*u*(u-.3)**2*math.exp(-9*u)),
            (25,235,"Wachsend",lambda u:.85*u*u),
            (170,235,"Grenzwert > 0",lambda u:.5*(1-math.exp(-7*u)))]
    for xx,yy,label,curve in curves:
        s.arrow(xx,yy,xx+110,yy);s.arrow(xx,yy,xx,yy-65);s.text(xx,yy-90,label)
        s.plot(curve,xx,yy,100,50)
        s.text(xx+105,yy+5,"r")
    s.text(8,281,"Unten: nicht normierbar")
    s=page("model_energies","Topf und H: verschiedene Nullpunkte")
    s.text(8,8,"Topf E/E1");s.text(170,8,"H-Atom E/eV")
    for value in (1,4,9):
        yy=250-value*20;s.line(20,yy,115,yy);s.text(120,yy-8,str(value))
    s.line(20,270,130,270,GREY);s.text(23,283,"0 im Topf")
    s.line(175,60,285,60,GREY);s.text(170,34,"0: Ionisation")
    for n in (1,2,3):
        e=-13.6/n**2;yy=60-e*13;s.line(175,yy,250,yy);s.text(255,yy-6,"n="+str(n))
    s.text(162,282,"E_n=-13.6/n^2")

    s=page("neon_curve","Neon: schematische Maxima","Synthetische Modellkurve; keine Messwerte.")
    s.axes(25,235,260,165,"U_B / V","I_A (Schema)")
    maxima=[17,35,53]
    s.plot(lambda u:.08+sum(.8*math.exp(-((u-a)/3)**2) for a in maxima),25,235,255,145,0,60,points=500)
    for a in maxima:
        xx=25+255*a/60;s.dashed(xx,90,xx,240);s.text(xx-24,267,str(a))
    s.text(8,296,"Abstand im Modell: 18 V")
    s=page("neon_levels","Neon: sichtbarer Teiluebergang")
    s.text(8,8,"Zustandsgruppen, nicht massstaeblich")
    for yy,name in [(60,"3p"),(140,"3s"),(260,"Grundzustand")]:
        s.line(80,yy,280,yy);s.text(8,yy-7,name)
    s.arrow(110,255,110,65,GREY);s.arrow(210,65,210,135);s.arrow(240,147,240,255,GREY)
    s.text(115,88,"sichtbar");s.text(8,287,"Gesamte Anregung != sichtbares Photon")
    s=page("neon_layers","Franck-Hertz: leuchtende Zonen")
    s.rect(30,80,250,100)
    for xx in (90,160,230):
        for j in range(5):s.line(xx+j*2,86,xx+j*2,174,GREY)
    s.arrow(38,130,265,130);s.text(8,28,"Elektronen im Beschleunigungsfeld")
    s.text(8,207,"Zonen: wiederholte Anregung")
    s.text(8,253,"Positionen nur schematisch")
    s.text(8,282,"Abregung sendet Licht aus")
    s=page("sodium_setup","Resonanzabsorption: Na in Flamme")
    s.rect(12,125,50,35);s.text(8,170,"Lampe");s.ellipse(155,140,17,42)
    s.line(278,80,278,220);s.text(232,235,"Schirm");s.arrow(65,140,132,140);s.arrow(175,140,270,140,GREY)
    for xx,yy in [(115,60),(202,55),(217,215)]:s.arrow(155,138,xx,yy,GREY)
    s.text(95,13,"Natriumatome");s.text(8,280,"Absorption; Reemission auch seitlich")
    s=page("sodium_spectrum","Dunkle Na-Linien im breiten Spektrum")
    s.axes(25,235,260,175,"lambda / nm","I / I_Hintergrund")
    s.plot(lambda u:.88-.65*math.exp(-((u-589)/.20)**2)-.55*math.exp(-((u-589.6)/.20)**2),25,235,255,155,587,592,points=600)
    s.text(23,268,"587");s.text(115,268,"589");s.text(250,268,"592")
    s.text(8,291,"Schema des Dubletts; nicht Messdaten")
    s=page("xray_levels","Charakteristische Linien: Zielschale")
    for yy,name in [(60,"N"),(100,"M"),(170,"L"),(250,"K")]:
        s.line(40,yy,280,yy);s.text(8,yy-8,name)
    s.arrow(85,174,85,245);s.arrow(160,104,160,245);s.arrow(235,104,235,165)
    s.text(55,270,"K-alpha");s.text(143,270,"K-beta");s.text(205,192,"L-alpha")
    s.text(8,8,"E nach oben; Schalenmodell")
    s=page("xrf","XRF: Probe und Elementspektrum")
    s.arrow(12,40,120,90);s.rect(115,90,55,30);s.arrow(170,95,260,45)
    s.text(8,8,"Roentgen");s.text(110,127,"Probe");s.text(216,14,"Detektor")
    s.axes(25,265,260,85,"E_ph","Zaehlrate")
    s.plot(lambda e:.04+.8*math.exp(-((e-.3)/.025)**2)+.5*math.exp(-((e-.7)/.03)**2),25,265,255,70,points=500)
    s.text(8,296,"Peaklagen: Elemente; Anteile: kalibrieren")
    s=page("atom_history","Modelle und ihre Beobachtungsbasis")
    for i,(title,reason) in enumerate([("Demokrit","Teilbarkeit: philosophische Idee"),("Dalton","Massenverhaeltnisse"),("Thomson","Elektronennachweis"),("Rutherford","Streuversuch"),("Bohr","Wasserstoff-Linienspektrum")]):
        yy=8+i*61;s.text(32,yy,title);s.text(32,yy+20,reason,GREY)
        if i<4:s.arrow(16,yy+10,16,yy+60)
    s=page("dalton","Mehrfache Proportionen: Beispiel 1:2")
    for yy,number,title in [(85,1,"AB"),(200,2,"AB2")]:
        s.text(8,yy-50,title);s.ellipse(85,yy,22,22);s.text(80,yy-7,"A")
        for j in range(number):s.ellipse(150+65*j,yy,18,18,GREY);s.text(145+65*j,yy-7,"B")
    s.text(8,253,"Gleiche A-Masse: B-Massen 1 : 2")
    s.text(8,282,"Stueckzahlmodell, nicht Atomstruktur")
    assert len({s.key for s in result})==len(result)
    return result
