using System;
using System.Runtime.InteropServices;

public static class DbgLine
{
    [DllImport("dbghelp.dll", SetLastError = true)]
    public static extern bool SymInitialize(IntPtr hProcess, string UserSearchPath, bool fInvadeProcess);

    [DllImport("dbghelp.dll", SetLastError = true)]
    public static extern ulong SymLoadModuleEx(IntPtr hProcess, IntPtr hFile, string ImageName,
        string ModuleName, ulong BaseOfDll, uint DllSize, IntPtr Data, uint Flags);

    [StructLayout(LayoutKind.Sequential)]
    public struct IMAGEHLP_LINE64
    {
        public uint SizeOfStruct;
        public IntPtr Key;
        public uint LineNumber;
        public IntPtr FileName;
        public ulong Address;
    }

    [DllImport("dbghelp.dll", SetLastError = true)]
    public static extern bool SymGetLineFromAddr64(IntPtr hProcess, ulong Address,
        out uint Displacement, ref IMAGEHLP_LINE64 Line);

    public static string[] Resolve(string exe, ulong[] rvas)
    {
        IntPtr hp = new IntPtr(0x2A2A);
        SymInitialize(hp, null, false);
        SymLoadModuleEx(hp, IntPtr.Zero, exe, null, 0x400000, 0, IntPtr.Zero, 0);
        string[] res = new string[rvas.Length];
        for (int i = 0; i < rvas.Length; i++)
        {
            IMAGEHLP_LINE64 ln = new IMAGEHLP_LINE64();
            ln.SizeOfStruct = (uint)Marshal.SizeOf(typeof(IMAGEHLP_LINE64));
            uint d;
            if (SymGetLineFromAddr64(hp, 0x400000 + rvas[i], out d, ref ln))
                res[i] = "0x" + rvas[i].ToString("X") + " -> " +
                         System.IO.Path.GetFileName(Marshal.PtrToStringAnsi(ln.FileName)) + ":" + ln.LineNumber;
            else
                res[i] = "0x" + rvas[i].ToString("X") + " -> (no line)";
        }
        return res;
    }
}