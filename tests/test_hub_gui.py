"""Real Tk widget integration; run with a display or xvfb-run."""
import sys
from pathlib import Path
import tempfile
import time
import unittest
from unittest.mock import patch
import tkinter as tk

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from hub.core import Hub, DIVISIONS
from hub.gui import HubWindow
from hub.presentation import NAVIGATION
from scripts import package_app as p


class GuiTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(); self.addCleanup(temp.cleanup)
        self.base = Path(temp.name); self.lib = self.base/'library'; self.catalog = self.base/'catalog'; self.catalog.mkdir()
        self.hub = Hub(self.lib, [self.catalog])
        self.make('Robotics', 'example.robotics', 'applications')
        self.make('Studio', 'eleeveon.studio', 'studio')
        self.make('Engine', 'eleeveon.engine', 'engine')
        self.root = tk.Tk(); self.addCleanup(self.root.destroy)
        self.window = HubWindow(self.root, self.hub); self.wait()
        self.assertTrue(self.window.discover.winfo_ismapped()); self.assertFalse(self.window.tree.winfo_ismapped()); self.assertFalse(self.window.rows)
        self.window.navigate('applications'); self.root.update()

    def make(self, name, app, division, version='1'):
        folder = self.catalog/name; folder.mkdir()
        entry = 'run.cmd' if sys.platform == 'win32' else 'run'
        (folder/entry).write_text('@exit /b 0\n' if sys.platform == 'win32' else '#!/bin/sh\nexit 0\n'); (folder/entry).chmod(0o755)
        p.seal(folder, app, name, version, division, entry, *p.host()); return folder

    def wait(self):
        deadline = time.monotonic()+8
        while self.window.busy and time.monotonic() < deadline:
            self.root.update(); time.sleep(.01)
        self.root.update(); self.assertFalse(self.window.busy)

    def select(self, app_id, kind):
        iid = next(k for k,v in self.window.rows.items() if v['id']==app_id and v['kind']==kind)
        self.window.tree.selection_set(iid); self.root.update(); self.window.selection_changed()

    def test_navigation_and_search(self):
        self.assertEqual(list(self.window.nav), [k for k,_ in NAVIGATION]); self.assertEqual(len(self.window.rows), 4)
        self.window.nav['studio'].invoke(); self.assertEqual([v['id'] for v in self.window.rows.values()], ['eleeveon.studio'])
        self.window.nav['applications'].invoke(); self.window.search.set('missing'); self.assertEqual(len(self.window.rows), 0)
        self.window.search.set('robotics'); self.assertEqual(len(self.window.rows), 1)
        self.window.nav['engine'].invoke(); self.window.search.set(''); self.assertEqual([v['id'] for v in self.window.rows.values()], ['eleeveon.engine'])

    def test_install_verify_remove_preserves_saves(self):
        self.select('example.robotics','available')
        self.assertEqual(str(self.window.actions['launch']['state']), 'disabled')
        with patch('hub.gui.messagebox.askyesno', return_value=True): self.window.actions['install'].invoke(); self.wait()
        self.select('example.robotics','installed'); self.window.actions['verify'].invoke(); self.wait()
        self.assertIn('verified', self.window.status['text'])
        data = self.lib/'example.robotics'/'saves'; data.mkdir(); (data/'progress').write_text('safe')
        with patch('hub.gui.messagebox.askyesno', return_value=False): self.window.actions['uninstall'].invoke()
        self.assertTrue((data.parent/p.MANIFEST).exists())
        with patch('hub.gui.messagebox.askyesno', return_value=True): self.window.actions['uninstall'].invoke(); self.wait()
        self.assertEqual((data/'progress').read_text(), 'safe'); self.assertFalse((data.parent/p.MANIFEST).exists())

    def test_launch_action_and_corruption(self):
        self.hub.install(self.catalog/'Robotics'); self.window.refresh(); self.wait(); self.select('example.robotics','installed')
        # Real child process on Linux; mock only execution on Windows to avoid shell fixture differences.
        if sys.platform == 'win32':
            with patch.object(p.subprocess, 'call', return_value=0): self.window.actions['launch'].invoke(); self.wait()
        else: self.window.actions['launch'].invoke(); self.wait()
        self.assertIn('exited with code 0', self.window.status['text'])
        target = self.lib/'example.robotics'; (target/p.read(target)['entrypoint']).write_text('modified')
        with patch('hub.gui.messagebox.showerror') as error:
            self.window.actions['launch'].invoke(); self.wait(); error.assert_called_once()
        self.assertIn('failed', self.window.status['text'])

    def test_incompatible_and_warning(self):
        folder=self.make('Foreign','example.foreign','applications'); m=p.read(folder); m['platform']='windows' if p.host()[0]=='linux' else 'linux'; p.write(folder,m)
        bad=self.catalog/'Bad'; bad.mkdir(); (bad/p.MANIFEST).write_text('{')
        self.window.refresh(); self.wait(); self.select('example.foreign','available')
        self.assertEqual(str(self.window.actions['install']['state']), 'disabled')
        self.assertEqual(str(self.window.warning['state']), 'normal')
        with patch('hub.gui.messagebox.showwarning') as warn: self.window.warning.invoke(); warn.assert_called_once()

    def test_single_product_and_explicit_package_choice(self):
        self.hub.install(self.catalog/'Robotics'); self.make('Robotics v2','example.robotics','applications','2'); self.window.refresh(); self.wait()
        self.select('example.robotics','installed')
        self.assertEqual(len([v for v in self.window.rows.values() if v['id']=='example.robotics']),1)
        with patch.object(self.window,'choose_package') as choose:
            self.window.actions['install'].invoke(); choose.assert_called_once(); self.assertEqual(len(choose.call_args.args[0]),2)
        self.window.nav['library'].invoke(); self.assertEqual(len(self.window.rows),1)

    def test_discover_editorial_and_pwa(self):
        self.window.navigate('discover'); self.root.update()
        self.assertTrue(self.window.hero.winfo_ismapped()); self.assertFalse(self.window.tree.winfo_ismapped())
        self.window.open_product('applications','eleeveon.schools'); self.root.update()
        self.assertEqual(self.window.selected()['kind'],'pwa'); self.assertTrue(self.window.web_actions['pwa'].winfo_ismapped())
        self.assertFalse(self.window.actions['install'].winfo_ismapped())
        self.window.web_actions['save'].invoke(); self.wait(); self.window.navigate('library'); self.root.update()
        self.assertEqual(self.window.selected()['label'],'Saved web app')
        with patch('hub.distribution.webbrowser.open',return_value=True) as browser:
            self.window.web_actions['browser'].invoke(); self.wait(); browser.assert_called_once_with('https://schools.eleeveon.com/',new=2)
        self.window.web_actions['save'].invoke(); self.wait(); self.assertFalse(self.window.rows)

    def test_theme_switch(self):
        from eleeveon_ui import theme
        self.window.appearance.set('Light'); self.window.change_theme(); self.root.update()
        self.assertEqual(self.window.effective_theme,'light'); self.assertEqual(theme.load(self.lib),'Light')
        self.window.appearance.set('Dark'); self.window.change_theme(); self.assertEqual(self.window.effective_theme,'dark')

    def test_add_catalog(self):
        other=self.base/'other'; other.mkdir()
        with patch('hub.gui.filedialog.askdirectory', return_value=str(other)): self.window.catalog_btn.invoke(); self.wait()
        self.assertIn(other, self.window.hub.catalogs)
        self.assertIn(other, Hub(self.lib).catalogs)
        self.window.manage_btn.invoke(); self.root.update()
        dialog = next(w for w in self.root.winfo_children() if isinstance(w, tk.Toplevel))
        box = next(w for w in dialog.winfo_children() if isinstance(w, tk.Listbox))
        index = list(self.window.hub.catalogs).index(other); box.selection_set(index)
        next(w for w in dialog.winfo_children() if isinstance(w, tk.ttk.Button)).invoke(); self.wait()
        self.assertNotIn(other, Hub(self.lib).catalogs); self.assertTrue(other.exists())

if __name__ == '__main__': unittest.main()
