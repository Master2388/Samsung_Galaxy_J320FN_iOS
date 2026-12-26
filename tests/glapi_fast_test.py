#!/usr/bin/env python3
"""Host test of the "current context" shortcut in gpu/ios-gl/mesa-lima-ios.patch (Run 253).
The thread register holds the CPU's number in bits 0-1, so a thread that moves to the other CPU must still count as the same thread.
Two threads and two CPUs, random order: the shortcut must always say the same as the thread's own variable.  The old comparison must fail."""
import re, subprocess, tempfile, os
here = os.path.dirname(os.path.abspath(__file__))
new = [l[1:] for l in open(here + '/../gpu/ios-gl/mesa-lima-ios.patch') if l.startswith('+') and not l.startswith('+++')]
t = ''.join(new)
def cut(a, b): i = t.index(a); return t[i:t.index(b, i) + len(b)]
reader = cut('static inline void *_mesa_glapi_inline_ctx', '\n}\n')
state = cut('void *_mesa_glapi_fast_ctx = NULL;', '#endif').replace('#endif', '')
setter = cut('if (!__atomic_load_n(&_mesa_glapi_multi_tid', '#endif').replace('#endif', '')
assert 'fast_ctx, ptr' in setter
asm = re.compile(r'__asm__ volatile\("mrc[^;]*;')
def run(setter):
    c = """#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static uintptr_t reg; static void *tls[2]; static int me;
#define _mesa_glapi_tls_Context tls[me]
%s
%s
static void set(void *ptr) { _mesa_glapi_tls_Context = ptr;
%s
}
int main(void) { static char ctx[4]; int threads, seed; long n, bad = 0, fast = 0;
  for (threads = 1; threads <= 2; threads++) for (seed = 0; seed < 200; seed++) { srand(seed);
    _mesa_glapi_fast_ctx = 0; _mesa_glapi_fast_tid = 0; _mesa_glapi_multi_tid = 0; tls[0] = tls[1] = 0;
    for (n = 0; n < 500; n++) { me = rand() %% threads; reg = 0x1000u * (me + 1) | (rand() & 1);
      if (rand() %% 3 == 0) set(rand() %% 3 ? &ctx[rand() %% 4] : 0);
      reg ^= rand() & 1;
      fast += _mesa_glapi_fast_tid == reg; bad += _mesa_glapi_inline_ctx() != tls[me]; } }
  printf("%%ld %%ld\\n", bad, fast); return 0; }
""" % (asm.sub('t = reg;', state).replace('__asm__ volatile("yield" ::: "memory")', '(void)0'), asm.sub('t = reg;', reader), setter)
    with tempfile.TemporaryDirectory() as d:
        open(d + '/t.c', 'w').write(c)
        subprocess.run(['cc', '-O1', '-w', '-fsanitize=address,undefined', d + '/t.c', '-o', d + '/t'], check=True)
        return [int(x) for x in subprocess.run([d + '/t'], check=True, capture_output=True, text=True).stdout.split()]
old = setter.replace('!((_mesa_glapi_fast_tid ^ tid) & ~3u)', '_mesa_glapi_fast_tid == tid')
assert old != setter
b, f = run(setter); ob, of = run(old)
print('new: wrong %d, shortcut used %d; old: wrong %d, used %d' % (b, f, ob, of))
assert b == 0 and f > 0 and ob > 0
print('glapi_fast ok')
