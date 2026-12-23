    // Icons, live oscillator and LFO pictures, search, and opening KORG multi/poly sounds. Part of struct Ui.
    void ico (int id, float x, float y, float ww, float h, int k, const char* tip, bool on = false, u32 c = 0)
    {
        btn (id, x, y, ww, h, "", on, c, tip); const Theme& q = th_(); const bool o = mxp >= x && mxp < x + ww && myp >= y && myp < y + h && menu == M_NONE; const u32 k_ = o || on ? 0xffffffff : c ? c : q.txt; const float cx = x + ww / 2, cy = y + h / 2;
        if (k < 2) { const float s = k ? 1.f : -1.f; if (k) arc (cx - 1, cy + 1, 6, -2.6f, 1.1f, k_, 2.1f); else arc (cx + 1, cy + 1, 6, -1.1f, 2.6f, k_, 2.1f); const float ax = cx - (k ? 1 : -1) + s * 5.6f, ay = cy - 1.6f; poly (3, k_, 1, true); f (ax + s * 3.6f); f (ay - 4.6f); f (ax + s * 2.6f); f (ay + 3.4f); f (ax - s * 4.4f); f (ay + .4f); }
        else if (k == 2) { circ (cx - 2, cy - 2, 5.6f, k_, 2.1f); line (cx + 2.4f, cy + 2.4f, cx + 7, cy + 7, k_, 2.8f); }
        else { for (int j = 2; j >= 0; --j) { const float d = (float) j * 3.2f, w2 = 12; const u32 g = j ? al (k_, .5f / (float) j + .15f) : k_; poly (5, g, j ? 1.2f : 1.8f, false); f (cx - w2 - 3 + d); f (cy + 5 - d * .4f); f (cx - 3 + d); f (cy - 5 - d * .4f); f (cx - 3 + d); f (cy + 5 - d * .4f); f (cx + w2 - 3 + d); f (cy - 5 - d * .4f); f (cx + w2 - 3 + d); f (cy + 5 - d * .4f); } }
    }
    // ----- the oscillator as it sounds -----
    void oscPic (int o, float x, float y, float ww, float h, u32 c)
    {
        const float* S = P.p + cur * NP; float O[NOSC][ON_]; for (int k = 0; k < NOSC; ++k) { memcpy (O[k], S + P_OSC + k * ON_, sizeof (O[k])); O[k][O_SHAPE] = cl (O[k][O_SHAPE] + T.lfo[cur][4] * S[P_LSHP] * .5f, 0, 1); } const float* M = O[o]; const float md = y + h / 2; clip (x + 1, y + 1, ww - 2, h - 2); auto on = [&] (int k) { return O[k][O_ON] > .5f; };
        const int fs = rnd (M[O_FMS]) - 1, sy = rnd (M[O_HSYN]) - 1; const bool sync = sy >= 0 && sy < NOSC && sy != o && on (sy), fm = fs >= 0 && M[O_FMA] > .001f && (fs > 3 || on (fs)); bool mx_ = false; for (int a = 0; a < NOSC; ++a) mx_ |= S[P_FMX + a * 4 + o] > .001f && on (a); const bool sup = rnd (M[O_TYPE]) == 0 && rnd (M[O_WAVE]) == 10; const int un = rnd (S[P_UNI]); Str<40> t;
        if (sup && ! sync && ! fm && ! mx_)
        {   // seven saws, drifting apart as fast as the detune says
            const float det = M[O_TONE], side = M[O_SHAPE], tt = (float) (now - 1000 * __builtin_floor (now / 1000)); static const float sp[7] = { 0, -.31f, .29f, -.62f, .6f, -1, .97f }; float ph[7]; for (int k = 0; k < 7; ++k) ph[k] = fr (.13f * (float) k + tt * sp[k] * (.02f + det * .5f)); auto saw = [&] (int k, u32 cc, float lw, float am) { const float a0 = ph[k], xe = x + ww * (1 - a0); poly (4, cc, lw, false); f (x); f (md + (1 - 2 * a0) * am * -1); f (xe); f (md - am); f (xe); f (md + am); f (x + ww); f (md + am - 2 * am * a0); };
            for (int k = 6; k > 0; --k) saw (k, al (k & 1 ? 0xffFF7BB1 : 0xff6CC9F5, .25f + .5f * side), 1.3f, 9 + 17 * side); pn = 0; for (int i = 0; i <= 220; ++i) { const float p = (float) i / 220; float s = 2 * fr (p) - 1; for (int k = 1; k < 7; ++k) s += (2 * fr (p + ph[k]) - 1) * side * .8f; pt (x + ww * p, md - s / (1 + 2.2f * side) * 25); } put_ (al (c, .25f), 6, false); put_ (c, 2, false); t.a ("SUPERSAW");
        }
        else if (sync || fm || mx_)
        {   // the four oscillators run together, two cycles of the note
            float inc[NOSC], ph[NOSC], pr[NOSC] {}, ou[NOSC] {}; for (int k = 0; k < NOSC; ++k) { const int ra = rnd (O[k][O_RAT]); inc[k] = (ra ? RATIO[ra] : ex2 (O[k][O_OCT] + O[k][O_SEMI] / 12)) * ex2 (O[k][O_FINE] / 1200); ph[k] = O[k][O_PHASE]; } const float dt = 2.f / 330; pn = 0; for (int i = -165; i <= 330; ++i) { float n[NOSC]; for (int k = 0; k < NOSC; ++k) { n[k] = 0; if (! on (k)) continue; float pm = 0; for (int a = 0; a < NOSC; ++a) { const float g = S[P_FMX + a * 4 + k]; if (g > .001f) pm += g * (a == k ? .25f * (ou[a] + pr[a]) : 1.6f * ou[a]); } n[k] = preview (O[k], fr (ph[k] + pm + 8), utb[cur][k]); } for (int k = 0; k < NOSC; ++k) { const int q = rnd (O[k][O_FMS]) - 1; const float amt = O[k][O_FMA], src = q < 0 ? 0 : q < 4 ? (on (q) ? ou[q] : 0) : q == 4 ? hash01 ((u32) (i + 900) * 31 + (u32) k) * 2 - 1 : ou[k]; const float st = ph[k] + inc[k] * dt * (1 + src * amt * (q == 5 || q == k ? 1.2f : 9.f)); const bool wr = st >= 1; ph[k] = fr (st + 8); if (wr) for (int j = 0; j < NOSC; ++j) if (rnd (O[j][O_HSYN]) - 1 == k && j != k && on (k)) ph[j] = ph[k] * inc[j] / mx (inc[k], 1e-3f); } for (int k = 0; k < NOSC; ++k) { pr[k] = ou[k]; ou[k] = n[k]; } if (i >= 0) pt (x + ww * (float) i / 330, md - cl (n[o], -1.7f, 1.7f) * 20); } put_ (al (c, .22f), 6, false); put_ (c, 1.8f, false); if (sync) t.a ("SYNC"); if (fm || mx_) t.a (sync ? " + FM" : "FM"); if (sup) t.a (", SUPERSAW");
        }
        else { pn = 0; for (int i = 0; i <= 220; ++i) pt (x + ww * (float) i / 220, md - cl (preview (M, fr ((float) i / 220 * .9995f + M[O_PHASE]), utb[cur][o]), -1.7f, 1.7f) * 21); put_ (al (c, .22f), 6, false); put_ (c, 2, false); }
        if (un > 1) { if (t.n) t.a (", "); t.i (un).a (" x UNISON"); } if (t.n) text (t.s, x + 6, y + 2, ww - 12, 12, 10.5f, al (0xffffffff, .75f), 2, false, true); unclip();
    }
    // ----- the LFO, with a dot that runs along the wave -----
    int lk_ = -1, lpar = 0; float lph_ = 0, lpa[2] {}, lfg = 1;
    void lfoPic (float sx, float sy, float sw, float sh, const float* E, u32 c)
    {
        const int sp = rnd (E[L_SHP]), id = cur * NLFO + lfoT; const bool live_ = T.voices > 0; const float ph = T.lph[cur][lfoT]; const float* ra = T.lra[cur][lfoT]; if (id != lk_) { lk_ = id; lpar = 0; lph_ = ph; } if (ph < lph_ - .3f) { lpar ^= 1; } if (ph <= lph_ + .3f || lpar == 0) { if (! lpar) { lpa[0] = ra[0]; lpa[1] = ra[1]; } } lph_ = ph;
        Lfo z; auto val = [&] (float p) { const int cy = (int) p; if (! live_) { z.a = hash01 ((u32) cy * 77 + 3) * 2 - 1; z.b = hash01 ((u32) (cy + 1) * 77 + 3) * 2 - 1; } else if (cy == lpar) { z.a = ra[0]; z.b = ra[1]; } else if (cy == 0) { z.a = lpa[0]; z.b = lpa[1]; } else { z.a = ra[1]; z.b = hash01 ((u32) (int) (ra[1] * 9999) + 3) * 2 - 1; } return Engine::lshape (sp, fr (p + E[L_PHS]), E[L_SKEW], z); };
        const float pos = (float) lpar + ph, raw = val (mn (pos, 1.9999f)); if (live_ && fab (raw) > .08f) lfg += .5f * (cl (T.lfo[cur][lfoT] / raw, 0, 1) - lfg); const bool rise = E[L_FADE] > .001f && ! (live_ && lfg > .97f); const float hz = E[L_SYNC] > .5f ? T.bpm / 60 / DIVB[divIdx (E[L_RATE])] : lfoHz (E[L_RATE]); auto fd = [&] (float p) { return live_ ? lfg : rise ? mn (1, p / mx (.01f, E[L_FADE] * hz)) : 1.f; };
        const float md = sy + sh / 2, H = sh / 2 - 9; auto X = [&] (float p) { return sx + 4 + (sw - 8) * p / 2; }; pn = 0; for (int i = 0; i <= 200; ++i) { const float p = (float) i / 100; pt (X (p), md - val (mn (p, 1.9999f)) * fd (p) * H); } line (sx + 1, md, sx + sw - 1, md, th_().line); put_ (al (c, .2f), 7, false); put_ (c, 2.2f, false);
        if (live_) { const float y = md - raw * lfg * H; circ (X (pos), y, 10, al (c, .35f)); circ (X (pos), y, 5, 0xffffffff); }
    }
    // ----- search -----
    Str<40> srch; int srN = 0, sr1 = 0, locP = -1; double locT = 0;
    static bool all_ (const char* a, const char* b, const char* w) { Str<40> t; while (true) { while (*w == ' ') ++w; if (! *w) return true; t.clr(); while (*w && *w != ' ') t.c (*w++); if (! has (a, t.s) && ! (b && has (b, t.s))) return false; } }
    void nameOf (int p, Str<60>& n, Str<60>& g) const
    {
        n.clr(); g.clr(); if (const auto* s = rspec (p)) { const int k = p < GB ? (p % NP - P_INS) / RN : (p - GB - G_RK) / RN; const int b = p < GB ? p / NP * NP + P_INS + k * RN : GB + G_RK + k * RN; n.a (modSpec (rnd (P.p[b])).name).a (": ").a (s->label); g.a (p < GB ? "Insert " : "Rack slot ").i (k + 1); } else { n.a (def (p).name.s); g.a (N_GRP[def (p).grp]); if (p == GB + G_POLY) { n.clr().a ("Voices (most notes at once)"); g.clr().a ("Voice"); } } if (p < GB) { g.a (", layer ").c ((char) ('A' + p / NP)); }
    }
    void searchDlg (float x, float y, float ww, float h)
    {
        const Theme& q = th_(); text ("SEARCH", x + 20, y + 12, 140, 26, 22, q.title, 0, false, true); field (5, srch, x + 130, y + 12, 420, 28, "a sound, or a control like unison, cutoff, glide"); text ("Enter opens the first one", x + 566, y + 12, 240, 28, 13.5f, q.dim, 0); srN = 0; const float cw = (ww - 60) / 2, x2 = x + 40 + cw; const int rows = 17; text ("CONTROLS", x + 20, y + 52, cw, 18, 15, 0xff02EBBA, 0, false, true); text ("SOUNDS", x2, y + 52, cw, 18, 15, 0xffCD92FE, 0, false, true);
        auto row = [&] (float bx, float by, const char* a, const char* b, int id, u32 c) { const bool o = mxp >= bx && mxp < bx + cw && myp >= by && myp < by + 28; fill (bx, by, cw, 28, 4, o ? q.pan2 : q.disp); if (o) strk (bx + .5f, by + .5f, cw - 1, 27, 4, c); text (a, bx + 12, by, cw * .62f, 28, 15, q.txt, 0, false, o); text (b, bx + cw * .6f, by, cw * .4f - 12, 28, 12.5f, c, 2); hit (H_BTN, bx, by, cw, 28, id); if (! srN++) sr1 = id; };
        if (! srch.n) { text ("Type a few letters.", x + 20, y + 84, cw, 24, 16, q.dim, 0); text ("Click a control and MeowPoly goes to it and lights it up.", x + 20, y + 108, cw, 24, 16, q.dim, 0); text ("Click a sound to load it.", x2, y + 84, cw, 24, 16, q.dim, 0); return; }
        int k = 0; Str<60> n, g; for (int pass = 0; pass < 3 && k < rows; ++pass) for (int j = 0; j < NP + G_N && k < rows; ++j)
        {
            const int p = j < G_N ? GB + j : L (j - G_N); const auto& d = def (p); if (d.unit == U_RACK && ! rspec (p)) continue; nameOf (p, n, g); const bool a = all_ (n.s, nullptr, srch.s), b = a || all_ (n.s, g.s, srch.s), t = tipOf (p) && all_ (n.s, tipOf (p), srch.s); if (pass == 0 ? ! a : pass == 1 ? a || ! b : a || b || ! t) continue; const int m = p < GB ? p % NP : -1; if (m >= P_MTX && m < P_MTX + NSLOT * 4 && ! has (srch.s, "slot") && ! has (srch.s, "matrix")) continue; row (x + 20, y + 76 + 31 * (float) k++, n.s, g.s, B_FP + p, 0xff02EBBA);
        }
        if (! k) text ("No control has that name.", x + 20, y + 84, cw, 24, 16, q.dim, 0); int m = 0; for (int i = 0; i < NFACT + NU && m < rows; ++i) { if (i >= NFACT && ! uon[i - NFACT]) continue; Str<40> nm; Str<16> ct; nameCat (i < NFACT ? FACT[i] : ustore[i - NFACT], nm, ct); if (! all_ (nm.s, ct.s, srch.s)) continue; row (x2, y + 76 + 31 * (float) m++, nm.s, ct.s, B_FS + i, 0xffCD92FE); } if (! m) text ("No sound has that name.", x2, y + 84, cw, 24, 16, q.dim, 0);
    }
    // opens the page a control lives on, by trying the pages until one of them shows it
    bool shown (int p) const { for (int i = 0; i < nh; ++i) { const Hit& h = hits[i]; if ((h.k == H_KNOB || h.k == H_FADER || h.k == H_SEL || h.k == H_TOG || h.k == H_SEG || h.k == H_XO) && h.p == p) return true; } return false; }
    // a control that only shows in some states: the one next to it that decides that
    static int near_ (int p) { if (p >= GB) { const int g = p - GB; if (g >= G_CN && g < G_CN + NCHN) return GB + G_CHD; if (g >= G_EQ && g < G_EQ + EQN * QN_) return p - (g - G_EQ) % QN_ + Q_TY; return -1; } const int k = p % NP; if (k < P_NLVL) return p - k % ON_ + O_TYPE; if (k >= P_PROC && k < P_PROC + NPROC * 4) return p - (k - P_PROC) % 4; return -1; }
    void locate (int want)
    {
        int p = want;
        dlg = 0; focus = 0; menu = M_NONE; if (p < GB) cur = p / NP; const int kc = ccap, kt = tcap; ccap = tcap = 0; const double t = now; auto ok = [&] { draw (t); return shown (p); }; auto go = [&] { static const int pg[6] = { 1, 0, 5, 2, 4, 3 }; const int e0 = envT, l0 = lfoT, s0 = sub, b0 = band, r0 = rsel, i0 = insBig, m0 = mtop, p0 = page;
            for (int a : pg) { page = a; if (a == p0 || a == 1 || a == 4) if (ok()) return true; if (a == 1) { for (int k = 0; k < 4; ++k) { envT = k; if (ok()) return true; } envT = e0; for (int k = 0; k < 5; ++k) { lfoT = k; if (ok()) return true; } lfoT = l0; } else if (a == 4) { for (int s_ = 0; s_ < 4; ++s_) { sub = s_; if (s_ == 0) { for (int k = -1; k < 2; ++k) { insBig = k; if (ok()) return true; } insBig = i0; } else if (s_ == 1) { for (int k = 0; k < EQN; ++k) { band = k; if (ok()) return true; } band = b0; } else if (s_ == 3) { for (int k = 0; k < NRK; ++k) { rsel = k; if (ok()) return true; } rsel = r0; } else if (ok()) return true; } sub = s0; } else if (a == 3) { for (int k = 0; k <= MROWS - MVIS; k += MVIS - 1) { mtop = k; if (ok()) return true; } mtop = m0; } else if (ok()) return true; }
            page = p0; dlg = 2; if (ok()) return true; dlg = 0; return false; }; bool found = go(); if (! found && near_ (p) >= 0 && near_ (p) != p) { p = near_ (p); found = go(); } ccap = kc; tcap = kt; tsT[0] = tsT[1] = -1; anT = -1; if (found) { locP = p; locT = now + 4; } else { Str<60> n, g; nameOf (p, n, g); Str<80> s (n.s); if (s.n > 44) s.s[s.n = 44] = 0; s.a (" has no knob in the window"); say (s.s); }
    }
    void locRing() { if (locP < 0 || now > locT) { locP = -1; return; } for (int i = 0; i < nh; ++i) { const Hit h = hits[i]; if ((h.k == H_KNOB || h.k == H_FADER || h.k == H_SEL || h.k == H_TOG || h.k == H_SEG || h.k == H_XO) && h.p == locP) { float x = h.x, ww = h.w; if (h.k == H_SEG) for (int j = i + 1; j < nh && hits[j].k == H_SEG && hits[j].p == locP; ++j) ww = hits[j].x + hits[j].w - x; const float a = .55f + .45f * sn ((float) (locT - now) * 1.5f), g = 5 + 5 * a; strk (x - g, h.y - g, ww + 2 * g, h.h + 2 * g, 10, al (0xffFFD100, .3f * a), 8); strk (x - g, h.y - g, ww + 2 * g, h.h + 2 * g, 10, 0xffFFD100, 2.6f); return; } } }
    // ----- KORG multi/poly sounds -----
    std::string frame; bool wrote = false; Report rep; Str<40> repN; int gpu = 0, gpuNow = 0; const char* gpuT[4] = { "", "Now: graphics card", "Now: processor", "Now: chosen by the system" };
    bool openMp (const u8* d, int n)
    {
        static Patch q; rep = Report(); if (const char* e = readMultiPoly (d, n, q, rep)) { say (e); return false; } hold(); P = q; unhold(); curPre = 0; cur = 0; for (int l = 0; l < NL; ++l) if (P.p[cur * NP + P_LON] < .5f) cur = (cur + 1) % NL; setPatch(); dirty = true; repN.clr().a (P.name.s); dlg = 10; focus = 0; wrote = false; frame.assign ((const char*) d, (size_t) n); return true;
    }
    // the last multi/poly file that was opened lends its frame
    void saveMp()
    {
        if (frame.empty()) { say ("First open a sound you exported from multi/poly: it lends the file its frame"); return; }
        rep = Report(); std::string o; if (const char* e = writeMultiPoly (P, frame, o, rep, (u32) (now * 1e6) ^ hashOf (P.name.s))) { say (e); return; } Str<48> n (P.name.s); for (char* c = n.s; *c; ++c) if (! ((*c >= '0' && *c <= '9') || (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || *c == ' ' || *c == '-')) *c = ' '; n.a (".mpperf"); repN.clr().a (P.name.s); wrote = true; dlg = 10; focus = 0; host->saveFile (n.s, (const u8*) o.data(), (int) o.size());
    }
    static u32 hashOf (const char* s) { u32 h = 2166136261u; for (; *s; ++s) h = (h ^ (u8) *s) * 16777619u; return h | 1; }
    void mpDlg (float x, float y, float ww, float h)
    {
        const Theme& q = th_(); text (wrote ? "SAVED FOR MULTI/POLY" : "MULTI/POLY SOUND OPENED", x + 20, y + 12, 460, 26, 22, q.title, 0, false, true); text (repN.s, x + 20, y + 48, ww - 40, 26, 20, 0xff02EBBA, 0, false, true); text (wrote ? "In multi/poly: open the Librarian page, then pick Import in the menu. Close to this sound, not the same." : "Rebuilt with MeowPoly's own oscillators, filters and effects. Close to the original, not the same.", x + 20, y + 76, ww - 40, 20, 14.5f, q.txt, 0); if (! rep.n) text (wrote ? "Everything in the sound found a place." : "Everything in the file found a place.", x + 20, y + 110, ww - 40, 22, 15, q.dim, 0); else text ("What is different or was left out:", x + 20, y + 106, ww - 40, 20, 14.5f, q.dim, 0);
        float yy = y + 132; for (int i = 0; i < rep.n && yy < y + h - 60; ++i) { circ (x + 27, yy + 10, 2.6f, 0xffFFA600); const char* t = rep.l[i].s; while (*t && yy < y + h - 60) { int e = 0, last = 0; while (t[e] && e < 98) { ++e; if (t[e] == ' ' || ! t[e]) last = e; } char o[104]; memcpy (o, t, (usize) last); o[last] = 0; text (o, x + 38, yy, ww - 60, 20, 14, q.txt, 0); yy += 19; t += last; while (*t == ' ') ++t; } yy += 3; } if (! wrote) btn (B_SAVE, x + 20, y + h - 46, 200, 32, "KEEP IT IN YOUR SOUNDS", true, 0xff02EBBA, nullptr, 14);
    }
