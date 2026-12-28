# Tools used while developing the port

These scripts are how each test run is built, flashed and examined. They are written for one Mac and one phone, so read them before using them.

They run from the repository (`build.sh`, `image.sh`, `flash.sh`) or from a work folder, `out/keep` (the others). That folder is not in the repository. It holds what
cannot be published: `cache.bin` (the shared library cache from your own iOS 9.3.5 image), unpacked logs, earlier kernels, and a Python environment with
`capstone` (`venv`). On the development Mac, `out/keep/tools` is a link to this folder.

| Script | What it does |
|---|---|
| `build.sh N` | builds the kernel for run N with the options in use, runs all host tests at the same time, keeps a copy |
| `image.sh N LAST file path ...` | puts changed files into the system image, checks the file system, lists what changed |
| `run_example.sh` | how one whole run (291) was built: library, graphics driver, code hashes, kernel, image |
| `flash.sh`, `precheck.py` | compare the phone with the last run, write KERNEL and the changed blocks of SYSTEM, read back and compare. **Writes to the phone** |
| `tree.py`, `growcheck.py`, `growdir.py` | list and check a file system image independently |
| `hfsget.py`, `hfsget_q.py`, `hfscat.py`, `hfspath.py`, `tilefile.py` | take logs, settings or the map store out of a storage image (private data: keep the results on your own computer) |
| `symfind.py`, `csym.py`, `csl.py`, `cexp.py`, `callers.py`, `seluse.py`, `fieldw.py`, `strw.py` | names, callers and users of functions in the library cache |
| `cdisa.py`, `cdis1.py`, `csel.py`, `cdobjc.py` | annotated code from the library cache |
| `kdis.py`, `ksym.py`, `kfind.py`, `kbd.py`, `memrefs.py` | the same for the iPhone's kernel and `keybagd` |
| `sbsel.py`, `sbref.py`, `_sb.py` | the same for a single program such as SpringBoard |
| `rilsym.py`, `camtab.py`, `cammodes.py` | read Samsung's phone and camera libraries (which are not in this repository) |
| `glsym.py`, `mainthr.py`, `passes.py`, `slowsum.py`, `tl.py`, `load.py` | turn our own log lines into names, tables and timelines |
| `c3m.py`, `c3m2.py` | count what is inside stored 3D map tiles |
| `clocktest.py`, `fusecheck.py` | run small pieces of Apple's code in an emulator to check our numbers |
