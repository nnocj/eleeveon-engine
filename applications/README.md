# Eleeveon Applications — developer preview

Eleeveon Applications is the umbrella for independent products, not a synonym for Worlds. Eleeveon Hub manages packages; Eleeveon Studio will create applications; Eleeveon Engine provides shared technology. Worlds is one application. Zevotu and Earth are universe content within Worlds, not separate Hub divisions. Universe selection and content management are addressed in later phases.

## Independent application workflow

There is one manifest-driven Hub catalog and one package manager. Applications use a stable dotted application ID (for example `example.robotics`) and an independent install directory. Optional category, description and tags are arbitrary descriptive metadata, not a fixed taxonomy. Existing schema-1 packages remain compatible; metadata does not alter the package trust model. Use only trusted local packages. The Hub Applications section searches names, IDs and metadata, without knowing individual products in advance.

From the repository root, first build and install the core SDK as described in `sdk/README.md`. Then use these commands in MSYS2 UCRT64 or Linux (choose a fresh directory for the project):

```sh
python3 scripts/create_application.py demo-robotics --id example.robotics --name 'Robotics Lab' --category Engineering --tag robotics
cmake -S demo-robotics -B demo-robotics/build -G Ninja -DCMAKE_PREFIX_PATH="$PWD/out/engine-sdk" -DCMAKE_BUILD_TYPE=Release
cmake --build demo-robotics/build --parallel 1
cmake --install demo-robotics/build --prefix "$PWD/out/robotics-package"
```

Use a fresh package staging directory, and include any required runtime libraries before sealing. The generated template is a console simulation demonstration using the installed SDK, not an implemented robotics simulator or graphical runtime. On Windows, use `application.exe` for the following entrypoint; on Linux use `application`.

```sh
python3 scripts/package_app.py seal-application out/robotics-package demo-robotics/eleeveon-application.json --entrypoint application
python3 -m hub --catalog out/robotics-package status --json
python3 -m hub install out/robotics-package
python3 -m hub verify example.robotics
python3 -m hub launch example.robotics
```

Alternatively, open Hub and add the trusted package directory to its local catalog, then select Eleeveon Applications. The template writes logs under `user-data/<application-id>` inside its own working directory; the existing package manager preserves that directory on update and uninstall. A production application should manage single-writer access to its settings and storage. Do not package user data.

`eleeveon-application.json` is a build-time project descriptor: it contains schemaVersion, id, name, version and optional metadata. It cannot change the ecosystem division, launch arguments or installer behavior. `seal-application` converts the descriptor and explicitly selected entrypoint into the ordinary checksummed `eleeveon-package.json` format. Third-party applications may alternatively seal their own staged binaries via the existing `seal` command with optional `--category`, `--description` and repeatable `--tag` flags.

The generator and packaging scripts run from the source repository; consumer C++ projects only require the installed SDK and a compatible compiler. No Worlds sources, game assets or Raylib are required by the console template. Graphical external-app support, Windows runtime dependency bundling, signed distribution, and Studio-based creation remain future work.
