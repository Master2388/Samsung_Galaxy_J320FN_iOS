/* songsql_test.c library.sqlitedb: the test song's entries in a copy of a library of iOS 9, made only of SQLite's own calls; twice, because a second run must change nothing.
 * Without an argument it only checks that the text is complete.  cc tests/songsql_test.c -lsqlite3 */
#include <assert.h>
#include <sqlite3.h>
#include <stdio.h>
#include <string.h>
#include "../tools/iosbin/songsql.h"
#define SONG_MS 180000
#define SONG_BYTES 2152257
static char got[4096];
static int row(void *p, int n, char **v, char **c) { (void)p; (void)c; for (int i = 0; i < n; i++) { strcat(got, v[i] ? v[i] : "-"); strcat(got, "|"); } return 0; }
static const char *ask(sqlite3 *d, const char *q) { char *e = 0; got[0] = 0; if (sqlite3_exec(d, q, row, 0, &e)) { puts(e); assert(0); } return got; }
int main(int argc, char **argv)
{
    static const char sql[] = SONG_SQL(SONG_MS, SONG_BYTES);      /* names, as j3mediad.c gives them */
    sqlite3 *d;
    assert(!strncmp(sql, "BEGIN IMMEDIATE;", 16) && !strcmp(sql + sizeof(sql) - 8, "COMMIT;"));
    assert(!strstr(sql, "SONG_") && strstr(sql, "180000/1000*44100") && strstr(sql, "2152257"));
    if (argc > 1) {
        assert(!sqlite3_open_v2(argv[1], &d, SQLITE_OPEN_READWRITE, 0));
        for (int k = 0; k < 2; k++) {
            ask(d, sql);
            assert(!strcmp(ask(d, "SELECT count(*),sum(in_my_library),sum(remote_location_id) FROM item"), "1|1|0|"));
            assert(!strcmp(ask(d, "SELECT title,path||'/'||location,duration,total_time_ms,file_size,item_artist,album,album_artist,genre FROM item JOIN item_extra USING(item_pid) JOIN "
                "item_playback USING(item_pid) JOIN item_stats USING(item_pid) JOIN item_store USING(item_pid) JOIN item_search USING(item_pid) JOIN item_video USING(item_pid) JOIN base_location "
                "USING(base_location_id) JOIN item_artist USING(item_artist_pid) JOIN album USING(album_pid) JOIN album_artist ON album_artist.album_artist_pid=item.album_artist_pid JOIN genre USING(genre_id)"),
                "Test Track|iTunes_Control/Music/F00/J3TT.m4a|7938000|180000.0|2152257|Test Artist|Test Album|Test Artist|Test|"));
            assert(!strcmp(ask(d, "SELECT count(*) FROM sort_map a JOIN sort_map b ON a.name_order<b.name_order AND a.sort_key>=b.sort_key AND a.name<>'' AND b.name<>''"), "0|"));   /* order and keys agree */
            assert(!strcmp(ask(d, "SELECT count(*) FROM item JOIN sort_map ON title_order=name_order WHERE name='Test Track' AND name_section=title_order_section"), "1|"));
            assert(!strcmp(ask(d, "PRAGMA integrity_check"), "ok|"));
        }
        sqlite3_close(d);
    }
    puts("songsql ok");
    return 0;
}
