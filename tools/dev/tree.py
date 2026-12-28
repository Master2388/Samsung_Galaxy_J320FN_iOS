import os,sys,hashlib
r=sys.argv[1]
for d,ds,fs in os.walk(r):
    for n in sorted(ds+fs):
        p=os.path.join(d,n);s=os.lstat(p);h=''
        if os.path.islink(p): h=os.readlink(p)
        elif n in fs:
            try: h=hashlib.sha1(open(p,'rb').read()).hexdigest()
            except OSError as e: h='unreadable'
        print(os.path.relpath(p,r),oct(s.st_mode),s.st_uid,s.st_gid,s.st_size if n in fs else '',s.st_flags,h)
