Windows x86 optimized Release executable from the Visual Studio project.
Build: msbuild PlantsVsZombies.sln /p:Configuration=Release /p:Platform=x86

The ZIP contains the original MSBuild output under its original name, LawnProject.exe.
It uses /O2 and the static retail CRT (/MT), with NDEBUG and without _DEBUG.
Regular credits music, active-play time and XML fallback are preserved; Debug-only
keys are not enabled by this build. No Debug executable or PDB is included.
It is an executable-only package, not a Windows installer or a bundled game.
Use your own authorized Windows game data in a separate folder. Upstream calls for
main.pak, properties and the matching original runtime DLLs, including bass.dll,
DynamicContentLib.dll and XLayout.dll as applicable to your setup. None are included.
Do not overwrite your existing game or copy personal saved games into the package.

See BUILDINFO.txt for the source revision shared with the Linux artifact.
