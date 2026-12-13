"""Build a branded per-user Windows setup EXE from a verified, fresh Hub stage."""
import argparse, os, shutil, subprocess, sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from scripts import phase_g_package as g
from scripts import phase_i_check_hub_stage as stage_check

def build(stage, output, compiler, source, official=False):
    stage=stage.resolve(); output=output.resolve()
    if sys.platform!='win32': raise ValueError('Run the Windows installer compiler on Windows')
    g.require(not output.exists(),'Choose a new output directory')
    g.require(not output.is_relative_to(stage),'Output must not be inside the stage')
    m, files, manifest=g.stage_manifest(stage)
    stage_check.check(stage,source,official)
    version=m['version']
    import re
    g.require(bool(re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+',version)),'Expected numeric release version')
    # Explicit manifest files only; reject characters with special meaning in Inno directives.
    def q(s):
        s=str(s)
        g.require(not any(c in s for c in ('"',chr(10),chr(13),'{','}','%',';')),'Unsafe installer path')
        return '"'+s+'"'
    icon=stage/'eleeveon_ui/assets/hub-product.ico'
    g.require(icon.is_file(),'Branded Hub icon missing')
    output.mkdir(parents=True)
    iss=output/'EleeveonHub.iss'
    entries=[]
    for name,path,_ in files+[('eleeveon-package.json',manifest,None)]:
        parent=str(Path(name).parent).replace('/',chr(92))
        dest='{app}'+(chr(92)+parent if parent!='.' else '')
        # Destination is formed only from verified, relative manifest paths.
        q(parent)
        entries.append('Source: '+q(path)+'; DestDir: "'+dest+'"; Flags: ignoreversion')
    config=r"""[Setup]
AppId=Eleeveon.Hub
AppName=Eleeveon Hub
AppPublisher=Eleeveon
AppPublisherURL=https://eleeveon.com
AppVersion=VERSION
DefaultDirName={localappdata}\Eleeveon\Tools\eleeveon.hub
DisableDirPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=OUTPUT
OutputBaseFilename=EleeveonHub-Setup-VERSION
SetupIconFile=ICON
UninstallDisplayIcon={app}\eleeveon_ui\assets\hub-product.ico
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
[Files]
FILES
[Icons]
Name: "{userdesktop}\Eleeveon Hub"; Filename: "{app}\open-eleeveon-hub.cmd"; WorkingDir: "{app}"; IconFilename: "{app}\eleeveon_ui\assets\hub-product.ico"
Name: "{userprograms}\Eleeveon Hub"; Filename: "{app}\open-eleeveon-hub.cmd"; WorkingDir: "{app}"; IconFilename: "{app}\eleeveon_ui\assets\hub-product.ico"
[Code]
function InitializeSetup(): Boolean;
begin
  Result := not DirExists(ExpandConstant('{localappdata}\Eleeveon\Tools\eleeveon.hub'));
  if not Result then MsgBox('An existing Hub installation was found. Use the existing update or shortcut repair workflow. Setup will not overwrite your installation.', mbInformation, MB_OK);
end;
"""
    config=config.replace('VERSION',version).replace('OUTPUT',str(output)).replace('ICON',str(icon)).replace('FILES',chr(10).join(entries))
    q(output);q(icon)
    iss.write_text(config,encoding='utf-8-sig')
    subprocess.run([str(compiler),str(iss)],check=True)
    exe=output/f'EleeveonHub-Setup-{version}.exe'
    g.require(exe.is_file(),'Compiler did not produce setup executable')
    return exe

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('stage',type=Path);a.add_argument('output',type=Path)
    a.add_argument('--iscc',type=Path,required=True);a.add_argument('--official',action='store_true')
    o=a.parse_args();print(build(o.stage,o.output,o.iscc,Path(__file__).resolve().parents[1],o.official))
if __name__=='__main__':main()
