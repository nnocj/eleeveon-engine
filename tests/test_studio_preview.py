import sys,unittest,tempfile,struct,json,base64,io
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from studio.core import Project
from studio.assets import Assets,default_material
from studio.preview import render,decode_texture
from PIL import Image

def document():
    data=struct.pack('<9f6f3H',0,0,0,1,0,0,0,1,0,0,0,1,0,0,1,0,1,2)
    doc={'asset':{'version':'2.0'},'buffers':[{'byteLength':len(data)}],'bufferViews':[{'buffer':0,'byteOffset':0,'byteLength':36},{'buffer':0,'byteOffset':36,'byteLength':24},{'buffer':0,'byteOffset':60,'byteLength':6}],'accessors':[{'bufferView':0,'componentType':5126,'count':3,'type':'VEC3'},{'bufferView':1,'componentType':5126,'count':3,'type':'VEC2'},{'bufferView':2,'componentType':5123,'count':3,'type':'SCALAR'}],'meshes':[{'primitives':[{'attributes':{'POSITION':0,'TEXCOORD_0':1},'indices':2}]}],'nodes':[{'translation':[2,3,4],'mesh':0}],'scenes':[{'nodes':[0]}]}
    return doc,data
class PreviewTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup); self.root=Path(tmp.name); self.a=Assets(Project.create(self.root/'project','test.preview','Preview'))
    def test_gltf(self):
        d,b=document(); d['buffers'][0]['uri']='data:application/octet-stream;base64,'+base64.b64encode(b).decode(); path=self.root/'model.gltf'; path.write_text(json.dumps(d)); k=self.a.import_file(path); self.assertEqual(self.a.model(k)[0][0],(2,3,4)); self.assertEqual(self.a.faces(k)[0][0],(0,(0,1)))
    def test_glb(self):
        d,b=document(); j=json.dumps(d).encode(); j+=b' '*(-len(j)%4); b+=b'\0'*(-len(b)%4); chunks=struct.pack('<II',len(j),0x4e4f534a)+j+struct.pack('<II',len(b),0x004e4942)+b; path=self.root/'m.glb'; path.write_bytes(struct.pack('<4sII',b'glTF',2,len(chunks)+12)+chunks); k=self.a.import_file(path); self.assertEqual(len(self.a.faces(k)),1)
    def test_external_buffer_and_rejection(self):
        d,b=document(); path=self.root/'m.gltf'; (self.root/'mesh.bin').write_bytes(b); d['buffers'][0]['uri']='mesh.bin'; path.write_text(json.dumps(d)); self.a.import_file(path); d['buffers'][0]['uri']='../mesh.bin'; path.write_text(json.dumps(d));
        with self.assertRaises(ValueError): self.a.import_file(path)
    def test_blend_bridge_fixture(self):
        from unittest.mock import patch
        from types import SimpleNamespace
        import subprocess,os
        d,b=document(); j=json.dumps(d).encode(); j+=b' '*(-len(j)%4); b+=b'\0'*(-len(b)%4); chunks=struct.pack('<II',len(j),0x4e4f534a)+j+struct.pack('<II',len(b),0x004e4942)+b
        exe=self.root/'blender'; exe.write_text('fixture'); source=self.root/'model.blend'; source.write_bytes(b'fixture')
        def run(cmd,**kwargs):
            self.assertLess(cmd.index('--disable-autoexec'),cmd.index(str(source))); self.assertEqual(kwargs['timeout'],120)
            Path(cmd[-1]).write_bytes(struct.pack('<4sII',b'glTF',2,len(chunks)+12)+chunks); return SimpleNamespace(returncode=0)
        with patch.dict(os.environ,{'ELEEVEON_BLENDER':str(exe)}),patch.object(subprocess,'run',side_effect=run): k=self.a.import_file(source)
        self.assertEqual(len(self.a.faces(k)),1); self.assertEqual(source.read_bytes(),b'fixture')
    def test_decode_both_and_bad(self):
        for ext,fmt in [('.png','PNG'),('.jpg','JPEG')]:
            path=self.root/('tex'+ext); Image.new('RGB',(8,4),'red').save(path,fmt); k=self.a.import_file(path); self.assertEqual(self.a.texture(k).size,(8,4))
        with self.assertRaises(ValueError): decode_texture(b'\x89PNG\r\n\x1a\nfixture','.png')
    def test_raster_texture_depth(self):
        mat=default_material(); mat['color']='#ffffff'; tex=Image.new('RGB',(2,2),'red'); pts=[(1,1,2),(18,1,2),(1,18,2)]; uv=[(0,0),(1,0),(0,1)]; blue=dict(mat,color='#0000ff'); out,skip=render(20,20,[(pts,uv,mat,tex),([(x,y,z-1) for x,y,z in pts],uv,blue,None)]); r,g,b=out.getpixel((5,5)); self.assertGreater(r,100); self.assertEqual(g+b,0); self.assertEqual(skip,0)
    def test_material_changes_pixels(self):
        mat=default_material(); pts=[(1,1,1),(18,1,1),(1,18,1)]; a,_=render(20,20,[(pts,[None]*3,dict(mat,roughness=0,metallic=1),None)]); b,_=render(20,20,[(pts,[None]*3,dict(mat,roughness=1,metallic=0),None)]); self.assertNotEqual(a.getpixel((5,5)),b.getpixel((5,5)))
if __name__=='__main__':unittest.main()
