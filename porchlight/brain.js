// Works out every chord ahead of time. Notes themselves never wait for this script: they are played by Max's
// own fast objects from the tables filled here (outlet 0 = chords, 1 = left-hand states, 2 = left-hand start).
autowatch = 0; inlets = 1; outlets = 4;   // outlet 3 = notes from clicking a tile
var P = { mode: 0, key: 0, scale: 1, type: 0, voicing: 1, reg: 1, left: 3, bass: 0, strum: 0 };
var KEYSEMI = [0, 2, 4, 5, 7, 9, 11, 1, 3, 6, 8, 10];   // tile -> piano key: seven white, then five black
var SCALES = [[0,2,4,5,7,9,11],[0,2,3,5,7,8,10],[0,2,3,5,7,8,11],[0,2,3,5,7,9,11],[0,2,3,5,7,9,10],[0,1,3,5,7,8,10],[0,2,4,6,7,9,11],[0,2,4,5,7,9,10]];
var PARENT = [0, 3, 3, 3, 10, 8, 7, 5];                  // scale root -> its relative major, for sharps or flats
var SHARP = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"], FLAT = ["C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"];
var ROMAN = ["I","II","III","IV","V","VI","VII"], DEG = ["I","bII","II","bIII","III","IV","#IV","V","bVI","VI","bVII","VII"];
var TYPES = ["Triad","7th","9th","Sus2","Sus4","Add9","6th"], VOICES = ["Close","Smooth","Open","Drop 3","Spread"];
var HANDS = ["Maj","Min","Sus4","Dim","6","7","Maj7","Aug","Sus2","","","9"];
var QUAL = { 0: [0,4,7], 2: [0,3,7], 4: [0,5,7], 5: [0,3,6], 1: [0,4,8], 3: [0,2,7] }, QORDER = [0,2,4,5,1,3], EXTRA = [[7,9],[9,10],[11,11],[10,14]];
// chords from outside the key: [steps above the key note, minor?, 7th]
var OUT_MIN = [[7,0,10],[5,0,10],[2,1,10],[1,0,11],[0,0,11],[10,0,10],[8,0,11],[3,0,11],[10,1,10],[3,1,10]], OUT_MAJ = [[5,1,10],[10,0,10],[8,0,11],[3,0,11],[2,0,10],[4,0,10],[7,1,10],[1,0,11],[0,1,10],[9,0,10]];
var tiles = [], held = {}, latched = {}, lit = [], ready = 0, sent = 0, lastMode = -1;

function names() { var m = (P.key + PARENT[P.scale]) % 12; return [5,10,3,8,1].indexOf(m) >= 0 ? FLAT : SHARP; }
function build(t, third, fifth, sev, nine, four, two, six) {   // a clashing extension is left off, not played
    var tri = [0, third, fifth], ok = fifth === 7;
    if (t === 1) return tri.concat(sev);
    if (t === 2) return nine === 14 ? tri.concat(sev, 14) : tri.concat(sev);
    if (t === 3) return ok && two === 2 ? [0, 2, 7] : tri;
    if (t === 4) return ok && four === 5 ? [0, 5, 7] : tri;
    if (t === 5) return nine === 14 ? tri.concat(14) : tri;
    if (t === 6) return ok && six === 9 ? tri.concat(9) : tri;
    return tri;
}
function diatonic(d, t) {
    var s = SCALES[P.scale], at = function (n) { return s[(d + n) % 7] + 12 * Math.floor((d + n) / 7) - s[d]; };
    return build(t, at(2), at(4), at(6), at(8), at(3), at(1), at(5));
}
function outside() {
    var minor = SCALES[P.scale][2] === 3, have = [], out = [], c = minor ? OUT_MIN : OUT_MAJ, d, k;
    for (d = 0; d < 7; d++) have.push(SCALES[P.scale][d] + ":" + diatonic(d, 0).join());
    for (k = 0; k < c.length && out.length < 5; k++) {
        var th = c[k][1] ? 3 : 4; if (have.indexOf(c[k][0] + ":" + [0, th, 7].join()) >= 0) continue;
        out.push({ step: c[k][0], iv: build(P.type, th, 7, c[k][2], 14, 5, 2, 9), minor: c[k][1] });
    }
    return out;
}
function chordName(iv) {
    var h = function (n) { return iv.indexOf(n) >= 0; }, q = h(3) ? "m" : "", dim = h(3) && h(6), aug = h(4) && h(8), s = "";
    if (!h(3) && !h(4)) q = "", s = h(5) ? "sus4" : "sus2";
    var six = h(9) && !(dim && h(9)), nine = h(14);
    if (dim && h(9)) return "dim7" + (nine ? "/9" : "");
    if (dim) return h(10) ? (nine ? "m9b5" : "m7b5") : h(11) ? "dimM7" : "dim" + (nine ? "(9)" : "");
    if (aug) return "aug" + (h(11) ? "M7" : h(10) ? "7" : six ? "6" : "") + (nine ? "(9)" : "");
    var e = h(11) ? (q ? "M" : "maj") + (nine ? "9" : "7") : h(10) ? (nine ? "9" : "7") : six ? (nine ? "6/9" : "6") : nine ? "add9" : "";
    if (six && (h(10) || h(11))) e += "(6)"; else if (h(10) && h(11)) e += "(7)";
    return q + e + s;
}
// Turns a chord into real notes around the octave of the key you press, lowest first.
function voice(root, iv) {
    var n = iv.map(function (x) { return x + root; }), v = P.voicing, k, best, i, c, m;
    n.sort(function (a, b) { return a - b; });
    if (v === 1) {
        var pcs = n.map(function (x) { return ((x % 12) + 12) % 12; }).sort(function (a, b) { return a - b; }); best = null;
        for (k = 0; k < pcs.length; k++) for (i = -1; i <= 1; i++) {
            c = pcs.map(function (x, j) { return x + (j < k ? 12 : 0) + 12 * i; }).sort(function (a, b) { return a - b; });
            m = Math.abs(c.reduce(function (a, b) { return a + b; }, 0) / c.length - 7.1);
            if (!best || m < best.m) best = { m: m, c: c };
        }
        n = best.c;
    } else if (v === 2) n[1] += 12;
    else if (v === 3) n[Math.max(0, n.length - 3)] -= 12;
    else if (v === 4) n = n.map(function (x, j) { return j === 0 ? x - 12 : j % 2 ? x + 12 : x; });
    n.sort(function (a, b) { return a - b; });
    if (P.bass) { var b = root; while (b >= n[0]) b -= 12; n.unshift(b); }
    return n.map(function (x) { return x + 12 * (P.reg - 1); });
}
// One whole number per note: wait in ms * 256 + (note + 64)
function pack(notes) { return notes.map(function (x, i) { return Math.round(i * P.strum) * 256 + x + 64; }); }
function rootOf(step) { var r = P.key > 6 ? P.key - 12 : P.key; return r + step; }

function rebuild() {
    var s = SCALES[P.scale], nm = names(), d, pc, q, x, k, row, iv; tiles = [];
    for (d = 0; d < 7; d++) { iv = diatonic(d, P.type); var small = iv.indexOf(3) >= 0 || diatonic(d, 0)[1] === 3;
        tiles.push({ step: s[d], iv: iv, roman: small ? ROMAN[d].toLowerCase() : ROMAN[d] }); }
    outside().forEach(function (o) { tiles.push({ step: o.step, iv: o.iv, roman: o.minor ? DEG[o.step].toLowerCase() : DEG[o.step] }); });
    tiles.forEach(function (t, i) { t.name = nm[(P.key + t.step) % 12] + chordName(t.iv); outlet(0, [KEYSEMI[i]].concat(pack(voice(rootOf(t.step), t.iv)))); });
    if (P.mode) for (q = 0; q < 7; q++) for (x = 0; x < 16; x++) for (pc = 0; pc < 12; pc++) {   // row 1 on: left-hand chords
        d = s.indexOf((pc - P.key + 12) % 12);
        iv = q ? QUAL[QORDER[q - 1]].slice() : d >= 0 ? diatonic(d, P.type) : [0, 4, 7];
        for (k = 0; k < 4; k++) if (x >> k & 1 && iv.indexOf(EXTRA[k][1]) < 0) iv.push(EXTRA[k][1]);
        row = 1 + q * 16 + x; outlet(0, [row * 12 + pc].concat(pack(voice(pc, iv))));
    }
    if (P.mode !== lastMode) { for (k = 0; k < 4096; k++) outlet(1, [k, P.mode ? stateRow(k) : 0]); lastMode = P.mode; }
    outlet(2, zone()); draw();
}
function stateRow(mask) {
    var q = 0, x = 0, k;
    for (k = 0; k < 6; k++) if (mask >> QORDER[k] & 1) { q = k + 1; break; }
    for (k = 0; k < 4; k++) if (mask >> EXTRA[k][0] & 1) x |= 1 << k;
    return 1 + q * 16 + x;
}
function zone() { return P.left ? 12 + 12 * P.left : 200; }   // Off sits above every real key, so only tile clicks reach it

function ui(n) { var o = this.patcher.getnamed(n), a = Array.prototype.slice.call(arguments, 1); if (o) o.message.apply(o, a); }
var AMBER = [1,.72,.3,1], IN = [.24,.17,.13,1], OUT = [.17,.15,.29,1], ROSE = [.72,.6,1,1];
function draw() {
    var i, n, hand = P.mode === 1;
    for (i = 0; i < 12; i++) {
        n = hand ? HANDS[i] : tiles[i].name;
        ui("tile" + i, "text", n || "-"); ui("roman" + i, "set", hand ? (!n ? " " : i === 4 || i === 5 || i === 6 || i === 11 ? "add" : "type") : tiles[i].roman); paint(i, false);
    }
    ui("title", "set", names()[P.key] + " " + ["major","minor","harmonic minor","melodic minor","dorian","phrygian","lydian","mixolydian"][P.scale]);
    ui("hint", "set", hand ? (P.left ? "Hold these with your left hand, play one note with your right" : "Click a tile to hold it, then play one note")
        : (P.left ? "Left hand taps: C to B = " + TYPES.join(", ") + "  |  black keys = " + VOICES.join(", ") : "Every key plays a chord. Turn on Left Hand to change them as you play"));
}
function paint(i, on) { if (on === lit[i] && ready > 1) return; lit[i] = on; ui.apply(this, ["tile" + i, "activebgcolor"].concat(on ? (i < 7 ? AMBER : ROSE) : i < 7 ? IN : OUT)); ui("tile" + i, "activetextcolor", on ? .1 : 1, on ? .06 : .95, on ? .05 : .86, 1); }

var job = new Task(function () { rebuild(); }, this);
function later() { if (ready) { job.cancel(); job.schedule(15); } }
function bang() { ready = 1; lastMode = -1; rebuild(); ready = 2; }                 // the device has finished loading
function set(name, v) { if (P[name] === v) return; P[name] = v; if (name === "mode" || name === "left") letGo(); later(); }
function letGo() { for (var i in latched) if (latched[i]) outlet(3, [latched[i], 0]); latched = {}; }
function note(p, v) {                                                               // a copy of what you play, for lights and taps
    var z = zone(), inz = p >= z && p < z + 12, i = KEYSEMI.indexOf(((p % 12) + 12) % 12);
    if (inz && !P.mode) { if (v) { if (i < 7) ui("type", "int", i); else ui("voicing", "int", i - 7); } return; }
    if (P.mode ? inz : true) paint(i, v > 0);
}
function tile(i) {
    if (!P.mode) { var p = 60 + KEYSEMI[i]; if (zone() <= p && p < zone() + 12) p += 12; outlet(3, [p, 96]); var t = new Task(function () { outlet(3, [p, 0]); }, this); t.schedule(700); return; }
    if (!HANDS[i]) return; var k = zone() + KEYSEMI[i];
    if (latched[i]) { outlet(3, [latched[i], 0]); latched[i] = 0; } else { latched[i] = k; outlet(3, [k, 1]); }
}
