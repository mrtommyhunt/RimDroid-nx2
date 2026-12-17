// SPDX-License-Identifier: GPL-3.0-or-later
// Original diagnostic appended to the pinned MIT class.c only in the libnx build.
#if HOST_LIBNX
#include "rd_probe_identity.h"
#include <mono/metadata/row-indexes.h>
extern void rd_nx_stage(const char *);
extern void rd_nx_probe_cache_begin(void);
extern int rd_nx_probe_cache_end(void);
static void rd_probe_error(const char *where, MonoError *error)
{
    char line[512];
    snprintf(line,sizeof(line),"%s: MonoError=%u %.380s",where,
        (unsigned)mono_error_get_error_code(error),
        is_ok(error) ? "" : mono_error_get_message(error));
    rd_nx_stage(line);
}
static MonoMethod *rd_probe_resolve(MonoImage *image)
{
    char line[512];
    if (!image || !image->assembly || strcmp(image->assembly->aname.name,"Probe")) {
        rd_nx_stage("Probe identity FAIL: assembly"); return NULL;
    }
    snprintf(line,sizeof(line),"Probe image GUID=%s expected=%s",mono_image_get_guid(image),RD_PROBE_MVID);
    rd_nx_stage(line);
    if (g_ascii_strcasecmp(mono_image_get_guid(image),RD_PROBE_MVID)) {
        rd_nx_stage("Probe identity FAIL: MVID"); return NULL;
    }
    guint32 token=0,method_token=0,method_start=0,method_end=0;
    int rows=table_info_get_rows(&image->tables[MONO_TABLE_TYPEDEF]);
    int methods=table_info_get_rows(&image->tables[MONO_TABLE_METHOD]);
    snprintf(line,sizeof(line),"Metadata rows TypeDef=%d MethodDef=%d",rows,methods);rd_nx_stage(line);
    if (rows!=2 || methods!=1) {rd_nx_stage("Unexpected Probe metadata shape");return NULL;}
    for(int i=0;i<rows;i++){
        guint32 c[MONO_TYPEDEF_SIZE];
        mono_metadata_decode_table_row(image,MONO_TABLE_TYPEDEF,i,c,MONO_TYPEDEF_SIZE);
        const char *ns=mono_metadata_string_heap(image,c[MONO_TYPEDEF_NAMESPACE]);
        const char *name=mono_metadata_string_heap(image,c[MONO_TYPEDEF_NAME]);
        guint32 t=MONO_TOKEN_TYPE_DEF | (i+1);
        snprintf(line,sizeof(line),"TypeDef 0x%08x %s.%s flags=0x%x methodList=%u",t,ns,name,c[MONO_TYPEDEF_FLAGS],c[MONO_TYPEDEF_METHOD_LIST]);
        rd_nx_stage(line);
        if(!strcmp(ns,"RimDroidNX2") && !strcmp(name,"Probe")){
            if(token || c[MONO_TYPEDEF_FLAGS]!=0x100181)return NULL;
            token=t; method_start=c[MONO_TYPEDEF_METHOD_LIST];
            if(i+1==rows)method_end=methods+1;
            else {guint32 next[MONO_TYPEDEF_SIZE];mono_metadata_decode_table_row(image,MONO_TABLE_TYPEDEF,i+1,next,MONO_TYPEDEF_SIZE);method_end=next[MONO_TYPEDEF_METHOD_LIST];}
        }
    }
    for(int i=0;i<methods;i++){
        guint32 c[MONO_METHOD_SIZE];
        mono_metadata_decode_table_row(image,MONO_TABLE_METHOD,i,c,MONO_METHOD_SIZE);
        const char *name=mono_metadata_string_heap(image,c[MONO_METHOD_NAME]);
        guint32 t=MONO_TOKEN_METHOD_DEF | (i+1);
        // MethodDef signature is checked below from the resolved MonoMethod.
        snprintf(line,sizeof(line),"MethodDef 0x%08x %s flags=0x%x RVA=0x%x",t,name,c[MONO_METHOD_FLAGS],c[MONO_METHOD_RVA]);rd_nx_stage(line);
        if(!strcmp(name,"Answer") && (guint32)(i+1)>=method_start && (guint32)(i+1)<method_end && c[MONO_METHOD_FLAGS]==0x96)
            method_token=t;
    }
    if(token!=0x02000002 || method_token!=0x06000001){rd_nx_stage("Probe token identity FAIL");return NULL;}
    ERROR_DECL(error);
    rd_nx_probe_cache_begin();
    MonoClass *klass=mono_class_from_name_checked(image,"RimDroidNX2","Probe",error);
    int cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked name lookup",error);
    snprintf(line,sizeof(line),"Checked lookup class=%p cache status=%d",(void*)klass,cache);rd_nx_stage(line);
    gboolean ok=is_ok(error);
    mono_error_cleanup(error);
    // cache bit 1: swallowed nested AOT metadata error; bit 2: verified target cache miss.
    if(!ok || (cache&1)){rd_nx_stage("Class resolution FAIL: metadata error; no fallback");return NULL;}
    if(!klass || (cache&2)){rd_nx_stage("Repaired name lookup FAIL; token fallback disabled");return NULL;}
    rd_nx_stage("Repaired name lookup PASS (no token fallback)");
    if(m_class_get_image(klass)!=image || mono_class_get_type_token(klass)!=token ||
       strcmp(m_class_get_name(klass),"Probe") || strcmp(m_class_get_name_space(klass),"RimDroidNX2")){
        rd_nx_stage("Resolved class identity FAIL");return NULL;
    }
    if(mono_class_has_failure(klass)){
        ERROR_DECL(failure);
        mono_error_set_for_class_failure(failure,klass);
        rd_probe_error("Class has deferred failure",failure);mono_error_cleanup(failure);return NULL;
    }
    ERROR_DECL(init_error);
    rd_nx_probe_cache_begin();
    gboolean initialized=mono_class_init_checked(klass,init_error);
    cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked class initialization",init_error);
    ok=initialized && is_ok(init_error) && !(cache&1) && !mono_class_has_failure(klass);
    mono_error_cleanup(init_error);
    if(!ok){rd_nx_stage("Class initialization FAIL");return NULL;}
    rd_nx_stage("Original managed class resolution PASS");
    ERROR_DECL(method_error);
    rd_nx_probe_cache_begin();
    MonoMethod *m=mono_get_method_checked(image,method_token,klass,NULL,method_error);
    cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked MethodDef lookup",method_error);
    ok=is_ok(method_error) && !(cache&1);
    mono_error_cleanup(method_error);
    if(!ok || !m || m->klass!=klass || m->token!=method_token || strcmp(m->name,"Answer") ||
       m->flags!=0x96 || m->iflags!=0){rd_nx_stage("Method identity FAIL");return NULL;}
    ERROR_DECL(sig_error);
    rd_nx_probe_cache_begin();
    MonoMethodSignature *sig=mono_method_signature_checked(m,sig_error);
    cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked method signature",sig_error);
    ok=is_ok(sig_error) && !(cache&1);
    mono_error_cleanup(sig_error);
    if(!ok || !sig || !sig->ret || sig->param_count!=0 || sig->hasthis || sig->generic_param_count ||
       sig->ret->type!=MONO_TYPE_I4 || m_type_is_byref(sig->ret)){rd_nx_stage("Method signature FAIL");return NULL;}
    rd_nx_stage("Validated static Int32 Answer() token 0x06000001");
    return m;
}
MonoMethod *rd_nx_probe_method(MonoImage *image)
{
    MonoMethod *m;
    MONO_ENTER_GC_UNSAFE;
    m=rd_probe_resolve(image);
    MONO_EXIT_GC_UNSAFE;
    return m;
}
#include "rd_stress_identity.h"
static MonoMethod *rd_stress_resolve(MonoImage *image,const char *method_name)
{
    const char *allowed[]={"Allocation","Collect","Exceptions","Generics","Reflection","Interop","Threading","CollectRepeated","DelegateOnly","ThreadConstruct","Ping"};
    gboolean allowed_name=FALSE;
    for(unsigned i=0;i<sizeof(allowed)/sizeof(allowed[0]);i++) if(!strcmp(method_name,allowed[i]))allowed_name=TRUE;
    if(!allowed_name || !image || !image->assembly || strcmp(image->assembly->aname.name,"Stress") ||
       g_ascii_strcasecmp(mono_image_get_guid(image),RD_STRESS_MVID)){rd_nx_stage("Stress identity FAIL");return NULL;}
    guint32 token=0, method_token=0, start=0,end=0;
    int rows=table_info_get_rows(&image->tables[MONO_TABLE_TYPEDEF]);
    int methods=table_info_get_rows(&image->tables[MONO_TABLE_METHOD]);
    if(rows<2 || rows>64 || methods<7 || methods>128)return NULL;
    for(int i=0;i<rows;i++){
        guint32 c[MONO_TYPEDEF_SIZE];
        mono_metadata_decode_table_row(image,MONO_TABLE_TYPEDEF,i,c,MONO_TYPEDEF_SIZE);
        if(!strcmp(mono_metadata_string_heap(image,c[MONO_TYPEDEF_NAMESPACE]),"RimDroidNX2") &&
           !strcmp(mono_metadata_string_heap(image,c[MONO_TYPEDEF_NAME]),"Stress")){
            if(token || c[MONO_TYPEDEF_FLAGS]!=0x100181)return NULL;
            token=MONO_TOKEN_TYPE_DEF|(i+1);start=c[MONO_TYPEDEF_METHOD_LIST];end=methods+1;
            if(i+1<rows){guint32 next[MONO_TYPEDEF_SIZE];mono_metadata_decode_table_row(image,MONO_TABLE_TYPEDEF,i+1,next,MONO_TYPEDEF_SIZE);end=next[MONO_TYPEDEF_METHOD_LIST];}
        }
    }
    if(!token || start<1 || end<=start || end>(guint32)methods+1)return NULL;
    for(guint32 i=start;i<end;i++){
        guint32 c[MONO_METHOD_SIZE];mono_metadata_decode_table_row(image,MONO_TABLE_METHOD,i-1,c,MONO_METHOD_SIZE);
        if(!strcmp(mono_metadata_string_heap(image,c[MONO_METHOD_NAME]),method_name)){
            if(method_token || c[MONO_METHOD_FLAGS]!=0x96)return NULL;
            method_token=MONO_TOKEN_METHOD_DEF|i;
        }
    }
    if(!method_token)return NULL;
    ERROR_DECL(error);
    rd_nx_probe_cache_begin();
    MonoClass *klass=mono_class_from_name_checked(image,"RimDroidNX2","Stress",error);
    int cache=rd_nx_probe_cache_end();
    rd_probe_error("Stress checked name lookup",error);
    gboolean ok=is_ok(error) && !(cache&1);
    mono_error_cleanup(error);
    if(!ok || !klass){rd_nx_stage("Stress class lookup FAIL");return NULL;}
    if(m_class_get_image(klass)!=image || mono_class_get_type_token(klass)!=token ||
       strcmp(m_class_get_name(klass),"Stress") || strcmp(m_class_get_name_space(klass),"RimDroidNX2")){
        rd_nx_stage("Resolved class identity FAIL");return NULL;
    }
    if(mono_class_has_failure(klass)){
        ERROR_DECL(failure);
        mono_error_set_for_class_failure(failure,klass);
        rd_probe_error("Class has deferred failure",failure);mono_error_cleanup(failure);return NULL;
    }
    ERROR_DECL(init_error);
    rd_nx_probe_cache_begin();
    gboolean initialized=mono_class_init_checked(klass,init_error);
    cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked class initialization",init_error);
    ok=initialized && is_ok(init_error) && !(cache&1) && !mono_class_has_failure(klass);
    mono_error_cleanup(init_error);
    if(!ok){rd_nx_stage("Class initialization FAIL");return NULL;}
    rd_nx_stage("Stress class resolution PASS");
    ERROR_DECL(method_error);
    rd_nx_probe_cache_begin();
    MonoMethod *m=mono_get_method_checked(image,method_token,klass,NULL,method_error);
    cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked MethodDef lookup",method_error);
    ok=is_ok(method_error) && !(cache&1);
    mono_error_cleanup(method_error);
    if(!ok || !m || m->klass!=klass || m->token!=method_token || strcmp(m->name,method_name) ||
       m->flags!=0x96 || m->iflags!=0){rd_nx_stage("Method identity FAIL");return NULL;}
    ERROR_DECL(sig_error);
    rd_nx_probe_cache_begin();
    MonoMethodSignature *sig=mono_method_signature_checked(m,sig_error);
    cache=rd_nx_probe_cache_end();
    rd_probe_error("Checked method signature",sig_error);
    ok=is_ok(sig_error) && !(cache&1);
    mono_error_cleanup(sig_error);
    if(!ok || !sig || !sig->ret || sig->param_count!=0 || sig->hasthis || sig->generic_param_count ||
       sig->ret->type!=MONO_TYPE_I4 || m_type_is_byref(sig->ret)){rd_nx_stage("Method signature FAIL");return NULL;}
    rd_nx_stage("Validated static Int32 Stress method");
    return m;
}
MonoMethod *rd_nx_stress_method(MonoImage *image,const char *method_name)
{
    MonoMethod *m;
    MONO_ENTER_GC_UNSAFE;
    m=rd_stress_resolve(image,method_name);
    MONO_EXIT_GC_UNSAFE;
    return m;
}

#endif
