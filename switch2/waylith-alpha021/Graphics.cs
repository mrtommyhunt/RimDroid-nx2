// SPDX-License-Identifier: GPL-3.0-or-later
using System.Runtime.InteropServices;
public static class Graphics {
    public static int Main() {
        int palette=0;
        for(int i=0;i<600;i++){
            int x=i%240;
            int buttons=Frame(i, (x<120?x:239-x) | (palette<<8));
            if(buttons<0)return 5;
            if((buttons&1)!=0)palette^=1;
            if((buttons&2)!=0)break;
        }
        return Frame(-1,0)==0 ? 42 : 6;
    }
    [DllImport("WaylithLocal",EntryPoint="Rd21Frame",ExactSpelling=true,CallingConvention=CallingConvention.Cdecl)]
    private static extern int Frame(int index,int state);
}
