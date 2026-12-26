/* The DEskos manual: the contents on a small screen, searching, a picture close up, a step ticked off. Nothing leaves the browser. */
(function () {
  "use strict";
  var B = document.body, $ = function (s, r) { return (r || document).querySelector(s); }, $$ = function (s, r) { return [].slice.call((r || document).querySelectorAll(s)); };
  // the contents
  var menu = $(".menu");
  if (menu) menu.addEventListener("click", function () { menu.setAttribute("aria-expanded", B.classList.toggle("open")); });
  var toc = $(".toc"), on = $(".toc li.on");
  if (toc && on && toc.scrollHeight > toc.clientHeight) toc.scrollTop = Math.max(0, on.offsetTop - toc.clientHeight / 3);
  if (toc) toc.addEventListener("click", function (e) { if (e.target === toc) { B.classList.remove("open"); menu.setAttribute("aria-expanded", "false"); } });
  if (innerWidth < 720) $$(".here").forEach(function (d) { d.open = false; });
  // another language: the same page, at the same place
  var lang = $(".langsel select");
  if (lang) {
    var here = lang.selectedIndex;
    lang.addEventListener("change", function () { location.href = lang.value + location.hash; });
    addEventListener("pageshow", function () { lang.selectedIndex = here; });
  }
  // a question that is linked to opens
  function open() { var t = location.hash && document.getElementById(decodeURIComponent(location.hash.slice(1))); if (t && t.tagName === "DETAILS") t.open = true; }
  addEventListener("hashchange", open); open();
  // a number in the words, or in the list under a picture, shows its place on the picture
  function light(pic, n) { if (!pic) return; pic.classList.toggle("on", !!n); $$("[data-n]", pic).forEach(function (m) { m.classList.toggle("hit", m.dataset.n === n); }); }
  $$("figure.shot").forEach(function (f) {
    var pic = $(".pic", f);
    $$(".legend li", f).forEach(function (li) {
      li.addEventListener("pointerenter", function () { light(pic, li.dataset.n); }); li.addEventListener("pointerleave", function () { light(pic, null); });
    });
    if (!pic || pic.classList.contains("missing")) return;
    pic.addEventListener("click", function () {
      var d = document.createElement("dialog"), c = pic.cloneNode(true), i = $("img", c); d.className = "close-up"; i.loading = "eager";
      c.style.setProperty("--r", i.getAttribute("width") / i.getAttribute("height")); c.style.setProperty("--ww", Math.max(1.6 * i.getAttribute("width"), 700) + "px"); c.classList.remove("on");
      d.appendChild(c); B.appendChild(d); d.showModal();
      d.addEventListener("click", function () { d.close(); }); d.addEventListener("close", function () { d.remove(); });
    });
  });
  // copying a command
  $$(".copy").forEach(function (b) { b.addEventListener("click", function () { var t = $("code", b.parentNode).textContent; navigator.clipboard && navigator.clipboard.writeText(t).then(function () { b.textContent = "\u2713"; setTimeout(function () { b.textContent = b.dataset.t; }, 1300); }); }); b.dataset.t = b.textContent; });
  // steps ticked off stay so, on this computer
  var K = "deskos-manual-steps", done = {};
  try { done = JSON.parse(localStorage.getItem(K) || "{}"); } catch (e) {}
  $$(".tick input").forEach(function (c) { c.checked = !!done[c.dataset.step]; c.addEventListener("change", function () { if (c.checked) done[c.dataset.step] = 1; else delete done[c.dataset.step]; try { localStorage.setItem(K, JSON.stringify(done)); } catch (e) {} }); });
  // searching
  var form = $(".find"); if (!form) return;
  var box = $("input", form), hits = $(".hits", form), sel = -1, asked = false;
  /*rank: [score, page, section], best first; section = [heading, anchor, text, other words]*/
  function norm(s) { return s.normalize("NFKC").toLowerCase().normalize("NFD").replace(/([a-z])[\u0300-\u036f]+/g, "$1").normalize("NFC").replace(/wi-fi/g, "wifi").replace(/[\u2018\u2019]/g, "'").replace(/\u00df/g, "ss"); }
  // the small words of a question carry nothing: English, Spanish, French, German (accents are gone by now), and the question words of Korean
  var small = new RegExp("^(" + ("a an the is are was be to of in on at for from my me i it its do does did no not can cannot can't won't don't doesn't will how what why where when which with and or if after get want there" +
    " el la los las un una unos unas de del en con por para mi mis se lo le es esta estan y o que como cual donde cuando hay hacer hago puedo puede quiero tengo ya al su sin" +
    " les des du au aux dans avec pour par sur mon ma mes je il elle ne pas plus est sont ce cette ca et ou comment quoi quel quelle quand faire fais peux peut veux ai qu" +
    " der die das den dem ein eine einen einem einer und oder ist sind ich mein meine meinen mir mich er sie nicht kein keine kann wie was wo wann warum mit auf im am zu zum zur von vom fur aus bei nach wird habe hat" +
    " 어떻게 왜 어디 무엇 언제 안 못 수 것 내 제 방법 하는 하기 하는법 안돼요 안되요 안됨 안돼").split(" ").join("|") + ")$");
  function one(w) { return /^[a-z-]{3,}s$/.test(w) && !/(ss|us|is)$/.test(w) ? w.slice(0, -1) : w; }      // apps -> app
  // a Korean word without the particle that hangs on it
  function bare(w) { return w.length > 2 ? w.replace(/(에서|으로|까지|부터|이나|이|가|을|를|은|는|에|로|와|과|도|의)$/, "") : w; }
  // Chinese is written without gaps: the question words out, and what is left in pairs of characters
  function han(M) { return !/[\u3041-\u3093]/.test(M.map(function (p) { return p.c; }).join("")); }
  function pairs(w) {
    var o = []; w.replace(/为什么|什么|怎么样?|怎样|如何|没有|不能|不了|无法|可以|哪里|哪儿|[吗呢的了我]/g, " ").split(" ").forEach(function (x) { if (x.length < 3) return x && o.push(x); for (var i = 0; i < x.length - 1; i++) o.push(x.substr(i, 2)); }); return o;
  }
  function pieces(q, zh) {      // a question in words that carry something: scripts apart, the small words left out
    if (zh) q = q.replace(/[\u4e00-\u9fa0\u3005]+/g, function (w) { return " " + pairs(w).join(" ") + " "; });
    return (q.match(/[a-z0-9\u00e0-\u024f][a-z0-9\u00e0-\u024f+.'-]*|[\u30a1-\u30fa\u30fc]+|[\u4e00-\u9fa0\u3005]+|[\u3041-\u3093]{2,}|[\uac00-\ud7a3]+/g) || []).map(function (w) {
      return /^[\u3041-\u3093]/.test(w) ? w.replace(/^(から|まで|より|だけ|しか|が|を|に|は|で|の|と|も|へ)/, "") : /^[\uac00-\ud7a3]/.test(w) ? bare(w) : w.replace(/^(l|d|j|n|s|m|t|c|qu)'/, "");
    }).filter(function (w) { return !small.test(w); }).map(one).filter(function (w, i, a) { return a.indexOf(w) === i && (/^[\u3041-\u3093]/.test(w) ? w.length > 2 : /^[a-z0-9]/.test(w) ? w.length > 1 : true); });
  }
  function rank(M, query) {
    var q = norm(query.trim()), ws = q.split(/[\s\u3000]+/).filter(Boolean), r = [], had = {}, all = [];
    if (!ws.length) return r; var big = ws.filter(function (w) { return !small.test(w); }); ws = (big.length ? big : ws).map(one);
    M.forEach(function (p, x) { var c = norm(p.c); p.s.forEach(function (s, y) { var one1 = s[1].indexOf("set-") === 0; all.push({ id: x + "." + y, p: p, s: s, c: one1 ? "" : c, one: one1, h: norm(s[0]), t: norm(s[2]), k: "/" + norm(s[3] || "").replace(/ \/ /g, "/") + "/" }); }); });
    all.forEach(function (e) {      // all the words, as they stand
      var sc = e.k.indexOf("/" + q + "/") >= 0 ? 14 : 0;
      for (var i = 0; i < ws.length; i++) {
        var w = ws[i], a = e.h.indexOf(w) >= 0 ? 12 : 0, k = e.k.indexOf(w) >= 0 ? 9 : 0, b = e.t.indexOf(w) >= 0 ? 3 : 0, d = e.c.indexOf(w) >= 0 ? 4 : 0;
        if (!a && !b && !d && !k) return; if (!a && !b && !k && ws.length === 1 && e.s[1]) return; sc += Math.max(a, k) + b + d;
      }
      if (e.one) sc = e.h === q ? sc + 6 : sc * 0.5;      // (one setting's row in a table: after the pages that explain, unless it is named)
      had[e.id] = 1; r.push([sc, e.p, e.s]);
    });
    r.sort(function (a, b) { return b[0] - a[0]; });
    if (r.filter(function (x) { return x[2][1].indexOf("set-"); }).length < 6) {      // then what comes near it
      var ps = pieces(q, han(M)), n = all.filter(function (e) { return !e.one; }).length, sum = 0, wt = ps.map(function (w) { var f = 0; all.forEach(function (e) { if (!e.one && (e.h.indexOf(w) >= 0 || e.k.indexOf(w) >= 0 || e.t.indexOf(w) >= 0)) f++; }); var v = f ? Math.log(1 + n / f) : 0; sum += v; return v; }), near = [];
      if (sum) all.forEach(function (e) {
        if (had[e.id]) return; var got = 0, sc = 0;
        ps.forEach(function (w, i) { var v = (e.h.indexOf(w) >= 0 ? 6 : 0) + (e.k.indexOf(w) >= 0 ? 5 : 0) + (e.t.indexOf(w) >= 0 ? 1 : 0) + (e.c.indexOf(w) >= 0 ? 2 : 0); if (v) { got += wt[i]; sc += v * wt[i]; } });
        if (e.one) sc *= 0.5; if (got > sum * 0.55 && sc > 5) near.push([sc / 10, e.p, e.s]);
      });
      near.sort(function (a, b) { return b[0] - a[0]; }); r = r.concat(near.slice(0, 10));
    }
    return r;
  }
  /*end of rank*/
  function load(then) { if (window.MANUAL) return then(); if (asked) return; asked = true; var s = document.createElement("script"); s.src = "search.js"; s.onload = then; document.head.appendChild(s); }
  function esc(s) { return s.replace(/[&<>"]/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]; }); }
  function mark(s, ws) { var h = esc(s), l = ws.filter(Boolean).map(function (w) { return esc(w).replace(/[.*+?^${}()|[\]\\]/g, "\\$&").replace(/wifi/g, "wi-?fi").replace(/[aeiounc]/g, function (c) { return { a: "[a\u00e0-\u00e5]", e: "[e\u00e8-\u00eb]", i: "[i\u00ec-\u00ef]", o: "[o\u00f2-\u00f6]", u: "[u\u00f9-\u00fc]", n: "[n\u00f1]", c: "[c\u00e7]" }[c]; }); }); return l.length ? h.replace(new RegExp("(" + l.join("|") + ")(?![^&]{0,5};)", "gi"), "<mark>$1</mark>") : h; }
  function look() {
    if (!window.MANUAL) return; var q = box.value.trim(); sel = -1;
    if (!q) { hits.hidden = true; return; }
    var r = rank(window.MANUAL, q), ws = norm(q).split(/[\s\u3000]+/).filter(function (w, i, a) { return w && (a.length === 1 || !small.test(w)); }).map(one), ps = pieces(norm(q), han(window.MANUAL)).filter(function (w) { return w.length > 1 || /[\u4e00-\u9fa0\uac00-\ud7a3]/.test(w); });
    hits.innerHTML = r.length ? r.slice(0, 24).map(function (x) {
      var t = x[2][2], nt = norm(t), ms = ws.every(function (w) { return nt.indexOf(w) < 0; }) ? ps : ws, at = ms.map(function (w) { return nt.indexOf(w); }).filter(function (i) { return i >= 0; }), i = at.length ? Math.max(0, Math.min.apply(0, at) - 34) : 0;
      return '<a href="' + x[1].p + ".html" + (x[2][1] ? "#" + x[2][1] : "") + '"><b>' + mark(x[2][0], ms) + "</b><small>" + x[1].n + ". " + esc(x[1].c) + "</small>" + (t ? "<small>" + (i ? "\u2026" : "") + mark(t.slice(i, i + 110), ms) + "\u2026</small>" : "") + "</a>";
    }).join("") : "<p>\u2205 " + esc(q) + "</p>";
    hits.hidden = false;
  }
  box.addEventListener("focus", function () { load(look); }); box.addEventListener("input", function () { load(look); });
  form.addEventListener("submit", function (e) { e.preventDefault(); var a = $$("a", hits)[Math.max(0, sel)]; if (a && !hits.hidden) location.href = a.href; });
  box.addEventListener("keydown", function (e) {
    var a = $$("a", hits); if (e.key === "Escape") { hits.hidden = true; box.blur(); }
    if ((e.key === "ArrowDown" || e.key === "ArrowUp") && a.length) { e.preventDefault(); sel = (sel + (e.key === "ArrowDown" ? 1 : -1) + a.length) % a.length; a.forEach(function (x, i) { x.classList.toggle("sel", i === sel); }); a[sel].scrollIntoView({ block: "nearest" }); }
  });
  document.addEventListener("pointerdown", function (e) { if (!form.contains(e.target)) hits.hidden = true; });
  document.addEventListener("keydown", function (e) { if (e.key === "/" && !/^(INPUT|TEXTAREA)$/.test(document.activeElement.tagName)) { e.preventDefault(); box.focus(); } });
})();
