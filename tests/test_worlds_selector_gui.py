"""Real Tk selector tests. Requires a display (or xvfb-run on Linux)."""
import sys
from pathlib import Path
import tempfile
import time
import tkinter as tk
import unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from applications.worlds.selector.gui import WorldsWindow
from test_worlds_selector import create_manifest,create_runtime

class GuiTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup)
        self.base=Path(tmp.name); self.catalog=self.base/'universes'; self.runtime=self.base/'runtime'
        create_manifest(self.catalog,'zevotu',status='legacy-playable'); create_manifest(self.catalog,'earth')
        self.root=tk.Tk(); self.addCleanup(self.root.destroy)
        self.window=WorldsWindow(self.root,self.catalog,self.runtime); self.root.update()
    def select(self,ident):
        index=next(i for i,u in enumerate(self.window.visible) if u.id==ident)
        self.window.listbox.selection_clear(0,'end'); self.window.listbox.selection_set(index); self.window.select(); self.root.update()
    def test_catalog_search_and_selection(self):
        self.assertEqual(self.window.selected_id,'zevotu'); self.assertEqual(self.window.state['text'],'Build required')
        self.select('earth'); self.assertEqual(self.window.state['text'],'Planned'); self.assertEqual(str(self.window.play['state']),'disabled')
        self.window.search.set('none'); self.assertIsNone(self.window.selected()); self.window.search.set('zev'); self.assertEqual(self.window.selected_id,'zevotu')
    def test_refresh_and_invalid_catalog(self):
        create_manifest(self.catalog,'future'); create_manifest(self.catalog,'bad',planetCount=0)
        self.window.refresh(); self.assertEqual(len(self.window.entries),3); self.assertEqual(len(self.window.warnings),1)
        with patch('applications.worlds.selector.gui.messagebox.showwarning') as warn:
            self.window.warning_btn.invoke(); warn.assert_called_once()
    def test_runtime_selection(self):
        other=self.base/'other'; create_runtime(other)
        with patch('applications.worlds.selector.gui.filedialog.askdirectory',return_value=str(other)): self.window.choose.invoke()
        self.assertEqual(self.window.runtime,other); self.assertEqual(self.window.state['text'],'Ready to play')
    @unittest.skipIf(sys.platform=='win32','Unix test executable fixture')
    def test_real_child_launch(self):
        create_runtime(self.runtime); self.window.refresh(); self.window.play.invoke(); self.assertIsNotNone(self.window.child)
        self.assertEqual(str(self.window.play['state']),'disabled')
        deadline=time.monotonic()+5
        while self.window.child is not None and time.monotonic()<deadline:
            self.root.update(); time.sleep(.02)
        self.assertIsNone(self.window.child); self.assertIn('exited with code 0',self.window.status['text']); self.assertTrue((self.runtime/'played.txt').exists())

class ManagedGuiTests(unittest.TestCase):
    def setUp(self):
        from scripts import package_app as packages, stage_worlds_selector
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup)
        self.stage=Path(t.name)/'stage'; self.stage.mkdir(); create_runtime(self.stage)
        stage_worlds_selector.stage(ROOT,self.stage)
        packages.seal(self.stage,'eleeveon.worlds','Worlds','1','applications','applications/worlds/selector_entry.py',*packages.host(),runtime='python')
        self.root=tk.Tk(); self.addCleanup(self.root.destroy)
        self.window=WorldsWindow(self.root,self.stage/'universes',self.stage,managed=True); self.root.update()
    def test_managed_verification_and_tamper(self):
        self.assertEqual(self.window.choose['text'],'Verify installed files'); self.window.choose.invoke()
        self.assertIn('verified',self.window.status['text'])
        (self.stage/'assets/ui/cover.jpg').write_text('changed')
        with patch('applications.worlds.selector.gui.messagebox.showerror') as error:
            self.window.play.invoke(); error.assert_called_once()
        self.assertIsNone(self.window.child)
    def test_close_while_child_running(self):
        self.window.child=object()
        with patch('applications.worlds.selector.gui.messagebox.showinfo') as info:
            self.window.close(); info.assert_called_once()
        self.assertTrue(self.root.winfo_exists()); self.window.child=None
    @unittest.skipIf(sys.platform=='win32','Unix executable fixture')
    def test_managed_real_game_fixture(self):
        self.window.play.invoke(); child=self.window.child; self.assertIsNotNone(child)
        self.assertEqual(child.wait(timeout=5),0); self.window.poll()
        self.assertIsNone(self.window.child); self.assertTrue((self.stage/'played.txt').exists())


class SplitGuiTests(unittest.TestCase):
    def test_install_and_remove_content(self):
        from scripts import package_app as packages, stage_worlds_selector, split_worlds_package
        from applications.worlds.selector import content
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup)
        base=Path(t.name); stage=base/'bundle'; stage.mkdir(); create_runtime(stage)
        stage_worlds_selector.stage(ROOT,stage)
        packages.seal(stage,'eleeveon.worlds','Worlds','1','applications','applications/worlds/selector_entry.py',*packages.host(),runtime='python')
        out=split_worlds_package.split(stage,base/'split'); runtime=out/'EleeveonWorlds'
        root=tk.Tk(); self.addCleanup(root.destroy)
        window=WorldsWindow(root,runtime/'universes',runtime,managed=True); root.update()
        self.assertEqual(window.state['text'],'Content not installed')
        with patch('applications.worlds.selector.gui.filedialog.askdirectory',return_value=str(out/'ZevotuContent')): window.install_btn.invoke()
        self.assertEqual(window.state['text'],'Ready to play')
        dest=content.location(runtime,'zevotu'); save=dest/'zevotu-player.save'; save.write_text('progress')
        with patch('applications.worlds.selector.gui.messagebox.askyesno',return_value=True): window.remove_btn.invoke()
        self.assertEqual(window.state['text'],'Content not installed'); self.assertEqual(save.read_text(),'progress')

if __name__=='__main__': unittest.main()
