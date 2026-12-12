"""Windows runtime import graph tests, independent of an installed MSYS2."""
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import shutil
from scripts.windows_runtime import collect


class RuntimeTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.bin, self.stage, self.system = [self.root / n for n in ('toolchain', 'stage', 'system')]
        for p in (self.bin, self.stage, self.system): p.mkdir()
        self.exe = self.stage/'game.exe'; self.exe.write_bytes(b'exe')
        self.imports = {'game.exe': ['raylib.dll','KERNEL32.dll','api-ms-win-core-test.dll'], 'raylib.dll':['libgcc.dll'], 'libgcc.dll':['RAYLIB.DLL']}
        for n in ('raylib.dll','libgcc.dll'): (self.bin/n).write_bytes(n.encode())
        (self.system/'kernel32.dll').touch()
    def report(self,args,**kw):
        name=Path(args[-1]).name.casefold()
        return 'file format pei-x86-64\n'+''.join(' DLL Name: '+n+'\n' for n in self.imports[name])
    def bundle(self):
        with patch('scripts.windows_runtime.subprocess.check_output',side_effect=self.report):
            return collect(self.exe,self.stage,'objdump',[self.bin],self.system,log=lambda _:None)
    def test_transitive_cycle_and_system_exclusion(self):
        self.assertEqual(set(self.bundle()),{'raylib.dll','libgcc.dll'})
        self.assertEqual({p.name for p in self.stage.iterdir()},{'game.exe','raylib.dll','libgcc.dll'})
    def test_missing_dependency_no_partial_copy(self):
        self.imports['libgcc.dll'].append('missing.dll')
        with self.assertRaisesRegex(ValueError,'missing.dll'): self.bundle()
        self.assertEqual(list(self.stage.iterdir()),[self.exe])
    def test_refresh_stale_dll(self):
        stale=self.stage/'raylib.dll'; stale.write_bytes(b'old')
        self.bundle(); self.assertEqual(stale.read_bytes(),b'raylib.dll')
    def test_reject_non_x64(self):
        with patch('scripts.windows_runtime.subprocess.check_output',return_value='file format pei-i386'):
            with self.assertRaisesRegex(ValueError,'Windows x64'): collect(self.exe,self.stage,'objdump',[self.bin],self.system)
    def test_invalid_import(self):
        self.imports['game.exe']=['../bad.dll']
        with self.assertRaisesRegex(ValueError,'Invalid DLL import'): self.bundle()
    @unittest.skipUnless(all(shutil.which(x) for x in ('clang','lld-link','objdump')), 'PE cross-build tools unavailable')
    def test_actual_pe_transitive_imports(self):
        def compile(name,source):
            c=self.root/(name+'.c'); obj=self.root/(name+'.obj'); c.write_text(source)
            subprocess.run(['clang','--target=x86_64-pc-windows-msvc','-c',str(c),'-o',str(obj)],check=True,capture_output=True)
            return str(obj)
        def link(*args): subprocess.run(['lld-link','/nodefaultlib',*map(str,args)],check=True,capture_output=True)
        b=compile('leaf','__declspec(dllexport) int leaf(void){return 3;}')
        link('/dll','/noentry','/out:'+str(self.bin/'leaf.dll'),'/implib:'+str(self.root/'leaf.lib'),b)
        a=compile('middle','__declspec(dllimport) int leaf(void); __declspec(dllexport) int middle(void){return leaf();}')
        link('/dll','/noentry','/out:'+str(self.bin/'middle.dll'),'/implib:'+str(self.root/'middle.lib'),a,self.root/'leaf.lib')
        e=compile('entry','__declspec(dllimport) int middle(void); int entry(void){return middle();}')
        link('/entry:entry','/subsystem:console','/out:'+str(self.exe),e,self.root/'middle.lib')
        result=collect(self.exe,self.stage,shutil.which('objdump'),[self.bin],self.system,log=lambda _:None)
        self.assertEqual(set(result),{'middle.dll','leaf.dll'})
        # Confirm the resulting directory is sufficient to resolve imports without the toolchain folder.
        self.assertEqual(set(collect(self.exe,self.stage,shutil.which('objdump'),[],self.system,log=lambda _:None)),set(result))

if __name__=='__main__': unittest.main()
