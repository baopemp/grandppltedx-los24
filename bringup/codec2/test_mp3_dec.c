#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>

int main(int argc, char **argv) {
    if (argc < 2) { printf("usage: %s <file>\n", argv[0]); return 1; }
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }
    off_t sz = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);
    AMediaExtractor *ex = AMediaExtractor_new();
    media_status_t st = AMediaExtractor_setDataSourceFd(ex, fd, 0, sz);
    if (st != AMEDIA_OK) { printf("setDataSourceFd err=%d\n", st); return 2; }
    size_t n = AMediaExtractor_getTrackCount(ex);
    printf("file=%s size=%ld tracks=%zu\n", argv[1], (long)sz, n);
    AMediaFormat *fmt = NULL;
    const char *mime = NULL;
    for (size_t i = 0; i < n; i++) {
        AMediaFormat *f = AMediaExtractor_getTrackFormat(ex, i);
        if (AMediaFormat_getString(f, AMEDIAFORMAT_KEY_MIME, &mime) && strncmp(mime, "audio/", 6) == 0) {
            AMediaExtractor_selectTrack(ex, i);
            fmt = f;
            break;
        }
        AMediaFormat_delete(f);
    }
    if (!fmt) { printf("no audio track\n"); return 3; }
    printf("mime=%s fmt=%s\n", mime, AMediaFormat_toString(fmt));
    AMediaCodec *mc = AMediaCodec_createDecoderByType(mime);
    if (!mc) { printf("createDecoderByType failed\n"); return 4; }
    st = AMediaCodec_configure(mc, fmt, NULL, NULL, 0);
    printf("configure=%d\n", st);
    st = AMediaCodec_start(mc);
    printf("start=%d\n", st);
    int in_frames = 0, out_frames = 0, saw_eos = 0, errs = 0;
    size_t out_bytes = 0;
    for (int iter = 0; iter < 20000 && !saw_eos; iter++) {
        ssize_t idx = AMediaCodec_dequeueInputBuffer(mc, 10000);
        if (idx >= 0) {
            size_t bsz = 0;
            uint8_t *buf = AMediaCodec_getInputBuffer(mc, idx, &bsz);
            ssize_t r = AMediaExtractor_readSampleData(ex, buf, bsz);
            if (r < 0) {
                AMediaCodec_queueInputBuffer(mc, idx, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
            } else {
                int64_t pts = AMediaExtractor_getSampleTime(ex);
                if (in_frames < 3) {
                    printf("in[%d] len=%zd pts=%lld hdr=%02x %02x %02x %02x\n",
                           in_frames, r, (long long)pts, buf[0], buf[1], buf[2], buf[3]);
                }
                media_status_t qst = AMediaCodec_queueInputBuffer(mc, idx, 0, r, pts, 0);
                if (qst != AMEDIA_OK) { printf("queue err=%d at frame %d\n", qst, in_frames); errs++; break; }
                AMediaExtractor_advance(ex);
                in_frames++;
            }
        }
        AMediaCodecBufferInfo info;
        ssize_t oidx = AMediaCodec_dequeueOutputBuffer(mc, &info, 10000);
        if (oidx >= 0) {
            out_frames++;
            out_bytes += info.size;
            if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) saw_eos = 1;
            AMediaCodec_releaseOutputBuffer(mc, oidx, false);
        } else if (oidx == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
            AMediaFormat *of = AMediaCodec_getOutputFormat(mc);
            printf("out_fmt=%s\n", AMediaFormat_toString(of));
            AMediaFormat_delete(of);
        } else if (oidx < -100) {
            printf("dequeueOutput err=%zd at in=%d out=%d\n", oidx, in_frames, out_frames);
            errs++;
            break;
        }
    }
    printf("DONE in_frames=%d out_frames=%d out_bytes=%zu eos=%d errs=%d\n", in_frames, out_frames, out_bytes, saw_eos, errs);
    AMediaCodec_stop(mc);
    AMediaCodec_delete(mc);
    AMediaFormat_delete(fmt);
    AMediaExtractor_delete(ex);
    close(fd);
    return 0;
}
