from pathlib import Path
import math, struct, zlib, sys
w,h=55,56
bg=(247,249,252)
a=[[bg for x in range(w)] for y in range(h)]
def rect(x0,y0,x1,y1,color):
 for y in range(y0,y1):
  for x in range(x0,x1):
   if 0<=x<w and 0<=y<h:a[y][x]=color
rect(8,4,47,52,(211,222,239))
rect(10,6,45,50,(255,255,255))
rect(13,10,42,27,(65,115,221))
for x in range(15,41):a[22][x]=(212,228,255)
for y in range(13,25):a[y][27]=(212,228,255)
for x in range(15,41):
 y=19-round(0.055*(x-27)**2)
 if 12<=y<=25:a[y][x]=(255,255,255)
for yy in (32,40,47):
 for xx in (17,27,37):
  rect(xx-3,yy-3,xx+4,yy+3,(225,233,246) if xx!=37 or yy!=47 else (85,139,239))
raw=b''.join(bytes([0])+b''.join(bytes(rgb) for rgb in row) for row in a)
def chunk(t,d):
 return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
Path(sys.argv[1]).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
