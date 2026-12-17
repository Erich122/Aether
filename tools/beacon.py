"""Generate the original demo mesh, UV atlas and both glTF containers."""
import json, math, struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1] / "assets"
atlas = Image.new("RGB", (1024, 1024), "#112534")
d = ImageDraw.Draw(atlas)
for i in range(0, 1024, 16):
    d.line((i, 0, i, 1024), "#223947", 2)
for y in [70, 255, 768, 940]:
    d.rectangle((0,y,1024,y+11), "#7bfce7")
    d.rectangle((0,y+14,1024,y+22), "#567c88")
for x in range(0,1024,64):
    d.rounded_rectangle((x+4,130,x+60,205),7,"#ff7236")
    d.rounded_rectangle((x+4,810,x+60,892),7,"#f28634")
    for j in range(3):
        d.rectangle((x+9+j*16,710,x+17+j*16,742),"#a7c7c7")
d.rectangle((0,325,1024,680),"#eee6cc")
d.rectangle((0,361,1024,505),"#ed5926")
for x in range(0,1024,128):
    d.line((x,325,x,680),"#344651",3)
    for y in (345,652):
        d.ellipse((x+9,y,x+16,y+7),"#273c44")
    for j in range(6):
        d.line((x+j*13+11,627,x+j*13+24,598),"#243948",6)
try:
    f=ImageFont.truetype("C:/Windows/Fonts/consolab.ttf",38)
    for x in range(0,1024,256):
        d.text((x+12,535),"AETHER 07",fill="#182938",font=f)
except OSError:
    pass
atlas.save(root/"Beacon.png")
image=(root/"Beacon.png").read_bytes()
profile=[(0,-1.5),(.36,-1.45),(.4,-1.29),(.4,-1.1),(.72,-.83),(.78,-.59),(.78,.59),(.72,.83),(.4,1.1),(.4,1.29),(.36,1.45),(0,1.5)]
positions,uvs,normals=[],[],[]
for j,((r,y),(R,Y)) in enumerate(zip(profile,profile[1:])):
    for i in range(32):
        for u,v in [(0,0),(1,0),(1,1),(0,0),(1,1),(0,1)]:
            k=(i+u)/32
            a=k*math.tau
            radius=R if v else r
            h=Y if v else y
            positions.append((radius*math.cos(a),h,-radius*math.sin(a)))
            norm=math.hypot(Y-y,R-r)
            normals.append(((Y-y)*math.cos(a)/norm,(r-R)/norm,-(Y-y)*math.sin(a)/norm))
            uvs.append((k,0.5-h/3))
data=bytearray()
views=[]
accessors=[]
for arr in (positions,normals,uvs):
    raw=b"".join(struct.pack("<"+"f"*len(t),*t) for t in arr)
    accessors.append(dict(bufferView=len(views),componentType=5126,count=len(arr),type="VEC"+str(len(arr[0]))))
    views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(raw)))
    data.extend(raw)
accessors[0].update(min=[-.78,-1.5,-.78],max=[.78,1.5,.78])
doc=dict(asset=dict(version="2.0"),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(mesh=0)],
    meshes=[dict(primitives=[dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2),material=0)])],
    materials=[dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=0),metallicFactor=.27,roughnessFactor=.36))],
    textures=[dict(source=0)],images=[dict(uri="Beacon.png")],accessors=accessors,bufferViews=views,
    buffers=[dict(uri="Beacon.bin",byteLength=len(data))])
(root/"Beacon.bin").write_bytes(data)
(root/"Beacon.gltf").write_text(json.dumps(doc,indent=2))
doc["images"]=[dict(bufferView=len(views),mimeType="image/png")]
views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(image)))
data.extend(image)
doc["buffers"]=[dict(byteLength=len(data))]
head=json.dumps(doc).encode()
head+=b" "*(-len(head)%4)
data.extend(bytes(-len(data)%4))
(root/"Beacon.glb").write_bytes(struct.pack("<4sIIII",b"glTF",2,28+len(head)+len(data),len(head),0x4e4f534a)+head+struct.pack("<II",len(data),0x004e4942)+data)

