# tilefile.py IMAGE OUTDIR : copies the sqlite tile store out of a /var image (stays in out/keep, never published); prints sizes only
import sys,re
src=open(__file__.replace('tilefile','hfsget')).read().replace(r"/Library/Logs/|j3geod|/var/log|/log/|crash|\.ips|panic",r"MapTiles|GeoServices.*(db|sqlite)");exec(compile(src.replace("open(__file__.replace('hfsget','hfscat'))","open(__file__.replace('tilefile','hfscat'))").replace("open(__file__.replace('hfsget'","open(__file__.replace('tilefile'"),'x','exec'))
