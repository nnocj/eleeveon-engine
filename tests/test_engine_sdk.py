#!/usr/bin/env python3
"""Build/install the core SDK and consume it from a relocated, independent project."""
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

def run(*args, cwd=None, expect_failure=False):
    print('+', *map(str, args), flush=True)
    result = subprocess.run(list(map(str, args)), cwd=cwd, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    print(result.stdout, end='', flush=True)
    if expect_failure:
        assert result.returncode != 0, 'Expected failure but command succeeded'
    else:
        result.check_returncode()
    return result.stdout

def main():
    generator = ['-G', 'Ninja'] if shutil.which('ninja') else []
    with tempfile.TemporaryDirectory(prefix='eleeveon-sdk-') as temp:
        work = Path(temp)
        build, install, moved = work/'build-core', work/'initial-install', work/'relocated SDK'
        run('cmake', '-S', ROOT, '-B', build, *generator,
            '-DELEEVEON_SDK_ONLY=ON', '-DCMAKE_BUILD_TYPE=Release')
        run('cmake', '--build', build, '--config', 'Release', '--parallel', '1')
        run('cmake', '--install', build, '--config', 'Release', '--prefix', install, '--component', 'EngineSDK')
        install.rename(moved)
        # Verify that only the intended engine core headers were installed.
        headers = sorted((moved/'include').rglob('*.hpp'))
        assert len(headers) == 26, [str(p) for p in headers]
        assert not (moved/'include/labadi').exists()
        assert not (moved/'include/eleeveon/worlds').exists()
        assert not (moved/'include/eleeveon/graphics/NativeGL.hpp').exists()
        assert not any(p.name in {'assets', 'universes'} for p in moved.rglob('*') if p.is_dir() and p.parent.name != 'eleeveon')
        consumer = work/'external consumer'
        shutil.copytree(moved/'share/eleeveon/sdk/templates/console-simulation', consumer)
        # Each public header must compile independently, not via accidental include order.
        with (consumer/'CMakeLists.txt').open('a', encoding='utf-8') as f:
            f.write('\nadd_library(public_headers OBJECT\n')
            for index, header in enumerate(headers):
                rel = header.relative_to(moved/'include').as_posix()
                name = f'header_{index}.cpp'
                (consumer/name).write_text(f'#include <{rel}>\n', encoding='utf-8')
                f.write(f'  {name}\n')
            f.write(')\ntarget_link_libraries(public_headers PRIVATE Eleeveon::Engine)\n')
        # Reject source-tree absolute include/library paths in installed CMake metadata.
        for meta in moved.rglob('*.cmake'):
            assert str(ROOT) not in meta.read_text(encoding='utf-8'), meta
        cb = work/'build-consumer'
        run('cmake', '-S', consumer, '-B', cb, *generator,
            f'-DCMAKE_PREFIX_PATH={moved}', '-DCMAKE_BUILD_TYPE=Release')
        run('cmake', '--build', cb, '--config', 'Release', '--parallel', '1')
        run('ctest', '--test-dir', cb, '-C', 'Release', '--output-on-failure')
        # Repeat to validate settings read/write from the same persistent directory.
        run('ctest', '--test-dir', cb, '-C', 'Release', '--output-on-failure')
        data = cb/'test-user-data/example.independent-simulation'
        assert '"sample" "constant-force"' in (data/'settings.v1').read_text(encoding='utf-8')
        assert (data/'runtime.log').read_text(encoding='utf-8').count('Simulation completed') == 2
        incompatible = work/'incompatible-consumer'
        incompatible.mkdir()
        (incompatible/'CMakeLists.txt').write_text('cmake_minimum_required(VERSION 3.16)\nproject(BadVersion LANGUAGES CXX)\nfind_package(EleeveonEngine 9.9.9 EXACT CONFIG REQUIRED)\n', encoding='utf-8')
        run('cmake', '-S', incompatible, '-B', work/'bad-build', *generator,
            f'-DCMAKE_PREFIX_PATH={moved}', expect_failure=True)
        print(f'PASS: relocated SDK, {len(headers)} self-contained headers, external application, persistence and incompatible-version rejection.')

if __name__ == '__main__':
    main()
