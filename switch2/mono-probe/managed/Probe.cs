// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Reflection;

namespace RimDroidNX2 {
    public static class Probe {
        public static int Answer() { return 6 * 7; }
        public static int Allocation() {
            var bytes = new byte[65536];
            bytes[0]=19; bytes[bytes.Length-1]=23;
            return bytes[0]+bytes[bytes.Length-1];
        }
        public static int Reflection() {
            var m=typeof(Probe).GetMethod("Answer", BindingFlags.Public|BindingFlags.Static);
            return m==null ? -1 : (int)m.Invoke(null,null)!;
        }
        public static int Exceptions() {
            try { throw new InvalidOperationException("synthetic"); }
            catch(InvalidOperationException e) { return e.Message=="synthetic"?42:-1; }
        }
        public static int Collect() {
            var live=new byte[4096]; live[0]=42;
            GC.Collect(); GC.WaitForPendingFinalizers();
            int value=live[0]; GC.KeepAlive(live); return value;
        }
        public static int Main(){
            Func<int>[] tests={Answer,Allocation,Reflection,Exceptions,Collect};
            foreach(var test in tests){
                int value=test();
                Console.WriteLine(test.Method.Name+": "+value);
                if(value!=42)return 1;
            }
            return 0;
        }
    }
}
