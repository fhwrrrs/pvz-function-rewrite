Windows x86 debug executable from the upstream Visual Studio project.
Build: msbuild PlantsVsZombies.sln /p:Configuration=Debug /p:Platform=x86

The ZIP contains the original MSBuild output under its original name, LawnProject.exe.
It is an executable-only package, not a Windows installer or a bundled game.
Use your own authorized Windows game data in a separate folder. Upstream calls for
main.pak, properties and the matching original runtime DLLs, including bass.dll,
DynamicContentLib.dll and XLayout.dll as applicable to your setup. None are included.
Do not overwrite your existing game or copy personal saved games into the package.

See BUILDINFO.txt for the source revision shared with the Linux artifact.
