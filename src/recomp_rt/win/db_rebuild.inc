static int rebuild(Db *db, char *log, size_t room)
{
    out_index = malloc(db->index_size);
    if (!out_index) return 0;
    memcpy(out_index, db->index, db->index_size);
    out_index_size = db->index_size;
    for (int f = 0; f < db->nfiles; f++) {
        if (!db->files[f].changed) continue;
        int order[T_IDS], n = 0;
        for (int t = 0; t < T_IDS; t++)
            if (db->e[t].table >= 0 && db->e[t].file == f) order[n++] = t;
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && db->e[order[j]].off < db->e[order[j - 1]].off; j--) {
                int x = order[j]; order[j] = order[j - 1]; order[j - 1] = x;
            }
        /* The tables must cover the file from 0 to its end, one after the other. */
        size_t at = 0, total = 0;
        for (int i = 0; i < n; i++) {
            DbEntry *e = &db->e[order[i]];
            if ((size_t)e->off != at) { snprintf(log, room, "%s has bytes outside its tables", db->files[f].name); return 0; }
            at += (size_t)e->count * (size_t)rsize(db, order[i]);
            total += ((size_t)e->count + db->add_n[order[i]]) * (size_t)rsize(db, order[i]);
        }
        size_t tail = db->files[f].size - at;    /* bytes after the last table stay after it (September 2010 ODB:
                                                    164 bytes after the preferences of staff.dat) */
        total += tail;
        uint8_t *out = malloc(total ? total : 1);
        if (!out) return 0;
        size_t put = 0;
        for (int i = 0; i < n; i++) {
            int t = order[i];
            DbEntry *e = &db->e[t];
            size_t rs = (size_t)rsize(db, t), old = (size_t)e->count * rs;
            memcpy(out + put, db->files[f].data + e->off, old);
            memcpy(out + put + old, db->add[t], db->add_n[t] * rs);
            put32(out_index + e->pos + 0x37, (uint32_t)(e->count + (int)db->add_n[t]));
            put32(out_index + e->pos + 0x3b, (uint32_t)put);
            put += old + db->add_n[t] * rs;
        }
        memcpy(out + put, db->files[f].data + at, tail);
        out_data[f] = out;
        out_size[f] = total;
    }
    return 1;
}
