package io.github.tomba2.port;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/** One saved game of Tomba! 2 (USA, Spain) on a memory card image: tools/tomba2_save.py in Java (the format is described there). */
final class SaveGame {
    static final int CARD = 0x20000, BLOCK = 0x2000, STATE = 0x380, SIZE = 0x600, MAX_AP = 9999999, MAX_VITALITY = 16;
    private static final int AP = 0x04, FRAMES = 0x08, VITALITY = 0x0D, OTHERS = 0x31, WORN = 0x32, STARTED = 0x38, DONE = 0x3A,
            EVENTS = 0x44, COUNTS = 0x244, ORDER = 0x344, N_EVENTS = 0x8B, N_ITEMS = 0xA8;

    /** the names of the items and events that can be changed, from the disc's MAIN.EXE; null: not one of them */
    static final class Names {
        final int[] kinds = new int[N_ITEMS];
        final String[] items = new String[N_ITEMS], events = new String[N_EVENTS];
        private final byte[] exe;
        private final int base;
        Names(byte[] exe) {
            this.exe = exe;
            base = Disc.i32(exe, 0x18) - 0x800;
            boolean es = Disc.spanish(exe);
            final int ITEM_TABLE = es ? 0x800A3700 : 0x800A2BE8, EVENT_TABLE = es ? 0x800A3EE0 : 0x800A33C8;
            for (int i = 0; i < N_ITEMS; i++) {
                kinds[i] = exe[ITEM_TABLE + 12 * i - base] & 255;
                String s = text(ITEM_TABLE + 12 * i);
                boolean bag = i >= 0x17 && i < 0x1D;                 // the pig bags are also in a list of their own
                if (!s.isEmpty() && s.charAt(0) != '(' && kinds[i] < 3 && !bag) items[i] = s;
            }
            for (int i = 1; i < N_EVENTS; i++) { String s = text(EVENT_TABLE + 12 * i); if (!s.isEmpty()) events[i] = s; }
        }
        private String text(int entry) {
            int o = Disc.i32(exe, entry + 4 - base) - base, e = o;
            if (o < 0x800 || o >= exe.length) return "";
            while (e < exe.length && exe[e] != 0) e++;
            return new String(exe, o, e - o, StandardCharsets.ISO_8859_1).replace('\n', ' ').trim();
        }
    }

    final int block;
    private final byte[] card;
    private final int at;
    boolean changed;
    private SaveGame(byte[] card, int block) { this.card = card; this.block = block; at = block * BLOCK + STATE; }

    private static int check(byte[] c, int at) { int x = 0; for (int i = 0; i < SIZE - 1; i++) x ^= c[at + i]; return x & 255; }
    static List<SaveGame> of(byte[] c) {
        List<SaveGame> l = new ArrayList<>();
        for (int b = 1; b < 16 && c.length == CARD; b++) {
            int s = b * BLOCK + STATE;
            String name = new String(c, 0x80 * b + 10, 14, StandardCharsets.ISO_8859_1);
            if (c[0x80 * b] == 0x51 && (name.equals("BASCUSP94454T2") || name.equals("BESCES-02687T2")) && c[s + SIZE - 2] == 3
                    && (c[s + SIZE - 1] & 255) == check(c, s)) l.add(new SaveGame(c, b));
        }
        return l;
    }

    private int u8(int o) { return card[at + o] & 255; }
    private void put(int o, int v) { card[at + o] = (byte) v; changed = true; }
    private void add16(int o, int d) { int v = Math.max(0, Disc.u16(card, at + o) + d); put(o, v); put(o + 1, v >> 8); }

    int ap() { return Disc.i32(card, at + AP); }
    void ap(int v) { v = Math.max(0, Math.min(MAX_AP, v)); for (int i = 0; i < 4; i++) put(AP + i, v >> 8 * i); }
    int vitality() { return u8(VITALITY); }
    void vitality(int v) { put(VITALITY, Math.max(1, Math.min(MAX_VITALITY, v))); }
    int seconds() { return Disc.i32(card, at + FRAMES) / 30; }
    int item(int i) { return u8(COUNTS + i); }
    /** as f_AddInventoryQuantity and f_CompactInventoryAfterRemoval do it */
    void item(int i, int n, int[] kinds) {
        int old = item(i);
        n = Math.max(0, Math.min(99, n));
        if (n == old) return;
        boolean worn = kinds[i] == 0;
        int count = worn ? WORN : OTHERS, place = u8(ORDER + i);
        if (old == 0 || n == 0) {
            for (int j = 0; j < N_ITEMS; j++) {
                if (j == i || (kinds[j] == 0) != worn || item(j) == 0) continue;
                if (old == 0) put(ORDER + j, u8(ORDER + j) + 1);
                else if (u8(ORDER + j) > place) put(ORDER + j, u8(ORDER + j) - 1);
            }
            put(ORDER + i, 0);
            put(count, u8(count) + (old == 0 ? 1 : -1));
        }
        put(COUNTS + i, n);
    }
    /** 0 not started, 1 started, 2 done */
    int event(int i) { int v = u8(EVENTS + i); return v == 255 ? 2 : v > 0 ? 1 : 0; }
    void event(int i, int state) {
        int old = event(i);
        if (state == old) return;
        put(EVENTS + i, state == 2 ? 255 : state);
        add16(STARTED, (state > 0 ? 1 : 0) - (old > 0 ? 1 : 0));
        add16(DONE, (state == 2 ? 1 : 0) - (old == 2 ? 1 : 0));
    }
    /** the events in the title the console shows, and the check byte */
    void finish() {
        for (int k = 0; k < 2; k++) {
            int v = Math.min(999, Disc.u16(card, at + (k == 0 ? DONE : STARTED))), o = block * BLOCK + (k == 0 ? 0x30 : 0x38);
            for (int i = 2; i >= 0; i--, v /= 10) { card[o + 2 * i] = (byte) 0x82; card[o + 2 * i + 1] = (byte) (0x4F + v % 10); }
        }
        card[at + SIZE - 1] = (byte) check(card, at);
        changed = false;
    }
}
