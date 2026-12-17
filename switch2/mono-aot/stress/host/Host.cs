// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Runtime.InteropServices;
using RimDroidNX2;
NativeLibrary.SetDllImportResolver(typeof(Stress).Assembly, (name, assembly, path) =>
    name == "__Internal" ? NativeLibrary.Load(System.IO.Path.GetFullPath(args[0])) : IntPtr.Zero);
foreach (string name in new[]{"Allocation","Collect","Exceptions","Generics","Reflection","Interop","CollectRepeated","DelegateOnly","ThreadConstruct","Ping","Threading"})
{
    int result = (int)typeof(Stress).GetMethod(name).Invoke(null,null);
    Console.WriteLine($"HOST .NET 9 {name}: {result}");
    if (result != 42) return 1;
}
return 0;
