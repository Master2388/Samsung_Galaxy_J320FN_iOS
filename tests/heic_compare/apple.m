// apple.m : Apple's own decoder on the Mac, for comparison.  in.heic out.yuv ... : raw planes, no change of colours
#import <Foundation/Foundation.h>
#import <VideoToolbox/VideoToolbox.h>
static CVPixelBufferRef got;
static void cb(void *a, void *b, OSStatus s, VTDecodeInfoFlags f, CVImageBufferRef i, CMTime t, CMTime d) { if (s) printf("status %d\n", (int)s); if (i) got = (CVPixelBufferRef)CFRetain(i); }
static unsigned be(const uint8_t *p, int n) { unsigned v = 0; while (n--) v = v << 8 | *p++; return v; }
int main(int c, char **v)
{
    for (int k = 1; k + 1 < c; k += 2) @autoreleasepool {
        NSData *D = [NSData dataWithContentsOfFile:@(v[k])];
        const uint8_t *b = D.bytes;
        NSUInteger n = D.length;
        NSRange h = [D rangeOfData:[@"hvcC" dataUsingEncoding:4] options:0 range:NSMakeRange(0, n)], m = [D rangeOfData:[@"mdat" dataUsingEncoding:4] options:0 range:NSMakeRange(0, n)];
        const uint8_t *p = b + h.location + 4 + 23, *ps[8];
        int na = p[-1], np = 0;
        size_t sz[8];
        for (int i = 0; i < na; i++) {
            int cnt = be(p + 1, 2);
            p += 3;
            while (cnt--) { int l = be(p, 2); p += 2; if (np < 8) { ps[np] = p; sz[np++] = l; } p += l; }
        }
        CMFormatDescriptionRef fd = 0;
        OSStatus e = CMVideoFormatDescriptionCreateFromHEVCParameterSets(0, np, ps, sz, 4, 0, &fd);
        if (e) { printf("fd %d\n", (int)e); return 1; }
        NSDictionary *x = (__bridge NSDictionary *)CMFormatDescriptionGetExtensions(fd);
        int full = [x[@"FullRangeVideo"] intValue];
        if (k == 1) printf("full range %d matrix %s\n", full, [[x[@"CVImageBufferYCbCrMatrix"] description] UTF8String]);
        VTDecompressionOutputCallbackRecord r = { cb, 0 };
        VTDecompressionSessionRef s = 0;
        e = VTDecompressionSessionCreate(0, fd, 0, (__bridge CFDictionaryRef)@{ (id)kCVPixelBufferPixelFormatTypeKey : @(full ? '420f' : '420v') }, &r, &s);
        if (e) { printf("session %d\n", (int)e); return 1; }
        NSUInteger at = m.location + 4, l = n - at;
        CMBlockBufferRef bb = 0;
        CMBlockBufferCreateWithMemoryBlock(0, (void *)(b + at), l, kCFAllocatorNull, 0, 0, l, 0, &bb);
        CMSampleBufferRef sb = 0;
        size_t ss = l;
        CMSampleBufferCreateReady(0, bb, fd, 1, 0, 0, 1, &ss, &sb);
        got = 0;
        e = VTDecompressionSessionDecodeFrame(s, sb, 0, 0, 0);
        VTDecompressionSessionWaitForAsynchronousFrames(s);
        if (!got) { printf("no picture %d %s\n", (int)e, v[k]); return 1; }
        CVPixelBufferLockBaseAddress(got, 1);
        FILE *o = fopen(v[k + 1], "wb");
        int w = (int)CVPixelBufferGetWidth(got), H = (int)CVPixelBufferGetHeight(got);
        for (int pl = 0; pl < 2; pl++)
            for (int y = 0; y < (pl ? H / 2 : H); y++)
                fwrite((char *)CVPixelBufferGetBaseAddressOfPlane(got, pl) + y * CVPixelBufferGetBytesPerRowOfPlane(got, pl), 1, w, o);
        fclose(o);
        CVPixelBufferUnlockBaseAddress(got, 1);
        CFRelease(got); VTDecompressionSessionInvalidate(s); CFRelease(s); CFRelease(sb); CFRelease(bb); CFRelease(fd);
    }
    return 0;
}
