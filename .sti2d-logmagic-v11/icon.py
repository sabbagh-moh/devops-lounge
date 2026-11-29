from pathlib import Path
import sys,struct,zlib,math
w,h=55,56
bg=(248,250,253)
p=[[bg for _ in range(w)] for _ in range(h)]
def rect(x,y,a,b,c):
 for yy in range(max(y,0),min(b,h)):
  for xx in range(max(x,0),min(a,w)):p[yy][xx]=c
def disk(cx,cy,r,c):
 for yy in range(max(cy-r,0),min(cy+r+1,h)):
  for xx in range(max(cx-r,0),min(cx+r+1,w)):
   if (xx-cx)**2+(yy-cy)**2<=r*r:p[yy][xx]=c
rect(8,3,48,53,(213,224,242))
rect(10,4,46,51,(255,255,255))
rect(14,9,42,27,(35,106,223))
for x in range(17,41):p[23][x]=(149,197,255)
for y in range(12,26):p[y][26]=(149,197,255)
for x in range(16,41):
 y=21-int(0.06*(x-26)**2)
 if y in range(12,25):
  p[y][x]=(255,255,255)
  if y+1<25:p[y+1][x]=(255,255,255)
for y in (32,40,47):
 for x in (18,28,38):
  rect(x-3,y-3,x+4,y+3,(225,233,247) if (x,y)!=(38,47) else (62,126,235))
# lower-right equals key and small high-contrast frame
rect(36,46,40,47,(255,255,255))
raw=b''.join(bytes([0])+b''.join(bytes(c) for c in row) for row in p)
def ck(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
Path(sys.argv[1]).write_bytes(b'\x89PNG\r\n\x1a\n'+ck(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+ck(b'IDAT',zlib.compress(raw,9))+ck(b'IEND',b''))
