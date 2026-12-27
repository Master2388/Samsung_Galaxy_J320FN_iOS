/* One test song for Music (Run 260), made by tools/sound/testsong.py: plain SQLite, as iTunes would fill the library of iOS 9 (version 1360010).
 * The order numbers are places in sort_map between "Recently Played" and "Top 25 Most Played", 19 is the letter T; a key is '0', two bytes less one for
 * each letter as in the entries that iOS made itself, then the lengths.  The triggers of item_store set in_my_library.  All or nothing. */
#define SONG_FOLDER "iTunes_Control/Music/F00"
#define SONG_FILE   "J3TT.m4a"
/* two steps, so that names given for the numbers are replaced before they become text (Run 260 failed there) */
#define SONG_SQL(ms, bytes) SONG_SQL_(ms, bytes)
#define SONG_SQL_(ms, bytes) \
    "BEGIN IMMEDIATE;" \
    "INSERT OR IGNORE INTO sort_map VALUES('Test',26306674688,19,X'304F314D4F010801DC0800')," \
    "('Test Album',26843545600,19,X'304F314D4F04293F2B5141010E01DCC1DC0900'),('Test Artist',27380416512,19,X'304F314D4F04294B4F394D4F010F01DCC1DC0900')," \
    "('Test Track',27917287424,19,X'304F314D4F044F4B292D3D010E01DCC1DC0900');" \
    "INSERT OR IGNORE INTO base_location VALUES(3840,'" SONG_FOLDER "');" \
    "INSERT OR IGNORE INTO genre(genre_id,genre,representative_item_pid) VALUES(3203001,'Test',320300000001);" \
    "INSERT OR IGNORE INTO item_artist(item_artist_pid,item_artist,representative_item_pid) VALUES(320300000002,'Test Artist',320300000001);" \
    "INSERT OR IGNORE INTO album_artist(album_artist_pid,album_artist,representative_item_pid) VALUES(320300000003,'Test Artist',320300000001);" \
    "INSERT OR IGNORE INTO album(album_pid,album,album_artist_pid,representative_item_pid,album_year) VALUES(320300000004,'Test Album',320300000003,320300000001,2026);" \
    "INSERT OR IGNORE INTO item(item_pid,media_type,title_order,title_order_section,item_artist_pid,item_artist_order,item_artist_order_section,series_name_order_section," \
    "album_pid,album_order,album_order_section,album_artist_pid,album_artist_order,album_artist_order_section,composer_order_section,genre_id,genre_order,genre_order_section," \
    "disc_number,track_number,base_location_id,date_added) VALUES(320300000001,8,27917287424,19,320300000002,27380416512,19,27," \
    "320300000004,26843545600,19,320300000003,27380416512,19,27,3203001,26306674688,19,1,1,3840,820152000);" \
    "INSERT OR IGNORE INTO item_extra(item_pid,title,disc_count,track_count,total_time_ms,year,location,file_size,media_kind,date_modified,location_kind_id)" \
    " VALUES(320300000001,'Test Track',1,1," #ms ",2026,'" SONG_FILE "'," #bytes ",1,820152000,42);" \
    "INSERT OR IGNORE INTO item_playback(item_pid,audio_format,bit_rate,duration,sample_rate) VALUES(320300000001,502,96," #ms "/1000*44100,44100);" \
    "INSERT OR IGNORE INTO item_stats(item_pid) VALUES(320300000001);" \
    "INSERT OR IGNORE INTO item_video(item_pid) VALUES(320300000001);" \
    "INSERT OR IGNORE INTO item_search(item_pid) VALUES(320300000001);" \
    "INSERT OR IGNORE INTO item_store(item_pid,sync_id,sync_in_my_library) VALUES(320300000001,320300000001,1);" \
    "COMMIT;"
