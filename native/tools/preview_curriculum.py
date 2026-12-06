"""Render scientific vectors using the device's exact bitmap text glyphs."""
import re
from pathlib import Path
from PIL import Image,ImageDraw
from curriculum_graphics import diagrams

ROOT=Path(__file__).resolve().parents[1]


def main():
    source=(ROOT/"src/small_font.hpp").read_text(encoding="ascii")
    advances=list(map(int,re.search(r"advance\[\]=\{([^}]+)",source)[1].split(",")))
    glyphs=[list(map(lambda x:int(x,16),row.split(","))) for row in re.findall(r"\{(0x[^}]+)\}",source)]
    assert len(advances)==len(glyphs)==95
    folder=ROOT/"build/preview9";folder.mkdir(parents=True,exist_ok=True)
    pages=[];errors=[]
    for sketch in diagrams():
        im=Image.new("RGB",(304,320),"white");draw=ImageDraw.Draw(im)
        for command in sketch.commands:
            args=command.split(" ",6 if command.startswith("L ") else 4)
            if args[0]=="L":
                x,y,xx,yy,raw=map(int,args[1:]);text=None
            else:
                x,y,raw=map(int,args[1:4]);text=args[4]
            word=raw&0xffdf
            color=(((word>>11)&31)*255//31,((word>>5)&63)*255//63,(word&31)*255//31)
            if text is None:draw.line((x,y,xx,yy),fill=color)
            else:
                width=sum(advances[ord(c)-32] for c in text)
                if x<0 or y<0 or x+width>304 or y+16>320:errors.append((sketch.key,x,y,width,text))
                for char in text:
                    index=ord(char)-32
                    for dy,row in enumerate(glyphs[index]):
                        for dx in range(16):
                            if row&(0x8000>>dx):draw.point((x+dx,y+dy),fill=color)
                    x+=advances[index]
        im.save(folder/(sketch.key+".png"));pages.append(im)
    for batch in range((len(pages)+11)//12):
        sheet=Image.new("RGB",(2*324,6*352),"#dddddd")
        for i,im in enumerate(pages[batch*12:(batch+1)*12]):
            x,y=(i%2)*324,(i//2)*352
            sheet.paste(im,(x+10,y+25));ImageDraw.Draw(sheet).text((x+10,y+5),diagrams()[batch*12+i].key,fill="black")
        sheet.save(folder/f"sheet-{batch+1}.png")
    for error in errors:print("CLIPPED:",*error)
    assert not errors,f"{len(errors)} labels outside the device canvas"
    print(f"PASS GRAPHIC PREFLIGHT: {len(pages)} exact-font diagrams")


if __name__=="__main__":main()
