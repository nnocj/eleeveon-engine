"""Studio real Tk integration; run with a display or xvfb-run."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import tkinter as tk
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.gui import StudioWindow
from studio.core import Project

class StudioGuiTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup); self.base=Path(tmp.name)
        self.root=tk.Tk(); self.addCleanup(self.root.destroy); self.window=StudioWindow(self.root); self.root.update()
    def test_open_preview_and_refresh(self):
        path=self.base/'lab'; Project.create(path,'example.lab','Lab')
        with patch('studio.gui.filedialog.askdirectory',return_value=str(path)): self.window.open()
        self.window.tree.selection_set('main.cpp'); self.root.update(); self.window.select()
        self.assertIn('example.lab',self.window.text.get('1.0','end')); self.assertEqual(str(self.window.text['state']),'disabled')
        (path/'notes.txt').write_text('hello'); self.window.refresh(); self.assertTrue(self.window.tree.exists('notes.txt'))
    def test_new_project(self):
        with patch('studio.gui.simpledialog.askstring',side_effect=['Robotics','example.robotics','Engineering']), patch('studio.gui.filedialog.askdirectory',return_value=str(self.base)):
            self.window.new()
        self.assertEqual(self.window.project.descriptor['id'],'example.robotics'); self.assertTrue((self.base/'example.robotics'/'main.cpp').exists())
    def test_invalid_project_keeps_current(self):
        path=self.base/'lab'; Project.create(path,'example.lab','Lab'); self.window.load(path)
        with patch('studio.gui.filedialog.askdirectory',return_value=str(self.base)),patch('studio.gui.messagebox.showerror') as error: self.window.open(); error.assert_called_once()
        self.assertEqual(self.window.project.root,path)
    def test_scene_edit(self):
        path=self.base/'lab'; Project.create(path,'example.lab','Lab'); self.window.load(path)
        panel=self.window.scene_panel; panel.add('Box'); self.root.update(); self.assertTrue(panel.canvas.find_withtag('obj:'+panel.selected))
        panel.fields['position'][0].delete(0,'end'); panel.fields['position'][0].insert(0,'5'); panel.apply()
        self.window.refresh(); self.assertEqual(panel.scene.objects[0]['position'],[5,0,0]); self.assertEqual(len(panel.tree.get_children()),1)
    def test_terrain_edit_preview_and_reload(self):
        from types import SimpleNamespace
        path=self.base/'terrain'; Project.create(path,'example.terrain','Terrain'); self.window.load(path)
        panel=self.window.terrain_panel; panel.master.select(panel); self.root.update()
        panel.create(); self.root.update(); self.assertTrue(panel.canvas.find_withtag('terrain-cell'))
        x,y,w=panel.bounds; panel.paint(SimpleNamespace(x=x+w/2,y=y+w/2)); self.assertGreater(max(panel.terrain.data['heights']),0)
        self.assertTrue(self.window.scene_panel.canvas.find_withtag('terrain'))
        panel.water.set(True); panel.level.set('1'); panel.environment(); self.assertTrue(self.window.scene_panel.canvas.find_withtag('water'))
        panel.undo(); self.assertFalse(panel.terrain.data['water_enabled']); self.window.refresh(); self.assertGreater(max(panel.terrain.data['heights']),0)
    def test_asset_import_placement_and_material(self):
        path=self.base/'assets'; Project.create(path,'example.assets','Assets'); self.window.load(path)
        source=self.base/'triangle.obj'; source.write_text('v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n')
        assets=self.window.asset_panel; panel=self.window.scene_panel
        assets.import_file(source); assets.place(); self.root.update(); self.assertEqual(panel.scene.objects[0]['kind'],'Model')
        self.assertEqual(len(panel.canvas.find_withtag('obj:'+panel.selected)),3)
        panel.fields['color'][0].delete(0,'end'); panel.fields['color'][0].insert(0,'#ff3300'); panel.apply()
        self.assertEqual(panel.canvas.itemcget(panel.canvas.find_withtag('obj:'+panel.selected)[0],'fill'),'#ff3300')
        panel.duplicate(); self.root.update(); self.assertEqual(len(panel.scene.objects),2)
        texture=self.base/'texture.png'; __import__('PIL.Image',fromlist=['Image']).new('RGB',(2,2),'white').save(texture); assets.import_file(texture); assets.assign(); self.root.update()
        self.assertIsNotNone(panel.scene.objects[1]['material']['texture']); self.window.refresh(); self.assertEqual(len(self.window.asset_panel.library.records),2)
        self.assertEqual(panel.scene.objects[0]['material']['color'],'#ff3300')
    def test_shaded_preview(self):
        from PIL import Image
        path=self.base/'shaded'; Project.create(path,'example.shaded','Shaded'); self.window.load(path)
        panel=self.window.scene_panel; panel.master.select(panel); self.root.update(); panel.add('Box'); panel.shaded.set(True); panel.draw(); self.root.update()
        self.assertTrue(panel.canvas.find_withtag('shaded')); self.assertGreater(panel.preview_image.width(),20)
        tex=self.base/'red.png'; Image.new('RGB',(4,4),'red').save(tex); key=panel.assets.import_file(tex); panel.scene.assign_texture(panel.selected,key); panel.draw(); self.assertTrue(panel.canvas.find_withtag('shaded'))
        panel.shaded.set(False); panel.draw(); self.assertTrue(panel.canvas.find_withtag('obj:'+panel.selected))
if __name__=='__main__': unittest.main()
