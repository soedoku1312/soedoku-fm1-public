/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host test of the Felucca update loader (firmware/loader/ldr_core.c): a fake
 * host serves a package over the SysEx protocol, the "device" flash starts as
 * another package's flash.bin (as if that firmware were installed).
 *   ldr_test OLD.fwsc NEW.fwsc */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FELUCCA_ID "ota-FM-1_900"
#define FELUCCA_OTA_DRYRUN 0

static uint8_t nor[0x100000], *logical;
static size_t logical_len;
static uint8_t rx[1024];
static int missing_ack, negative_ack, change_second;
static uint32_t change_addr, seen_change;
static uint32_t rx_len, rx_full, now_ms, requests, erases, bad_range, record_cleared, f0_asked;

static uint32_t pack7(const uint8_t *in, uint32_t n, uint8_t *out)
{
    uint32_t acc = 0, nb = 0, o = 0;
    while (n--) {
        acc |= (uint32_t)*in++ << nb;
        nb += 8;
        while (nb >= 7) { out[o++] = acc & 0x7F; acc >>= 7; nb -= 7; }
    }
    if (nb) out[o++] = acc & 0x7F;
    return o;
}
static uint32_t unpack7h(const uint8_t *in, uint32_t n, uint8_t *out)
{
    uint32_t acc = 0, nb = 0, o = 0;
    while (n--) {
        acc |= (uint32_t)*in++ << nb;
        nb += 7;
        if (nb >= 8) { out[o++] = (uint8_t)acc; acc >>= 8; nb -= 8; }
    }
    return o;
}

static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    uint8_t u[64], m[600];
    uint32_t addr, len, i, s = 0;
    unpack7h(p + 1, n - 2, u);
    if (u[2] == 0x11) return 0;
    addr = u[7] | u[8] << 8 | u[9] << 16 | (uint32_t)u[10] << 24;
    len = u[11] | u[12] << 8 | u[13] << 16;
    requests++;
    if (addr == 0xF0000000u && missing_ack) return 0;
    memcpy(m, "\x00\x59\x30", 3);
    m[3] = (uint8_t)(len + 8); m[4] = (uint8_t)((len + 8) >> 8); m[5] = 0; m[6] = 0;
    memcpy(m + 7, &addr, 4);
    m[11] = (uint8_t)len; m[12] = (uint8_t)(len >> 8); m[13] = 0;
    if (addr >= 0xE0000000u) {
        f0_asked += addr == 0xF0000000u;
        memset(m + 14, 0, len);
        memcpy(m + 14, (addr == 0xF0000000u && negative_ack) ? "failure" : "success", 8);
    } else {
        if (addr + len > logical_len) { printf("read past the package %#x\n", addr); exit(1); }
        memcpy(m + 14, logical + addr, len);
        if (change_second && addr == change_addr && ++seen_change == 2) m[14] ^= 1;
    }
    for (i = 6; i < 14 + len; i++) s += m[i];
    m[14 + len] = (uint8_t)~s;
    rx_len = pack7(m, 15 + len, rx);
    rx_full = 1;
    return 0;
}
static int ota_frame_get(const uint8_t **p, uint32_t *n) { if (!rx_full) return 0; *p = rx; *n = rx_len; return 1; }
static void ota_frame_done(void) { rx_full = 0; }
static uint32_t ota_now_ms(void) { return now_ms; }
static void ota_idle(void) { now_ms++; }
static int ota_erase(uint32_t off) { (void)off; return -1; }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -1; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { memcpy(p, nor + off, n); return 0; }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; }
#include "../firmware/src/ota.c"

static int fail_cleanup_read, fail_cleanup_erase, fake_cleanup_erase;
static int ldr_fread(uint32_t off, void *p, uint32_t n) {
    if (off == OTA_RES && fail_cleanup_read) return -1;
    memcpy(p, nor + off, n); return 0;
}
static int ldr_erase(uint32_t off)
{
    if (off < 0x4000u || (off >= 0x93000u && off != 0xE4000u) || (off & 0xFFFu)) bad_range++;
    if (off < 0x4000u) { printf("ERASE IN THE HEAD %#x\n", off); exit(1); }
    erases++;
    if (off == 0xE4000u && fail_cleanup_erase) return -1;
    if (off == 0xE4000u && fake_cleanup_erase) return 0;
    memset(nor + off, 0xFF, 0x1000);
    return 0;
}
static int ldr_prog(uint32_t off, const void *p, uint32_t n)
{
    const uint8_t *s = p;
    uint32_t i;
    if (off < 0x4000u || off + n > 0x93000u || ((off & 0xFFu) + n) > 256u) bad_range++;
    for (i = 0; i < n; i++) nor[off + i] &= s[i];
    return 0;
}
static void ldr_record_clear(void) { record_cleared++; }
static void ldr_progress(uint32_t done, uint32_t total) { (void)done; (void)total; }
#include "../firmware/loader/ldr_core.c"

static uint8_t *load_logical(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    uint8_t *raw = malloc(0x200000), *lg;
    size_t n, i;
    if (!f) { perror(path); exit(2); }
    n = fread(raw, 1, 0x200000, f);
    fclose(f);
    lg = malloc(n);
    for (i = 0; i < 20; i++) memcpy(lg + i * 47, raw + i * 48, 47);
    memcpy(lg + 20 * 47, raw + 20 * 48, n - 20 * 48);
    *len = n - 20;
    free(raw);
    return lg;
}

static uint32_t flash_off(const uint8_t *lg)        /* flash.bin offset in the logical image */
{
    uint8_t h[0x400];
    uint32_t i, n;
    memcpy(h, lg, sizeof h);
    ota_jl_enc(h, 0x40);
    n = ota_rd16(h + 8);
    for (i = 0; i < n; i++) {
        uint8_t *e = h + 0x40 + i * 0x50u;
        ota_jl_enc(e, 0x50);
        if (ota_rd16(e) == 0) return ota_rd32(e + 8);
    }
    return 0;
}

static int check(const char *what, int ok) { printf("%-56s %s\n", what, ok ? "ok" : "FAIL"); return ok ? 0 : 1; }

int main(int argc, char **argv)
{
    size_t olen;
    uint8_t *old, head[0x4000]; static uint8_t song[0x45000];
    uint32_t ofo, nfo;
    int bad = 0, rc;
    if (argc < 3) { printf("usage: ldr_test OLD.fwsc NEW.fwsc\n"); return 2; }
    old = load_logical(argv[1], &olen);
    logical = load_logical(argv[2], &logical_len);
    ofo = flash_off(old);
    nfo = flash_off(logical);
    /* device: OLD installed, plus a valid update record at 0xE4F00 */
    memset(nor, 0xFF, sizeof nor);
    memcpy(nor, old + ofo, 0x93000);
    memcpy(head, nor, sizeof head);
    FILE *sf=fopen("build/soedoku-tests/swarm-flash.bin","rb");
    if (!sf || fread(song,1,sizeof song,sf)!=sizeof song) return 2;
    fclose(sf); memcpy(nor+0x97000,song,sizeof song);

    {
        uint8_t r[112] = {0};
        r[2] = 0x0D; r[3] = 0x5A; r[4] = 0x01; r[5] = 0x5A; r[6] = 0x41; r[7] = 0x54;
        ota_wr32(r + 72, OTA_AREA);
        ota_wr16(r, ota_crc16(r + 2, 78, 0));
        memcpy(nor + 0xE4F00, r, sizeof r);
    }
    rc = ldr_session();
    printf("  rc %d, %u requests, %u sector erases\n", rc, requests, erases);
    bad += check("install completes", rc == 0);
    bad += check("populated clip log byte-identical", !memcmp(nor+0x97000,song,sizeof song));
    bad += check("app area == the new package's flash.bin", !memcmp(nor + 0x4000, logical + nfo + 0x4000, 0x93000 - 0x4000));
    bad += check("flash head [0, 0x4000) untouched", !memcmp(nor, head, sizeof head));
    bad += check("finish asked (0xF0000000)", f0_asked >= 1);
    bad += check("update record cleared (RAM + flash)", record_cleared && nor[0xE4F06] == 0xFF);
    bad += check("no write outside the allowed windows", bad_range == 0);
    /* same package again: nothing to erase */
    erases = 0; requests = 0;
    rc = ldr_session();
    bad += check("re-run with the same package erases nothing", rc == 0 && erases == 0);
    /* a package for another chip key is refused before any erase */
    {
        uint8_t save = logical[nfo + 0x4000 + 5];
        logical[nfo + 0x4000 + 5] ^= 0x5A;           /* app area head no longer decrypts */
        memcpy(nor, old + ofo, 0x93000);
        erases = 0;
        rc = ldr_session();
        bad += check("foreign key / damaged app head refused, nothing erased", rc == -6 && erases == 0);
        logical[nfo + 0x4000 + 5] = save;
    }
    /* A fully valid synthetic record at every non-app sector boundary:
     * only our exact staging record may be erased. */
    {
        uint8_t r[80]={0};
        static uint8_t snapshot[0x6D000];
        ota_wr16(r+2,0x5A0D); ota_wr16(r+4,0x5A01); ota_wr16(r+6,0x5441);
        ota_wr32(r+72,OTA_AREA); ota_wr16(r,ota_crc16(r+2,78,0));
        for (uint32_t s=0x93000; s<0x100000; s+=0x1000)
            memcpy(nor+s+0xF00,r,sizeof r);
        memcpy(snapshot,nor+0x93000,sizeof snapshot);
        memset(snapshot+0xE4000-0x93000,0xFF,0x1000);
        rc=ldr_session();
        bad += check("only exact OTA record sector erased; all other data identical",
                     rc==0 && !memcmp(nor+0x93000,snapshot,sizeof snapshot) && bad_range==0);
    }
    /* Fail closed if read, erase, or post-erase verification fails. */
    {
        uint8_t r[80]={0};
        uint32_t cleared=record_cleared;
        ota_wr16(r+2,0x5A0D); ota_wr16(r+4,0x5A01); ota_wr16(r+6,0x5441);
        ota_wr32(r+72,OTA_AREA); ota_wr16(r,ota_crc16(r+2,78,0));
        memcpy(nor+OTA_RES,r,sizeof r);
        fail_cleanup_read=1; rc=ldr_session(); fail_cleanup_read=0;
        bad += check("cleanup read failure returned, record retained",rc==-12 && record_cleared==cleared && !memcmp(nor+OTA_RES,r,sizeof r));
        fail_cleanup_erase=1; rc=ldr_session(); fail_cleanup_erase=0;
        bad += check("cleanup erase failure returned, record retained",rc==-13 && record_cleared==cleared && !memcmp(nor+OTA_RES,r,sizeof r));
        fake_cleanup_erase=1; rc=ldr_session(); fake_cleanup_erase=0;
        bad += check("cleanup verify failure returned, record retained",rc==-14 && record_cleared==cleared && !memcmp(nor+OTA_RES,r,sizeof r));
        rc=ldr_session();
        bad += check("cleanup retry succeeds",rc==0 && record_cleared==cleared+1 && nor[OTA_RES]==0xFF);
    }
    /* Transport checksum is regenerated by the mock. Payload corruption must
     * be detected by the package checksum before ANY erase. */
    {
        static uint8_t snap[sizeof nor];
        uint8_t r[80]={0};
        ota_wr16(r+2,0x5A0D); ota_wr16(r+4,0x5A01); ota_wr16(r+6,0x5441);
        ota_wr32(r+72,OTA_AREA); ota_wr16(r,ota_crc16(r+2,78,0));
        memcpy(nor,old+ofo,0x93000); memcpy(nor+OTA_RES,r,sizeof r);
        memcpy(snap,nor,sizeof nor);
        uint32_t cleared=record_cleared;
        logical[nfo+0x5000]^=1; erases=0; rc=ldr_session(); logical[nfo+0x5000]^=1;
        bad += check("corrupt payload refused before any erase or cleanup",rc==-16 && erases==0 && record_cleared==cleared && !memcmp(nor,snap,sizeof nor));
        /* First app sector changes only on the second pass (ignore key-only read). */
        change_addr=nfo+0x4200; change_second=1; seen_change=0; erases=0;
        rc=ldr_session(); change_second=0;
        bad += check("changed second-pass data refused before first erase",rc==-17 && erases==0 && record_cleared==cleared && !memcmp(nor,snap,sizeof nor));
        /* Later sector corruption can leave a partial app; preserve recovery record. */
        change_addr=nfo+0x5200; change_second=1; seen_change=0;
        rc=ldr_session(); change_second=0;
        bad += check("later changed sector refused and recovery record retained",rc==-17 && record_cleared==cleared && !memcmp(nor+OTA_RES,r,sizeof r) && !memcmp(nor+0x5000,snap+0x5000,0x1000));
        missing_ack=1; rc=ldr_session(); missing_ack=0;
        bad += check("missing finish ACK refused, recovery record retained",rc==-18 && record_cleared==cleared && !memcmp(nor+OTA_RES,r,sizeof r));
        negative_ack=1; rc=ldr_session(); negative_ack=0;
        bad += check("negative finish ACK refused, recovery record retained",rc==-18 && record_cleared==cleared && !memcmp(nor+OTA_RES,r,sizeof r));
        rc=ldr_session();
        bad += check("retry with valid ACK completes, app verified",rc==0 && record_cleared==cleared+1 && nor[OTA_RES]==0xFF && !memcmp(nor+0x4000,logical+nfo+0x4000,0x8F000));
        bad += check("bootloader and stored clips remain identical",!memcmp(nor,head,sizeof head) && !memcmp(nor+0x97000,snap+0x97000,sizeof song) && bad_range==0);
    }
    printf("%s\n", bad ? "LOADER TEST FAILED" : "loader test passed");
    return bad != 0;
}
