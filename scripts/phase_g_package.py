#!/usr/bin/env python3
"""Phase G local candidate packaging; never uploads or signs a catalog."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TARGETS = {
    "eleeveon.hub": "hub",
    "eleeveon.worlds": "applications",
    "eleeveon.studio": "studio",
}
MAX_BYTES = 8 * 1024**3
MAX_EXPANDED = 16 * 1024**3
SEMVER = re.compile(r"(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})")
HEX = re.compile(r"[a-f0-9]{64}")
DEVICE = re.compile(r"(?i)^(con|prn|aux|nul|com[1-9¹²³]|lpt[1-9¹²³])(?:\.|$)")
PRIVATE = {".env", ".git", ".npmrc", ".pypirc", "local.properties",
           "credentials.json", "secrets.json", "user-data", "__pycache__",
           "node_modules", "custom", "saves", "savegames"}
PRIVATE_SUFFIX = {".pem", ".key", ".pfx", ".p12", ".jks", ".keystore", ".kdbx"}

def require(condition, message):
    if not condition:
        raise ValueError(message)

def sha(path):
    h = hashlib.sha256()
    with path.open("rb") as fp:
        for chunk in iter(lambda: fp.read(1024*1024), b""):
            h.update(chunk)
    return h.hexdigest()

def clean_path(value):
    require(isinstance(value, str) and 0 < len(value) <= 1024, "Invalid path")
    parts = value.split("/")
    for part in parts:
        require(part not in ("", ".", "..") and len(part) <= 255 and
                not part.endswith((" ", ".")) and
                not any(ord(c) < 32 or c in '<>:"\\|?*' for c in part) and
                not DEVICE.match(part), "Unsafe path: " + value)
    return PurePosixPath(value)

def private_path(path):
    return any(x.casefold() in PRIVATE or x.casefold().startswith(".env.")
               or Path(x).suffix.casefold() in PRIVATE_SUFFIX for x in path.parts)

def checked_file(root, rel):
    path = root
    for part in rel.parts:
        path = path / part
        info = path.lstat()
        require(not stat.S_ISLNK(info.st_mode) and
                not getattr(info, "st_file_attributes", 0) & 0x400,
                "Linked or reparse path: " + str(rel))
    require(path.is_file(), "Not a regular file: " + str(rel))
    return path

def no_duplicates(pairs):
    out = {}
    for k, v in pairs:
        require(k not in out, "Duplicate JSON key: " + k)
        out[k] = v
    return out

def read_json(path):
    require(path.stat().st_size <= 32*1024**2, "Oversized manifest")
    return json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=no_duplicates)

def check_root(root):
    root = Path(os.path.abspath(root))
    for directory in (root, *root.parents):
        info = directory.lstat()
        require(not stat.S_ISLNK(info.st_mode) and
                not getattr(info, "st_file_attributes", 0) & 0x400,
                "Linked/reparse root: " + str(directory))
    require(root.is_dir(), "Not a directory")
    return root

def checked_paths(root, mapping):
    require(isinstance(mapping, dict) and 0 < len(mapping) <= 100000, "Invalid file list")
    spelling = {}
    total = 0
    result = []
    for name, digest in sorted(mapping.items()):
        rel = clean_path(name)
        require(not private_path(rel), "Private or mutable file in manifest: " + name)
        require(name != "eleeveon-package.json", "Manifest cannot hash itself")
        for prefix in (rel, *rel.parents):
            key = str(prefix).casefold()
            require(key not in spelling or spelling[key] == str(prefix), "Case collision: " + name)
            spelling[key] = str(prefix)
        path = checked_file(root, rel)
        total += path.stat().st_size
        require(total <= MAX_EXPANDED, "Expanded size limit exceeded")
        require(isinstance(digest, str) and HEX.fullmatch(digest) and sha(path) == digest,
                "SHA-256 mismatch: " + name)
        result.append((name, path, digest))
    return result

def stage_manifest(stage):
    stage = check_root(stage)
    path = checked_file(stage, PurePosixPath("eleeveon-package.json"))
    m = read_json(path)
    require(isinstance(m, dict) and m.get("schemaVersion") == 1, "Invalid manifest")
    require(m.get("id") in TARGETS and TARGETS[m["id"]] == m.get("division"), "Wrong product")
    require(isinstance(m.get("version"), str) and SEMVER.fullmatch(m["version"]), "Invalid version")
    require(m.get("platform") == "windows" and m.get("architecture") == "x86_64", "Expected Windows x64")
    require(isinstance(m.get("name"), str) and 0 < len(m["name"].strip()) <= 120, "Invalid name")
    files = checked_paths(stage, m.get("files"))
    entry = clean_path(m.get("entrypoint"))
    require(str(entry) in m["files"], "Entrypoint missing from manifest")
    if m["id"] == "eleeveon.hub":
        require(str(entry) == "open-eleeveon-hub.cmd", "Unexpected Hub entrypoint")
    else:
        require(entry.suffix.lower() in (".exe", ".cmd", ".bat"), "Unexpected Windows entrypoint")
    return m, files, path

def zip_candidate(out, filename, files):
    out.mkdir(parents=True, exist_ok=True)
    target = out / filename
    require(not target.exists(), "Refusing to overwrite " + str(target))
    with tempfile.TemporaryDirectory(prefix=".phase-g-", dir=out) as temp:
        staging = Path(temp) / "candidate.zip"
        with zipfile.ZipFile(staging, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=4, allowZip64=True) as z:
            for name, path, digest in files:
                z.write(path, name)
        require(0 < staging.stat().st_size <= MAX_BYTES, "Archive size limit exceeded")
        with zipfile.ZipFile(staging) as z:
            require(z.testzip() is None, "Archive CRC check failed")
            require(z.namelist() == [x[0] for x in files], "Archive file list differs")
            for name, path, digest in files:
                with z.open(name) as fp:
                    h = hashlib.sha256()
                    for chunk in iter(lambda: fp.read(1024*1024), b""):
                        h.update(chunk)
                require(h.hexdigest() == digest, "Archive changed during build: " + name)
        # Exclusive final creation: never replace an existing version.
        try:
            with target.open("xb") as fp, staging.open("rb") as src:
                shutil.copyfileobj(src, fp, 1024*1024)
        except FileExistsError:
            raise
        except BaseException:
            target.unlink(missing_ok=True)
            raise
    return target

def artifact_record(path, **meta):
    return dict(meta, filename=path.name, bytes=path.stat().st_size,
                sha256=sha(path), publicationStatus="local-candidate-not-published")

def package_desktop(stage, out, expected=None):
    m, files, manifest = stage_manifest(stage)
    require(expected is None or m["id"] == expected, "Unexpected staged product")
    name = "{}-{}-windows-x86_64.zip".format(m["id"], m["version"])
    target = zip_candidate(out, name, files + [("eleeveon-package.json", manifest, sha(manifest))])
    return artifact_record(target, **{k:m[k] for k in ("id", "name", "division", "version", "platform", "architecture")},
                           format="sealed-flat-zip", publisherSigned=False)

def run(args, **kwargs):
    print("+", " ".join(map(str, args)), flush=True)
    return subprocess.run([str(x) for x in args], check=True, **kwargs)

def sdk_package(out, cmake, ctest, compiler, ninja, version):
    require(SEMVER.fullmatch(version), "Invalid SDK version")
    require(os.name == "nt", "This SDK target requires Windows UCRT64")
    compiler = Path(compiler).resolve(strict=True)
    require(compiler.parent.parent.name.lower() == "ucrt64", "Use the MSYS2 UCRT64 compiler")
    target = run([compiler, "-dumpmachine"], capture_output=True, text=True).stdout.strip()
    require(target == "x86_64-w64-mingw32", "Expected Windows x64 GCC target")
    compiler_version = run([compiler, "-dumpfullversion"], capture_output=True, text=True).stdout.strip()
    out.mkdir(parents=True, exist_ok=True)
    # All CMake work uses fresh directories. Do not modify the existing SDK or Worlds build.
    with tempfile.TemporaryDirectory(prefix=".phase-g-sdk-", dir=out) as temp:
        temp = Path(temp)
        build, stage, sample_build = temp/"build", temp/"sdk", temp/"sample-build"
        opts = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                "-DCMAKE_CXX_COMPILER="+str(compiler), "-DCMAKE_MAKE_PROGRAM="+str(ninja)]
        run([cmake, "-S", ROOT, "-B", build, *opts, "-DELEEVEON_SDK_ONLY=ON"])
        run([cmake, "--build", build, "--parallel", "1"])
        run([cmake, "--install", build, "--prefix", stage, "--component", "EngineSDK"])
        config_version = stage/"lib/cmake/EleeveonEngine/EleeveonEngineConfigVersion.cmake"
        require(re.search(r'set\(PACKAGE_VERSION\s+"'+re.escape(version)+r'"\)', config_version.read_text()),
                "SDK version does not match CMake export")
        require((stage/"lib/libeleeveon_engine.a").is_file(), "SDK static library missing")
        require((stage/"include/eleeveon").is_dir(), "SDK headers missing")
        # Independent consumer outside the source tree, using a relocated install.
        relocated = temp/"relocated-sdk"
        stage.rename(relocated)
        sample = relocated/"share/eleeveon/sdk/templates/console-simulation"
        run([cmake, "-S", sample, "-B", sample_build, *opts,
             "-DCMAKE_PREFIX_PATH="+str(relocated), "-DEleeveonEngine_DIR="+str(relocated/"lib/cmake/EleeveonEngine")])
        run([cmake, "--build", sample_build, "--parallel", "1"])
        run([ctest, "--test-dir", sample_build, "--output-on-failure", "--no-tests=error"])
        mapping = {}
        for item in sorted(relocated.rglob("*")):
            if item.is_file():
                rel = clean_path(item.relative_to(relocated).as_posix())
                mapping[str(rel)] = sha(checked_file(relocated, rel))
        files = checked_paths(relocated, mapping)
        meta = dict(schemaVersion=1, id="eleeveon.engine", name="Eleeveon Engine SDK",
                    version=version, division="engine", platform="windows", architecture="x86_64",
                    toolchain="MSYS2 UCRT64 GCC", compilerVersion=compiler_version,
                    configuration="Release", files=mapping, consumerSmokeTest="passed")
        manifest = relocated/"eleeveon-sdk.json"
        require(not manifest.exists(), "Unexpected SDK manifest")
        manifest.write_text(json.dumps(meta, indent=2)+"\n", encoding="utf-8")
        record = zip_candidate(out, "eleeveon.engine-{}-windows-x86_64-ucrt64.zip".format(version),
                               files+[("eleeveon-sdk.json", manifest, sha(manifest))])
        return artifact_record(record, id=meta["id"], name=meta["name"], version=version,
                               platform="windows", architecture="x86_64", division="engine",
                               format="independent-sdk-zip", publisherSigned=False,
                               toolchain=meta["toolchain"], compilerVersion=compiler_version)

def package_apk(apk, out, apksigner, aapt, expected_cert):
    apk = Path(apk)
    require(apk.is_file() and apk.suffix.lower()==".apk", "APK required")
    require(0 < apk.stat().st_size <= 2*1024**3, "APK size invalid")
    expected_cert = expected_cert.lower().replace(":", "")
    require(HEX.fullmatch(expected_cert), "Expected publisher certificate SHA-256 required")
    sig = run([apksigner, "verify", "--verbose", "--print-certs", apk],
              capture_output=True, text=True).stdout
    certs = re.findall(r"Signer #\d+ certificate SHA-256 digest:\s*([a-fA-F0-9]+)", sig)
    require(len(certs)==1 and certs[0].lower()==expected_cert, "APK publisher certificate mismatch")
    badging = run([aapt, "dump", "badging", apk], capture_output=True, text=True).stdout
    require("application-debuggable" not in badging, "Debug APK rejected")
    package = re.search(r"package: name='([^']+)' versionCode='(\d+)' versionName='([^']+)'", badging)
    require(package and package[1]=="com.eleeveon.worlds.zevotu" and SEMVER.fullmatch(package[3]),
            "Wrong Android package or version")
    abi = re.search(r"^native-code:\s*(.+)$", badging, re.M)
    require(abi and "'arm64-v8a'" in abi[1], "APK lacks ARM64 libraries")
    sdk = re.search(r"^sdkVersion:'(\d+)'", badging, re.M)
    require(sdk and 26 <= int(sdk[1]) <= 1000, "Unsupported minimum SDK")
    out.mkdir(parents=True, exist_ok=True)
    target = out/("eleeveon.worlds-"+package[3]+"-android-arm64.apk")
    digest = sha(apk)
    try:
        with target.open("xb") as dest, apk.open("rb") as src:
            shutil.copyfileobj(src, dest, 1024*1024)
        require(sha(target)==digest, "APK changed during copy")
    except FileExistsError:
        raise
    except BaseException:
        target.unlink(missing_ok=True)
        raise
    return artifact_record(target, id="eleeveon.worlds", name="Eleeveon Worlds", division="applications",
                           version=package[3], platform="android", architecture="arm64",
                           packageName=package[1], minApi=int(sdk[1]), format="apk",
                           androidCertificateSha256=expected_cert, publisherSigned=True)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=ROOT/"out"/"phase-g-candidates")
    sub = parser.add_subparsers(dest="command", required=True)
    desktop = sub.add_parser("desktop")
    desktop.add_argument("stage", type=Path)
    desktop.add_argument("--product", choices=TARGETS, required=True)
    sdk = sub.add_parser("sdk")
    sdk.add_argument("--cmake", default="cmake")
    sdk.add_argument("--ctest", default="ctest")
    sdk.add_argument("--ninja", default="ninja")
    sdk.add_argument("--compiler", required=True)
    sdk.add_argument("--version", default="0.1.0")
    apk = sub.add_parser("apk")
    apk.add_argument("path", type=Path)
    apk.add_argument("--apksigner", required=True)
    apk.add_argument("--aapt", required=True)
    apk.add_argument("--cert-sha256", required=True)
    args = parser.parse_args()
    if args.command=="desktop":
        record = package_desktop(args.stage,args.out,args.product)
    elif args.command=="sdk":
        record = sdk_package(args.out,args.cmake,args.ctest,args.compiler,args.ninja,args.version)
    else:
        record = package_apk(args.path,args.out,args.apksigner,args.aapt,args.cert_sha256)
    # Sidecar is deliberately NOT the public release catalog or signed update manifest.
    sidecar = args.out/(record["filename"]+".candidate.json")
    with sidecar.open("x", encoding="utf-8") as fp:
        json.dump(record, fp, indent=2)
        fp.write("\n")
    print(json.dumps(record, indent=2))

if __name__=="__main__":
    main()
