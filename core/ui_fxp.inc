    // Effect presets: the bar on every effect, its menu, saving, renaming, deleting. Part of struct Ui.
    enum { NFU = 400, FXT = 8000, NFI = 40 }; static char fstore[NFU][FXT]; bool fon[NFU] {}; struct FxI { u32 h = 0, seen = 0; int id = -1, ty = 0; bool mod = false, fresh = true; }; FxI fi[NFI]; Patch fq; Str<40> fname; Str<16> fkind; int fpK = 0, fpI = 0, fren = -1;
    static int fxSlot (int k, int inst) { return k <= FK_DELAY ? k * 4 + inst : k == FK_LAYER ? 12 + inst : k == FK_MOD ? 24 + inst : 13 + k; }   // reverb 16, eq 17, sat 18, rack 19, master 20
    void fxForget() { for (auto& x : fi) x = FxI(); }
    void fxKind (int k, int inst, Str<16>& o) const { o.clr().a (FXKN[k]); if (k == FK_MOD) { Span s[2]; fxSpan (k, inst, s); const int ty = rnd (P.p[s[0].dst]); if (ty) o.a (modSpec (ty).type); } }
    void fxHeadOf (int id, Str<40>& n, Str<16>& kd) const { if (id < NFXF) fxHead (id, n, kd); else nameCat (fstore[id - NFXF], n, kd); }
    bool fxIs (int id, const Str<16>& kd) const { if (id >= NFXF && ! fon[id - NFXF]) return false; Str<40> n; Str<16> c; fxHeadOf (id, n, c); return seq (c.s, kd.s); }
    bool fxRead (int id) { if (id < NFXF) { static Str<700> t; fxFull (id, t); return parse (t.s, fq); } return parse (fstore[id - NFXF], fq); }
    int fxFind (const char* n, const Str<16>& kd) const { for (int i = 0; i < NFU; ++i) if (fon[i] && fxIs (NFXF + i, kd)) { Str<40> a; Str<16> c; fxHeadOf (NFXF + i, a, c); if (seq (a.s, n)) return i; } return -1; }
    u32 fxHash (int k, int inst) const { Span s[2]; const int m = fxSpan (k, inst, s); u32 h = 2166136261u; for (int j = 0; j < m; ++j) for (int i = 0; i < s[j].n; ++i) { union { float f; u32 u; } q; q.f = P.p[s[j].dst + i]; h = (h ^ q.u) * 16777619u; h ^= h >> 15; } return h; }
    // which preset are these settings? Only asked when the settings changed and stand still
    int fxMatch (int k, int inst) { Str<16> kd; fxKind (k, inst, kd); Span s[2]; const int m = fxSpan (k, inst, s); for (int id = 0; id < NFXF + NFU; ++id) { if (! fxIs (id, kd) || ! fxRead (id)) continue; bool ok = true; for (int j = 0; ok && j < m; ++j) for (int i = 0; ok && i < s[j].n; ++i) { const PDef& d = def (s[j].dst + i); ok = fab (P.p[s[j].dst + i] - fq.p[s[j].src + i]) <= 4e-4f * (d.hi - d.lo); } if (ok) return id; } return -1; }
    // sends controls to the sound without stopping notes: effect types first, then the rest
    void put (int p, const float* q, int n) { for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < n; ++i) { if (isModType (p + i) != (pass == 0) || P.p[p + i] == q[i]) continue; host->gesture (p + i, true); P.p[p + i] = q[i]; host->param (p + i, q[i]); host->gesture (p + i, false); } dirty = true; }
    void fxLoad (int k, int inst, int id) { if (! fxRead (id)) return; Span s[2]; const int m = fxSpan (k, inst, s); for (int j = 0; j < m; ++j) put (s[j].dst, fq.p + s[j].src, s[j].n); FxI& x = fi[fxSlot (k, inst)]; x.id = id; x.ty = rnd (P.p[s[0].dst]); x.mod = false; x.fresh = false; x.h = x.seen = fxHash (k, inst); push(); }
    void fxStep (int k, int inst, int d) { Str<16> kd; fxKind (k, inst, kd); const FxI& x = fi[fxSlot (k, inst)]; const int n = NFXF + NFU; int i = x.id < 0 ? (d > 0 ? n - 1 : 0) : x.id; for (int c = 0; c < n; ++c) { i = (i + d + n) % n; if (fxIs (i, kd)) { fxLoad (k, inst, i); return; } } }
    void fxBar (int k, int inst, float x, float y, float ww, float h, u32 c)
    {
        const Theme& q = th_(); FxI& e = fi[fxSlot (k, inst)]; if ((! dragging || drag.k == H_KEY || drag.k == H_WHL || drag.k == H_PAD) && ! dlg && ! menu) { const u32 hh = fxHash (k, inst); if (hh != e.seen) e.seen = hh; else if (hh != e.h || e.fresh) { Span s[2]; fxSpan (k, inst, s); const int ty = k == FK_MOD ? rnd (P.p[s[0].dst]) : 0; e.h = hh; const int id = fxMatch (k, inst); if (id >= 0) { e.id = id; e.mod = false; } else if (e.fresh || (k == FK_MOD && ty != e.ty)) e.id = -1; else e.mod = true; e.ty = ty; e.fresh = false; } }
        if (e.id >= NFXF && ! fon[e.id - NFXF]) e.id = -1; const float bw = ww - 46; const bool o = ovr (x, y, bw, h); Str<48> t; Str<16> kd; if (e.id >= 0) { Str<40> n; fxHeadOf (e.id, n, kd); t.a (n.s); if (e.mod) t.a (" *"); } else t.a ("Presets"); fill (x, y, bw, h, 4, o ? q.pan2 : q.disp); strk (x + .5f, y + .5f, bw - 1, h - 1, 4, o ? c : q.line); clip (x + 14, y, bw - 38, h); text (t.s, x + 16, y, bw - 42, h, 13, e.id >= 0 ? q.txt : q.dim, 0, false, false); unclip();
        text ("\xE2\x80\xB9", x, y - 1, 14, h, 14, q.dim); text ("\xE2\x80\xBA", x + bw - 14, y - 1, 14, h, 14, q.dim); const float ax = x + bw - 20, ay = y + h / 2; poly (3, c, 1, true); f (ax - 4); f (ay - 2); f (ax + 4); f (ay - 2); f (ax); f (ay + 3); hit (H_FXP, x, y, bw, h, k, inst, 0, "Presets for this effect. Click for the list, the arrows step through it.");
        const float sx = x + ww - 43; const bool s = ovr (sx, y, 43, h); fill (sx, y, 43, h, 4, s ? q.pan2 : q.disp); strk (sx + .5f, y + .5f, 42, h - 1, 4, s ? c : q.line); text ("SAVE", sx, y, 43, h, 11.5f, s ? c : q.dim); hit (H_FXS, sx, y, 43, h, k, inst, 0, "Keeps these settings as your own preset.");
    }
    void openFx (int k, int inst, float x, float y)
    {
        menu = M_FX; fpK = k; fpI = inst; ni = 0; menX = x; menY = y; Str<16> kd; fxKind (k, inst, kd); const FxI& e = fi[fxSlot (k, inst)]; Str<40> n; Str<16> c; bool any = false; addI ("Presets", -1, false, true); for (int i = 0; i < NFXF; ++i) if (fxIs (i, kd)) { fxHeadOf (i, n, c); addI (n.s, i, i == e.id && ! e.mod); }
        for (int i = 0; i < NFU && ni < 140; ++i) if (fxIs (NFXF + i, kd)) { if (! any) { addI ("Yours", -1, false, true); any = true; } fxHeadOf (NFXF + i, n, c); addI (n.s, NFXF + i, NFXF + i == e.id && ! e.mod); }
        addI ("Edit", -1, false, true); addI ("Save as new...", 9000, false); if (e.id >= NFXF) { if (e.mod) addI ("Save over this one", 9001, false); addI ("Rename...", 9002, false); addI ("Delete", 9003, false); }
    }
    void fxPick (int id)
    {
        if (id < 0) return; FxI& e = fi[fxSlot (fpK, fpI)]; if (id < 9000) { fxLoad (fpK, fpI, id); return; } Str<16> c; if (id == 9000) { fxAsk (fpK, fpI); return; } if (e.id < NFXF) return; const int u = e.id - NFXF; fxHeadOf (e.id, fname, c);
        if (id == 9001) { fren = -1; fxKind (fpK, fpI, fkind); fxKeep(); } else if (id == 9002) { fren = u; fkind = c; dlg = 7; focus = 4; } else { fon[u] = false; fstore[u][0] = 0; host->saveFx (u); e.id = -1; e.fresh = true; say ("Preset deleted. The settings are still loaded, SAVE brings it back"); }
    }
    void fxAsk (int k, int inst) { fpK = k; fpI = inst; fren = -1; fxKind (k, inst, fkind); const FxI& e = fi[fxSlot (k, inst)]; fname.clr(); Str<16> c; if (e.id >= NFXF) fxHeadOf (e.id, fname, c); dlg = 7; focus = 4; }
    void fxKeep()
    {
        if (! fname.n) { say ("Give it a name first"); return; } if (fren >= 0) { const int o = fxFind (fname.s, fkind); if (o >= 0 && o != fren) { say ("You already have a preset with this name"); return; } if (! parse (fstore[fren], fq)) return; }
        else { Span s[2]; const int m = fxSpan (fpK, fpI, s); fq.init(); for (int j = 0; j < m; ++j) memcpy (fq.p + s[j].src, P.p + s[j].dst, sizeof (float) * (usize) s[j].n); }
        fq.name.clr().a (fname.s); fq.cat.clr().a (fkind.s); write (fq, buf); if (buf.n >= FXT - 1) { say ("This preset is too big to save"); return; } int i = fren >= 0 ? fren : fxFind (fname.s, fkind); if (i < 0) for (int k = 0; k < NFU; ++k) if (! fon[k]) { i = k; break; } if (i < 0) { say ("Your preset list is full"); return; }
        memcpy (fstore[i], buf.s, (usize) buf.n + 1); fon[i] = true; host->saveFx (i); if (fren < 0) { FxI& e = fi[fxSlot (fpK, fpI)]; e.id = NFXF + i; e.mod = false; e.h = e.seen = fxHash (fpK, fpI); } fren = -1; dlg = 0; focus = 0; say ("Preset saved");
    }
    void fxDlg (float x, float y, float ww)
    {
        const Theme& q = th_(); Str<40> k; if (fkind.n > 3 && fkind.s[2] == ':') { for (int i = 1; i <= mods().n; ++i) if (seq (modSpec (i).type, fkind.s + 3)) k.a (modSpec (i).name); } else for (int i = 0; i < FK_MOD; ++i) if (seq (FXKN[i], fkind.s)) k.a (FXKT[i]);
        text (fren >= 0 ? "RENAME PRESET" : "SAVE PRESET", x + 20, y + 12, 400, 26, 22, q.title, 0, false, true); text ("For", x + 20, y + 58, 60, 20, 15, q.dim, 0); text (k.s, x + 90, y + 58, 400, 20, 15, q.acc, 0); text ("Name", x + 20, y + 98, 60, 20, 15, q.dim, 0); field (4, fname, x + 90, y + 93, 400, 30, "name"); const bool ex_ = fren < 0 && fxFind (fname.s, fkind) >= 0; btn (B_FXSAVE, x + 90, y + 146, 220, 36, fren >= 0 ? "RENAME" : ex_ ? "SAVE OVER YOURS" : "SAVE AS NEW", true, 0xff02EBBA, nullptr, 16); if (ex_) text ("You already have a preset with this name.", x + 324, y + 146, ww - 340, 36, 14, 0xffFFA600, 0);
    }
