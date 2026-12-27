"""songsql_test.py [copy of a MediaLibrary.sqlitedb]: tools/sound/songsql.py with an invented song.  The copy is changed."""
import os, sqlite3, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../tools/sound"))
import songsql as s

assert s.key("Recently Added").hex() == "304b312d31434f3f5904292f2f312f011201dcbedc0800"
frame = bytes.fromhex("fffb5000") + bytes(32) + b"Xing" + struct.pack(">II", 1, 1000)
fake = b"ID3\3\0\0\0\0\0\4....".ljust(14, b".") + frame.ljust(4000, b"\0")
assert s.mp3(fake)[:3] == (1152000, 44100, 26122)
if len(sys.argv) > 1:
    db = sqlite3.connect(sys.argv[1], isolation_level=None)
    for n, k in db.execute("SELECT name,sort_key FROM sort_map"):
        if n.replace(" ", "").isascii() and n.replace(" ", "").isalpha() and not n.startswith("Test"):
            assert s.key(s.sorted_name(n)) == bytes(k), n
    text = s.sql(fake, db, "Quiet Song", "The Makers", "It's Not".replace("'", ""), "Folk")
    for _ in range(2):                          # a second time changes nothing
        db.executescript(text)
        one = lambda q: db.execute(q).fetchall()
        assert one("SELECT count(*),sum(in_my_library),sum(remote_location_id) FROM item") == [(1, 1, 0)]
        assert one("SELECT title,path||'/'||location,duration,file_size,item_artist,album,album_artist,genre FROM item JOIN item_extra USING(item_pid) "
                   "JOIN item_playback USING(item_pid) JOIN item_stats USING(item_pid) JOIN item_store USING(item_pid) JOIN item_search USING(item_pid) "
                   "JOIN item_video USING(item_pid) JOIN base_location USING(base_location_id) JOIN item_artist USING(item_artist_pid) JOIN album USING(album_pid) "
                   "JOIN album_artist ON album_artist.album_artist_pid=item.album_artist_pid JOIN genre USING(genre_id)") == [
            ("Quiet Song", s.FOLDER + "/" + s.FILE, 1152000, len(fake), "The Makers", "Its Not", "The Makers", "Folk")]
        assert one("SELECT count(*) FROM sort_map a JOIN sort_map b ON a.name_order<b.name_order AND a.sort_key>=b.sort_key AND a.name<>'' AND b.name<>''") == [(0,)]
        for t in ("item_extra", "item_store", "item_artist", "album", "album_artist", "genre"):
            assert one("SELECT count(*) FROM " + t) == [(1,)], t
        assert one("SELECT count(*) FROM sort_map WHERE name LIKE 'Test%'") == [(0,)]
        assert one("PRAGMA integrity_check") == [("ok",)]
print("songsql ok")
