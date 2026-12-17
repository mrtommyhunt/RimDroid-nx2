#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Instrument pinned compiler before error cleanup; optional metadata-only fix."""
import pathlib,sys
p=pathlib.Path(sys.argv[1]); t=p.read_text()
a=t.index('static void\nemit_class_name_table (MonoAotCompile *acfg)')
b=t.index('/* Emit the table */',a)
f=t[a:b]
old='''		if (!klass) {
			mono_error_cleanup (error);
			continue;
		}
		hash = hash_for_class (klass) % table_size;'''
assert f.count(old)==1
new='''        if (!klass || !is_ok (error)) {
            fprintf (stderr, "RD original class-name lookup: assembly=%s token=0x%08x MonoError=%u message=%s\\n",
                acfg->image->name, token, (unsigned)mono_error_get_error_code (error),
                is_ok (error) ? "(no error)" : mono_error_get_message (error));
        }'''
if len(sys.argv)>2 and sys.argv[2]=='fix':
    new+='''
        mono_error_cleanup (error);
        guint32 cols [MONO_TYPEDEF_SIZE];
        mono_metadata_decode_table_row (acfg->image, MONO_TABLE_TYPEDEF, i, cols, MONO_TYPEDEF_SIZE);
        /* Nested types are resolved through the outer class, not the top-level name cache. */
        if ((cols [MONO_TYPEDEF_FLAGS] & 7) >= 2)
            continue;
        const char *ns = mono_metadata_string_heap (acfg->image, cols [MONO_TYPEDEF_NAMESPACE]);
        const char *name = mono_metadata_string_heap (acfg->image, cols [MONO_TYPEDEF_NAME]);
        char *rd_full_name = *ns ? g_strdup_printf ("%s.%s", ns, name) : g_strdup (name);
        hash = mono_metadata_str_hash (rd_full_name) % table_size;'''
    f=f.replace(old,new).replace('new_entry->full_name = get_class_full_name_for_hash (klass);','new_entry->full_name = g_strdup (rd_full_name);')
    f=f.replace('entry = (ClassNameTableEntry *)g_ptr_array_index (table, hash);','g_free (rd_full_name);\n\t\tentry = (ClassNameTableEntry *)g_ptr_array_index (table, hash);')
    f=f.replace('table = g_ptr_array_sized_new (table_size);','if (rows > 65000 || table_size > 65000) g_error ("RD class-name table exceeds encoding limit");\n\ttable = g_ptr_array_sized_new (table_size);')
    t=t[:a]+f+t[b:]
    old2='''	if (table_size > 65000 || table->len > 65000) {
		table_size = 0;
		table_len = 0;
	}'''
    assert t.count(old2)==1
    t=t.replace(old2,'\tif (table_size > 65000 || table->len > 65000) g_error ("RD class-name table exceeds encoding limit");')
else:
    t=t[:a]+f.replace(old,new+'\n'+old)+t[b:]
p.write_text(t)
