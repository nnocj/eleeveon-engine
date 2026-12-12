import sys
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from hub.presentation import product_rows
from eleeveon_ui import theme

def row(id='eleeveon.worlds', version='1', path='/a', compatible=True, division='applications', status='available'):
    return dict(id=id,name=id,version=version,path=path,compatible=compatible,division=division,platform='windows',architecture='x86_64',status=status)

class PresentationTests(unittest.TestCase):
    def test_installed_and_catalog_are_one_product(self):
        snap={'installed':[row(path='/installed')], 'available':[row(path='/catalog',status='installed_version'),row(version='2',path='/new',status='different_version')]}
        result=product_rows(snap,'discover'); self.assertEqual(len(result),1); self.assertEqual(result[0]['kind'],'installed'); self.assertEqual(len(result[0]['candidates']),2); self.assertIn('other version',result[0]['label'])
    def test_catalog_search_preserves_all_choices(self):
        snap={'installed':[row()], 'available':[row(version='42',path='/b'),row(version='2',path='/c')]}
        result=product_rows(snap,'discover','42'); self.assertEqual(len(result),1); self.assertEqual(len(result[0]['candidates']),2)
    def test_unsupported_never_installable(self):
        snap={'installed':[], 'available':[row(compatible=False,status='incompatible')]}
        result=product_rows(snap,'applications'); self.assertEqual(result[0]['candidates'],[]); self.assertEqual(result[0]['label'],'Unsupported device')
    def test_library_and_sections(self):
        snap={'installed':[row()], 'available':[row(id='eleeveon.studio',division='studio'),row(id='eleeveon.hub',division='hub')]}
        self.assertEqual([r['id'] for r in product_rows(snap,'library')],['eleeveon.worlds']); self.assertEqual([r['id'] for r in product_rows(snap,'studio')],['eleeveon.studio']); self.assertEqual(len(product_rows(snap,'discover')),2)
    def test_distinct_same_version_sources_preserved(self):
        snap={'installed':[], 'available':[row(path='/one'),row(path='/two')]}
        result=product_rows(snap,'discover'); self.assertEqual(len(result),1); self.assertEqual([r['path'] for r in result[0]['candidates']],['/one','/two'])
    def test_theme_persists_and_recovers(self):
        with tempfile.TemporaryDirectory() as temp:
            self.assertEqual(theme.load(temp),'System'); theme.save(temp,'Light'); self.assertEqual(theme.load(temp),'Light'); self.assertEqual(theme.resolve('Light'),'light')
            (Path(temp)/'.hub-appearance.json').write_text('{'); self.assertEqual(theme.load(temp),'System')
            with self.assertRaises(ValueError): theme.save(temp,'invalid')
    def test_system_mode(self):
        with patch.object(theme,'system_mode',return_value='light'): self.assertEqual(theme.resolve('System'),'light')
        with patch.object(theme,'system_mode',return_value='dark'): self.assertEqual(theme.resolve('System'),'dark')
if __name__=='__main__': unittest.main()
