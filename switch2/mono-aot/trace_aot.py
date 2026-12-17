#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
import pathlib,sys
f=pathlib.Path(sys.argv[1]);t=f.read_text()
anchor="gboolean\nmono_aot_get_class_from_name (MonoImage *image, const char *name_space, const char *name, MonoClass **klass)"
assert t.count(anchor)==2
decls= """
#if HOST_LIBNX
static __thread int rd_probe_trace_active;
static __thread int rd_probe_trace_status;
void rd_nx_probe_cache_begin (void) { rd_probe_trace_status=0; rd_probe_trace_active=1; }
int rd_nx_probe_cache_end (void) { rd_probe_trace_active=0; return rd_probe_trace_status; }
#endif
"""
t=t.replace(anchor,decls+anchor,1)
a=t.index(anchor)
b=t.index("\nGHashTable *\nmono_aot_get_weak_field_indexes",a)
fn=t[a:b]
def patch(old,new):
    global fn
    assert fn.count(old)==1,(old,fn.count(old))
    fn=fn.replace(old,new,1)
patch("\tif (!amodule || (amodule == AOT_MODULE_NOT_FOUND) || !amodule->class_name_table)",'''#if HOST_LIBNX
    int rd_target = rd_probe_trace_active && !strcmp(name_space,"RimDroidNX2") && !strcmp(name,"Probe");
    if(rd_target) rd_nx_stage("AOT name-cache lookup RimDroidNX2.Probe");
#endif
\tif (!amodule || (amodule == AOT_MODULE_NOT_FOUND) || !amodule->class_name_table)''')
patch("\thash = mono_metadata_str_hash (full_name) % table_size;",'''\thash = mono_metadata_str_hash (full_name) % table_size;
#if HOST_LIBNX
    if(rd_target){
        char line[128];
        snprintf(line,sizeof(line),"AOT name-cache buckets=%u hash bucket=%u entry row=%u next=%u",table_size,hash,table[hash*2],table[hash*2+1]);
        rd_nx_stage(line);
    }
#endif''')
patch("\t\t\t\tif (!is_ok (error))\n\t\t\t\t\tmono_error_cleanup (error); /* FIXME don't swallow the error */",'''                if (!is_ok (error)) {
#if HOST_LIBNX
                    if(rd_probe_trace_active){
                        rd_probe_trace_status |= 1;
                        rd_nx_stage("AOT name-cache nested metadata error:");
                        rd_nx_stage(mono_error_get_message(error));
                    }
#endif
                    mono_error_cleanup (error);
                }
#if HOST_LIBNX
                if(rd_target) rd_nx_stage(*klass ? "AOT name-cache matched class" : "AOT name-cache matched row but class NULL");
#endif''')
patch("\n\treturn TRUE;\n}",'''
#if HOST_LIBNX
    if(rd_target && !*klass){
        rd_probe_trace_status |= 2;
        rd_nx_stage("AOT name-cache definite miss");
    }
#endif
\treturn TRUE;
}''')
t=t[:a]+fn+t[b:]
f.write_text(t)
