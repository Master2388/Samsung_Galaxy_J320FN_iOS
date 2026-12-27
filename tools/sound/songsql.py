"""songsql.py song.mp3 MediaLibrary.sqlitedb out.h title artist album genre: the entries for one song of your own in the library of iOS 9 (version
1360010), as plain SQL in a header for tools/iosbin/j3mediad.c.  The library is only read (use a copy): the places in its sort list come from it.
The header names your song, so it belongs in out/, not in the repository.

A place in sort_map is a number between those of the two neighbours; sections are A = 0 to Z = 25.  A sort key is '0', one byte per letter
(0x29 + 2 * its place in the alphabet, a space is 4), 1, the length + 4, 1, then runs: 0xDC for a capital, 0xC6 - n for n others before a capital,
4 + n for the last n, 0.  All of iOS's own entries made of letters agree with this (tests/songsql_test.py checks them)."""
import sqlite3, struct, sys

NEW, OLD = 320300000101, 320300000001           # our song, written afresh; the test track of Runs 260 and 261, which goes
FOLDER, FILE, GENRE = "iTunes_Control/Music/F00", "J3S1.mp3", 3203002


def key(name):
    main, runs, n = bytearray(b"0"), bytearray(), 0
    for c in name:
        if not (c == " " or c.isascii() and c.isalpha()):
            raise ValueError("only letters and spaces: " + name)
        main.append(4 if c == " " else 0x29 + 2 * (ord(c.upper()) - 65))
        if c.isupper():
            if n:
                runs.append(0xC6 - n)
            runs.append(0xDC)
            n = 0
        else:
            n += 1
    if n:
        runs.append(4 + n)
    return bytes(main) + b"\1" + bytes([4 + len(name)]) + b"\1" + bytes(runs) + b"\0"


def sorted_name(name):
    return name[4:] if name.startswith("The ") else name


def mp3(data):
    """milliseconds and kbit/s of an MP3 with a Xing header (MPEG-1 layer III)"""
    at = 0
    if data[:3] == b"ID3":
        at = 10 + (data[6] << 21 | data[7] << 14 | data[8] << 7 | data[9])
    if data[at] != 0xFF or data[at + 1] & 0xFE != 0xFA:
        raise ValueError("no MPEG-1 layer III at the start")
    rate = (44100, 48000, 32000)[data[at + 2] >> 2 & 3]
    x = max(data.find(b"Xing", at, at + 200), data.find(b"Info", at, at + 200))
    if x < 0 or not data[x + 7] & 1:
        raise ValueError("no frame count")
    samples = struct.unpack(">I", data[x + 8:x + 12])[0] * 1152
    return samples, rate, samples * 1000 // rate, (len(data) - at) * 8 * rate // samples // 1000


def sql(data, db, title, artist, album, genre):
    samples, rate, ms, kbit = mp3(data)
    q = lambda s: "'" + s.replace("'", "''") + "'"
    known = [(o, k.encode() if isinstance(k, str) else bytes(k), n) for n, o, k in db.execute("SELECT name,name_order,sort_key FROM sort_map")
             if not n.startswith("Test")]
    place = {}
    for n in sorted({title, artist, album, genre}, key=lambda n: key(sorted_name(n))):
        k, same = key(sorted_name(n)), [o for o, _, m in known if m == n]
        low = max([o for o, j, _ in known if j < k] or [0])
        high = min([o for o, j, _ in known if j > k] or [low + 2 ** 32])
        place[n] = same[0] if same else (low + high) // 2
        if not same:
            known.append((place[n], k, n))
    sec = {n: ord(sorted_name(n)[0].upper()) - 65 for n in place}
    pair = lambda n: "%d,%d" % (place[n], sec[n])
    out = ["BEGIN IMMEDIATE"]
    out += ["DELETE FROM %s WHERE %s=%d" % (t, c, song + d) for song in (OLD, NEW) for t, c, d in (
        ("item", "item_pid", 0), ("item_extra", "item_pid", 0), ("item_playback", "item_pid", 0), ("item_stats", "item_pid", 0), ("item_video", "item_pid", 0),
        ("item_search", "item_pid", 0), ("item_store", "item_pid", 0), ("item_artist", "item_artist_pid", 1), ("album_artist", "album_artist_pid", 2),
        ("album", "album_pid", 3))]
    out += ["DELETE FROM genre WHERE genre_id IN(3203001,%d)" % GENRE, "DELETE FROM sort_map WHERE name IN('Test','Test Album','Test Artist','Test Track')"]
    out += ["INSERT OR IGNORE INTO sort_map VALUES(%s,%s,X'%s')" % (q(n), pair(n), key(sorted_name(n)).hex().upper()) for n in place]
    out += [
        "INSERT OR IGNORE INTO base_location VALUES(3840,'%s')" % FOLDER,
        "INSERT OR IGNORE INTO genre(genre_id,genre,representative_item_pid) VALUES(%d,%s,%d)" % (GENRE, q(genre), NEW),
        "INSERT OR IGNORE INTO item_artist(item_artist_pid,item_artist,representative_item_pid) VALUES(%d,%s,%d)" % (NEW + 1, q(artist), NEW),
        "INSERT OR IGNORE INTO album_artist(album_artist_pid,album_artist,representative_item_pid) VALUES(%d,%s,%d)" % (NEW + 2, q(artist), NEW),
        "INSERT OR IGNORE INTO album(album_pid,album,album_artist_pid,representative_item_pid) VALUES(%d,%s,%d,%d)" % (NEW + 3, q(album), NEW + 2, NEW),
        "INSERT OR IGNORE INTO item(item_pid,media_type,title_order,title_order_section,item_artist_pid,item_artist_order,item_artist_order_section,"
        "series_name_order_section,album_pid,album_order,album_order_section,album_artist_pid,album_artist_order,album_artist_order_section,"
        "composer_order_section,genre_id,genre_order,genre_order_section,disc_number,track_number,base_location_id,date_added) VALUES("
        "%d,8,%s,%d,%s,27,%d,%s,%d,%s,27,%d,%s,1,1,3840,820200000)" % (NEW, pair(title), NEW + 1, pair(artist), NEW + 3, pair(album), NEW + 2, pair(artist), GENRE, pair(genre)),
        "INSERT OR IGNORE INTO item_extra(item_pid,title,disc_count,track_count,total_time_ms,location,file_size,media_kind,date_modified,location_kind_id)"
        " VALUES(%d,%s,1,1,%d,'%s',%d,1,820200000,42)" % (NEW, q(title), ms, FILE, len(data)),
        "INSERT OR IGNORE INTO item_playback(item_pid,audio_format,bit_rate,duration,sample_rate) VALUES(%d,301,%d,%d,%d)" % (NEW, kbit, samples, rate)]
    out += ["INSERT OR IGNORE INTO %s(item_pid) VALUES(%d)" % (t, NEW) for t in ("item_stats", "item_video", "item_search")]
    out += ["INSERT OR IGNORE INTO item_store(item_pid,sync_id,sync_in_my_library) VALUES(%d,%d,1)" % (NEW, NEW), "COMMIT"]
    return ";".join(out) + ";"


if __name__ == "__main__":
    song = open(sys.argv[1], "rb").read()
    lib = sqlite3.connect("file:%s?mode=ro" % sys.argv[2], uri=True)
    text = sql(song, lib, *sys.argv[4:8])
    with open(sys.argv[3], "w") as f:
        f.write("/* made by tools/sound/songsql.py */\n#define SONG_BYTES %d\n#define SONG_FOLDER \"%s\"\n#define SONG_FILE \"%s\"\n#define SONG_TEXT %s\n"
                % (len(song), FOLDER, FILE, '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'))
    print("song entries: %d letters of SQL" % len(text))
