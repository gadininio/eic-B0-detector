// ===== Reader highlights and notes =====
// Select text in the page body, then "Highlight" (the bar sits below the selection: claude.ai puts its
// own Comment button above it); click a highlight to add a note. Each highlight is stored as its quote plus
// 40 characters of context on each side, so it finds its place again after the page is edited; one
// it cannot find is listed as "not found" in the Highlights panel. Storage: the viewer's own private
// db subtree (data/users/<id>/lists/highlights, synced across devices) when the page can write there,
// else this browser's localStorage.
//
// Reusable kit (master: ~/.claude/web-kits/highlights). Options on the script tag:
//   <script src="hl.js" data-root="main" data-key="..." data-title="..."></script>
//   data-root   CSS selector of the highlightable text (default: main, else article, else body)
//   data-key    localStorage key for the browser fallback (default: "hl:" + page title)
//   data-title  heading of "Copy all as text" (default: the page title)
// An element with id="highlights" holding <ul id="hl-list-page" class="hl-list"> becomes the page's
// "My highlights" section; the page needs the capabilities {db: {}, user: {}} for account storage.
(function () {
  var me = document.currentScript;
  var opt = (me && me.dataset) || {};
  var root = (opt.root && document.querySelector(opt.root)) || document.querySelector('main') ||
    document.querySelector('article') || document.body;
  if (!root) {
    return;
  }
  var LOCAL_KEY = opt.key || ('hl:' + (document.title || location.pathname));
  var TITLE = opt.title || document.title || 'This page';
  var SKIP_IDS = new Set(['highlights', 'hl-bar', 'hl-pop', 'hl-panel', 'hl-fab']);
  var CTX = 40;
  var BLOCK = new Set(['p', 'div', 'li', 'td', 'th', 'tr', 'dt', 'dd', 'h1', 'h2', 'h3', 'h4', 'h5', 'h6',
    'figcaption', 'br', 'ul', 'ol', 'dl', 'table', 'section', 'article', 'figure']);
  var SKIP = new Set(['script', 'style', 'textarea', 'svg', 'noscript', 'template', 'button']);
  var NO_WRAP_PARENT = new Set(['table', 'thead', 'tbody', 'tr', 'ul', 'ol', 'dl']);

  var hls = new Map();      // id -> stored highlight {quote, prefix, suffix, note, sec, created, updated}
  var placed = new Map();   // id -> true if it is on the page, false if its text was not found
  var mode = 'loading';     // 'loading' | 'db' | 'local'
  var dbCol = null;
  var unsub = null;
  var statusText = 'Loading saved highlights…';

  // ---------- text index of the page body ----------
  // One normalized string (whitespace runs -> one space, a math formula -> U+FFFC, a space between
  // blocks) and, per text node, the raw offset of each character it contributes.
  function buildIndex() {
    var parts = [];
    var count = 0;
    var lastSpace = true;
    var entries = [];
    function push(ch) {
      parts.push(ch);
      count += 1;
    }
    function addText(node) {
      var s = node.data;
      var map = [];
      var start = count;
      for (var i = 0; i < s.length; i++) {
        var ch = s[i];
        if (/\s/.test(ch)) {
          if (!lastSpace) {
            push(' ');
            map.push(i);
            lastSpace = true;
          }
        } else {
          push(ch);
          map.push(i);
          lastSpace = false;
        }
      }
      if (map.length) {
        entries.push({ n: node, s: start, map: map, math: false });
      }
    }
    function walk(el) {
      for (var c = el.firstChild; c; c = c.nextSibling) {
        if (c.nodeType === 3) {
          addText(c);
        } else if (c.nodeType === 1) {
          var t = c.localName;
          if (t === 'mjx-container') {
            entries.push({ n: c, s: count, map: null, math: true });
            push('\uFFFC');
            lastSpace = false;
          } else if (!SKIP.has(t) && !SKIP_IDS.has(c.id)) {
            var block = BLOCK.has(t);
            if (block && !lastSpace) {
              push(' ');
              lastSpace = true;
            }
            walk(c);
            if (block && !lastSpace) {
              push(' ');
              lastSpace = true;
            }
          }
        }
      }
    }
    walk(root);
    return { text: parts.join(''), entries: entries };
  }

  // stream range [a, b) covered by a DOM range, or null
  function rangeToStream(idx, range) {
    var a = Infinity;
    var b = -1;
    idx.entries.forEach(function (e) {
      if (!range.intersectsNode(e.n)) {
        return;
      }
      if (e.math) {
        a = Math.min(a, e.s);
        b = Math.max(b, e.s + 1);
        return;
      }
      var s0 = 0;
      var e0 = e.n.data.length;
      if (e.n === range.startContainer) {
        s0 = range.startOffset;
      }
      if (e.n === range.endContainer) {
        e0 = range.endOffset;
      }
      for (var j = 0; j < e.map.length; j++) {
        if (e.map[j] >= s0 && e.map[j] < e0) {
          a = Math.min(a, e.s + j);
          b = Math.max(b, e.s + j + 1);
        }
      }
    });
    if (b < 0) {
      return null;
    }
    while (a < b && idx.text[a] === ' ') {
      a++;
    }
    while (b > a && idx.text[b - 1] === ' ') {
      b--;
    }
    return b > a ? [a, b] : null;
  }

  // where a stored highlight sits in the current text: best match of quote + context, or null
  function locate(idx, h) {
    var text = idx.text;
    var best = null;
    var bestScore = -1;
    var from = 0;
    var tries = 0;
    while (tries < 2000) {
      var i = text.indexOf(h.quote, from);
      if (i < 0) {
        break;
      }
      var score = 0;
      var p = h.prefix || '';
      while (score < p.length && text[i - 1 - score] === p[p.length - 1 - score]) {
        score++;
      }
      var sfx = h.suffix || '';
      var k = 0;
      while (k < sfx.length && text[i + h.quote.length + k] === sfx[k]) {
        k++;
      }
      score += k;
      if (score > bestScore) {
        bestScore = score;
        best = [i, i + h.quote.length];
      }
      from = i + 1;
      tries++;
    }
    return best;
  }

  // wrap stream range [a, b) of the current page in <mark class="hl" data-hl=id>
  function wrap(a, b, id, note) {
    var idx = buildIndex();
    idx.entries.forEach(function (e) {
      if (e.math) {
        if (e.s >= a && e.s < b) {
          var ids = (e.n.dataset.hl || '').split(' ').filter(Boolean);
          if (ids.indexOf(id) < 0) {
            ids.push(id);
          }
          e.n.dataset.hl = ids.join(' ');
          e.n.classList.add('hl-m');
        }
        return;
      }
      var j0 = Math.max(a - e.s, 0);
      var j1 = Math.min(b - e.s, e.map.length);
      if (j0 >= j1) {
        return;
      }
      var rs = e.map[j0];
      var re = e.map[j1 - 1] + 1;
      var n = e.n;
      if (!n.data.slice(rs, re).trim()) {
        return;
      }
      if (n.parentNode && NO_WRAP_PARENT.has(n.parentNode.localName)) {
        return;
      }
      if (re < n.data.length) {
        n.splitText(re);
      }
      if (rs > 0) {
        n = n.splitText(rs);
      }
      var m = document.createElement('mark');
      m.className = 'hl' + (note ? ' has-note' : '');
      m.dataset.hl = id;
      if (!document.getElementById('hl-' + id)) {
        m.id = 'hl-' + id;
      }
      if (note) {
        m.title = note;
      }
      n.parentNode.insertBefore(m, n);
      m.appendChild(n);
    });
  }

  function marksOf(id) {
    var out = [];
    root.querySelectorAll('mark.hl').forEach(function (m) {
      if (m.dataset.hl === id) {
        out.push(m);
      }
    });
    return out;
  }

  function mathOf(id) {
    var out = [];
    root.querySelectorAll('mjx-container.hl-m').forEach(function (c) {
      if ((c.dataset.hl || '').split(' ').indexOf(id) >= 0) {
        out.push(c);
      }
    });
    return out;
  }

  function unwrap(id) {
    marksOf(id).forEach(function (m) {
      var parent = m.parentNode;
      while (m.firstChild) {
        parent.insertBefore(m.firstChild, m);
      }
      parent.removeChild(m);
      parent.normalize();
    });
    mathOf(id).forEach(function (c) {
      var ids = c.dataset.hl.split(' ').filter(function (x) { return x && x !== id; });
      c.dataset.hl = ids.join(' ');
      if (!ids.length) {
        c.classList.remove('hl-m');
      }
    });
  }

  function setNoteOnMarks(id, note) {
    marksOf(id).forEach(function (m) {
      m.classList.toggle('has-note', !!note);
      if (note) {
        m.title = note;
      } else {
        m.removeAttribute('title');
      }
    });
  }

  // section heading the highlight is in, for the list
  function sectionOf(node) {
    var el = node.nodeType === 1 ? node : node.parentElement;
    if (!el) {
      return { id: '', label: '' };
    }
    var box = el.closest('article[id], section[id]') || el.closest('article, section');
    if (!box) {
      // no sections: the last heading before the text
      var last = null;
      root.querySelectorAll('h1, h2, h3, h4').forEach(function (h) {
        if (h.compareDocumentPosition(el) & Node.DOCUMENT_POSITION_FOLLOWING) {
          last = h;
        }
      });
      return { id: last && last.id ? last.id : '', label: last ? last.textContent.replace(/\s+/g, ' ').trim().slice(0, 90) : '' };
    }
    var head = box.querySelector('.step-head .label, h1, h2, h3, h4');
    var label = head ? head.textContent.replace(/\s+/g, ' ').trim() : '';
    if (box.localName === 'article') {
      var sec = box.closest('section');
      var h2 = sec ? sec.querySelector('h2') : null;
      if (h2) {
        label = h2.textContent.replace(/\s+/g, ' ').trim() + ' · ' + label;
      }
    }
    return { id: box.id || '', label: label.slice(0, 90) };
  }

  // ---------- applying the stored set to the page ----------
  function place(id, h) {
    var idx = buildIndex();
    var pos = locate(idx, h);
    if (!pos) {
      placed.set(id, false);
      return;
    }
    wrap(pos[0], pos[1], id, h.note);
    placed.set(id, true);
  }

  // make the page show exactly the highlights in `next` (Map id -> h)
  function sync(next) {
    hls.forEach(function (h, id) {
      if (!next.has(id)) {
        unwrap(id);
        placed.delete(id);
      }
    });
    next.forEach(function (h, id) {
      var old = hls.get(id);
      if (!old) {
        place(id, h);
      } else if (old.quote !== h.quote || old.prefix !== h.prefix) {
        unwrap(id);
        place(id, h);
      } else if ((old.note || '') !== (h.note || '')) {
        setNoteOnMarks(id, h.note);
      }
    });
    hls = next;
    renderFab();
    renderList();
  }

  function validDoc(id, d) {
    return /^[A-Za-z0-9_-]{1,64}$/.test(id) && d && typeof d.quote === 'string' && d.quote.length > 0;
  }

  // ---------- storage ----------
  function readLocal() {
    var next = new Map();
    try {
      var obj = JSON.parse(localStorage.getItem(LOCAL_KEY) || '{}');
      Object.keys(obj).forEach(function (id) {
        if (validDoc(id, obj[id])) {
          next.set(id, obj[id]);
        }
      });
    } catch (e) {
      // no localStorage in this view: start empty
    }
    return next;
  }

  function writeLocal(map) {
    var obj = {};
    map.forEach(function (h, id) {
      obj[id] = h;
    });
    try {
      localStorage.setItem(LOCAL_KEY, JSON.stringify(obj));
      return true;
    } catch (e) {
      return false;
    }
  }

  function useLocal(why) {
    if (unsub) {
      unsub();
      unsub = null;
    }
    mode = 'local';
    statusText = why;
    var mine = new Map(hls);
    var stored = readLocal();
    stored.forEach(function (h, id) {
      mine.set(id, h);
    });
    sync(mine);
    writeLocal(mine);
  }

  function save(id, h) {
    var next = new Map(hls);
    next.set(id, h);
    if (mode === 'local') {
      sync(next);
      if (!writeLocal(next)) {
        statusText = 'This browser does not allow saving: highlights last until the page is closed.';
        renderList();
      }
      return;
    }
    sync(next);
    dbCol.doc(id).set(h).catch(function (e) {
      if (e && e.code === 'invalid_argument') {
        useLocal('Your access to this page is view-only, so highlights are saved in this browser only.');
      } else {
        statusText = 'Could not save the last change (' + (e && e.code ? e.code : 'error') + '). Try again.';
        renderList();
      }
    });
  }

  function removeHl(id) {
    var next = new Map(hls);
    next.delete(id);
    sync(next);
    if (mode === 'local') {
      writeLocal(next);
      return;
    }
    dbCol.doc(id).delete().catch(function (e) {
      statusText = 'Could not delete (' + (e && e.code ? e.code : 'error') + '). Try again.';
      renderList();
    });
  }

  function withTimeout(p, ms) {
    return Promise.race([p, new Promise(function (res) { setTimeout(function () { res(null); }, ms); })]);
  }

  async function connect() {
    var c = window.claude;
    if (!c || !c.use) {
      useLocal('Saved in this browser only (the page is not open in Claude).');
      return;
    }
    var db = await withTimeout(c.use('db'), 20000);
    var user = db ? await withTimeout(c.use('user'), 10000) : null;
    var uid = user ? await withTimeout(user.id(), 10000) : null;
    if (!db || !uid) {
      useLocal('Saved in this browser only (sign in to Claude to keep them on every device).');
      return;
    }
    dbCol = db.collection('data/users/' + uid + '/lists/highlights');
    mode = 'db';
    statusText = 'Loading saved highlights…';
    renderList();
    var timer = setTimeout(function () {
      statusText = "Can't reach your saved highlights yet; new ones are kept and saved when the connection returns.";
      renderList();
    }, 10000);
    unsub = dbCol.onSnapshot(function (snap) {
      if (!snap.metadata.fromCache) {
        clearTimeout(timer);
        statusText = 'Saved to your Claude account: private to you, on every device.';
      }
      var next = new Map();
      snap.docs.forEach(function (d) {
        var data = d.data();
        if (validDoc(d.id, data)) {
          next.set(d.id, data);
        }
      });
      sync(next);
    }, function (e) {
      clearTimeout(timer);
      useLocal('Saved in this browser only (the account store is unavailable: ' + (e && e.code ? e.code : 'error') + ').');
    });
  }

  // ---------- UI: selection bar ----------
  var bar = document.createElement('div');
  bar.id = 'hl-bar';
  bar.className = 'hl-ui';
  bar.setAttribute('role', 'toolbar');
  bar.setAttribute('aria-label', 'Highlight selection');
  bar.innerHTML = '<button type="button" class="primary" data-act="hl">Highlight</button>';
  document.body.appendChild(bar);

  var pop = document.createElement('div');
  pop.id = 'hl-pop';
  pop.className = 'hl-ui';
  pop.setAttribute('role', 'dialog');
  pop.setAttribute('aria-label', 'Highlight note');
  pop.innerHTML = '<div class="q"></div>' +
    '<textarea id="hl-note" placeholder="Your note (optional)" aria-label="Note"></textarea>' +
    '<div class="row"><button type="button" class="primary" data-act="save">Save note</button>' +
    '<button type="button" data-act="del" title="Remove this highlight and its note">Remove</button>' +
    '<button type="button" data-act="close">Close</button></div>';
  document.body.appendChild(pop);
  var popId = null;

  var fab = document.createElement('button');
  fab.id = 'hl-fab';
  fab.type = 'button';
  fab.className = 'hl-ui';
  fab.setAttribute('aria-expanded', 'false');
  fab.setAttribute('aria-controls', 'hl-panel');
  document.body.appendChild(fab);

  var panel = document.createElement('div');
  panel.id = 'hl-panel';
  panel.className = 'hl-ui';
  panel.setAttribute('role', 'region');
  panel.setAttribute('aria-label', 'My highlights');
  panel.innerHTML = '<h2>My highlights</h2><div class="hl-status"></div>' +
    '<div class="row"><button type="button" data-act="notes"></button>' +
    '<button type="button" data-act="copy">Copy all as text</button>' +
    '<button type="button" data-act="hide">Close</button></div><ul id="hl-list" class="hl-list"></ul>';
  document.body.appendChild(panel);

  var pending = null;   // {a, b, sec} of the current selection

  function hideBar() {
    bar.style.display = 'none';
    pending = null;
  }

  function showBarFor(range) {
    var rect = range.getBoundingClientRect();
    if (!rect || (rect.width === 0 && rect.height === 0)) {
      hideBar();
      return;
    }
    bar.style.display = 'flex';
    // always below the selection: claude.ai shows its own Comment button above it
    var top = rect.bottom + window.scrollY + 10;
    var left = rect.left + window.scrollX + rect.width / 2 - bar.offsetWidth / 2;
    left = Math.max(window.scrollX + 8, Math.min(left, window.scrollX + document.documentElement.clientWidth - bar.offsetWidth - 8));
    bar.style.top = top + 'px';
    bar.style.left = left + 'px';
  }

  var selTimer = null;
  function onSelection() {
    clearTimeout(selTimer);
    var now = window.getSelection();
    if (!now || now.isCollapsed) {
      hideBar();   // selection cleared: hide at once, no delay
      return;
    }
    selTimer = setTimeout(function () {
      if (mode === 'loading') {
        return;
      }
      var sel = window.getSelection();
      if (!sel || sel.isCollapsed || !sel.rangeCount) {
        hideBar();
        return;
      }
      var range = sel.getRangeAt(0);
      if (!root.contains(range.commonAncestorContainer)) {
        hideBar();
        return;
      }
      var idx = buildIndex();
      var ab = rangeToStream(idx, range);
      if (!ab) {
        hideBar();
        return;
      }
      pending = { a: ab[0], b: ab[1], text: idx.text, sec: sectionOf(range.startContainer) };
      showBarFor(range);
    }, 220);
  }
  document.addEventListener('selectionchange', onSelection);
  // a press anywhere outside the bar hides it immediately
  document.addEventListener('pointerdown', function (e) {
    if (bar.style.display !== 'none' && !bar.contains(e.target)) {
      clearTimeout(selTimer);
      hideBar();
    }
  }, true);

  function newId() {
    return 'h' + Date.now().toString(36) + Math.random().toString(36).slice(2, 8);
  }

  function createFromPending() {
    if (!pending) {
      return;
    }
    var t = pending.text;
    var id = newId();
    var now = Date.now();
    var h = {
      quote: t.slice(pending.a, pending.b),
      prefix: t.slice(Math.max(0, pending.a - CTX), pending.a),
      suffix: t.slice(pending.b, pending.b + CTX),
      note: '',
      sec: pending.sec.id,
      secLabel: pending.sec.label,
      created: now,
      updated: now
    };
    hideBar();
    var sel = window.getSelection();
    if (sel) {
      sel.removeAllRanges();
    }
    save(id, h);
  }

  bar.addEventListener('pointerdown', function (e) {
    e.preventDefault();   // keep the text selection while the button is pressed
  });
  bar.addEventListener('click', function (e) {
    var b = e.target.closest('button');
    if (!b) {
      return;
    }
    createFromPending();
  });

  // ---------- UI: note popover ----------
  function openPop(id) {
    var h = hls.get(id);
    if (!h) {
      return;
    }
    popId = id;
    pop.querySelector('.q').textContent = '“' + h.quote.replace(/\uFFFC/g, '[math]') + '”';
    var ta = pop.querySelector('textarea');
    ta.value = h.note || '';
    pop.style.display = 'grid';
    fitNote(ta);
    var anchor = marksOf(id)[0] || mathOf(id)[0];
    var top = window.scrollY + 80;
    var left = window.scrollX + 16;
    if (anchor) {
      var r = anchor.getBoundingClientRect();
      top = r.bottom + window.scrollY + 8;
      left = r.left + window.scrollX;
    }
    left = Math.max(window.scrollX + 8, Math.min(left, window.scrollX + document.documentElement.clientWidth - pop.offsetWidth - 8));
    pop.style.top = top + 'px';
    pop.style.left = left + 'px';
    ta.focus({ preventScroll: true });
  }

  function closePop() {
    pop.style.display = 'none';
    popId = null;
  }

  // the note box grows with its text, from the CSS min-height (empty) up to max-height, then scrolls
  function fitNote(ta) {
    ta.style.height = 'auto';
    var max = parseFloat(getComputedStyle(ta).maxHeight) || Infinity;
    var h = ta.scrollHeight + ta.offsetHeight - ta.clientHeight;
    ta.style.height = Math.min(h, max) + 'px';
    ta.style.overflowY = h > max ? 'auto' : 'hidden';
  }
  pop.querySelector('textarea').addEventListener('input', function (e) {
    fitNote(e.target);
  });

  // Ctrl+Enter (Cmd+Enter on a Mac) in the note box saves the note
  var isMac = /Mac|iPhone|iPad/.test(navigator.platform || navigator.userAgent || '');
  var saveBtn = pop.querySelector('[data-act=save]');
  saveBtn.textContent = isMac ? 'Save note (⌘↵)' : 'Save note (Ctrl+Enter)';
  saveBtn.title = isMac ? 'Cmd+Enter' : 'Ctrl+Enter';
  pop.querySelector('textarea').addEventListener('keydown', function (e) {
    if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) {
      e.preventDefault();
      saveBtn.click();
    }
  });

  pop.addEventListener('click', function (e) {
    var b = e.target.closest('button');
    if (!b || !popId) {
      return;
    }
    var id = popId;
    if (b.dataset.act === 'save') {
      var h = Object.assign({}, hls.get(id));
      var note = pop.querySelector('textarea').value.trim().slice(0, 4000);
      if ((h.note || '') !== note) {
        h.note = note;
        h.updated = Date.now();
        save(id, h);
      }
      closePop();
    } else if (b.dataset.act === 'del') {
      closePop();
      removeHl(id);
    } else {
      closePop();
    }
  });

  document.addEventListener('keydown', function (e) {
    if (e.key !== 'Escape') {
      return;
    }
    if (pop.style.display !== 'none' && popId) {
      closePop();
    } else if (bar.style.display !== 'none') {
      hideBar();
    } else if (panel.style.display !== 'none') {
      togglePanel(false);
    }
  });

  // click on a highlight (outside links) opens its note
  root.addEventListener('click', function (e) {
    var sel = window.getSelection();
    if (sel && !sel.isCollapsed) {
      return;
    }
    if (e.target.closest('a, button')) {
      return;
    }
    var m = e.target.closest('mark.hl');
    var id = m ? m.dataset.hl : null;
    if (!id) {
      var c = e.target.closest('mjx-container.hl-m');
      id = c ? c.dataset.hl.split(' ')[0] : null;
    }
    if (id && hls.has(id)) {
      openPop(id);
    }
  });

  document.addEventListener('pointerdown', function (e) {
    if (pop.style.display !== 'none' && !pop.contains(e.target) && !e.target.closest('mark.hl, mjx-container.hl-m')) {
      closePop();
    }
  });

  // ---------- UI: panel ----------
  function renderFab() {
    fab.textContent = hls.size ? 'Highlights · ' + hls.size : 'Highlights';
  }

  function ordered() {
    var arr = [];
    hls.forEach(function (h, id) {
      arr.push({ id: id, h: h, el: marksOf(id)[0] || mathOf(id)[0] || null });
    });
    arr.sort(function (x, y) {
      if (x.el && y.el) {
        return x.el.compareDocumentPosition(y.el) & Node.DOCUMENT_POSITION_FOLLOWING ? -1 : 1;
      }
      if (x.el) {
        return -1;
      }
      if (y.el) {
        return 1;
      }
      return x.h.created - y.h.created;
    });
    return arr;
  }

  // one list entry: section (link), quote (link to the highlight), note, buttons
  function buildItem(x) {
    var li = document.createElement('li');
    if (x.h.note) {
      li.className = 'has-note';
    }
    var sec = document.createElement(x.h.sec && /^[A-Za-z0-9_-]+$/.test(x.h.sec) ? 'a' : 'div');
    sec.className = 'sec';
    sec.textContent = x.h.secLabel || '';
    if (sec.localName === 'a') {
      sec.href = '#' + x.h.sec;
    }
    var q = document.createElement(x.el ? 'a' : 'div');
    q.className = 'q';
    var qt = x.h.quote.replace(/\uFFFC/g, '[math]');
    q.textContent = qt.length > 220 ? qt.slice(0, 220) + '…' : qt;
    if (x.el) {
      q.href = '#hl-' + x.id;
      q.addEventListener('click', function (e) {
        e.preventDefault();
        goTo(x.id, x.h);
      });
    }
    li.appendChild(sec);
    li.appendChild(q);
    if (x.h.note) {
      var n = document.createElement('div');
      n.className = 'note';
      n.textContent = x.h.note;
      li.appendChild(n);
    }
    if (!x.el) {
      var lost = document.createElement('div');
      lost.className = 'lost';
      lost.textContent = 'Not found on the page any more (the text was changed).';
      li.appendChild(lost);
    }
    var row = document.createElement('div');
    row.className = 'row';
    var ed = document.createElement('button');
    ed.type = 'button';
    ed.textContent = x.h.note ? 'Edit note' : 'Add note';
    ed.disabled = !x.el;
    ed.addEventListener('click', function () {
      goTo(x.id, x.h);
      openPop(x.id);
    });
    var del = document.createElement('button');
    del.type = 'button';
    del.textContent = 'Remove';
    del.addEventListener('click', function () {
      removeHl(x.id);
    });
    row.appendChild(ed);
    row.appendChild(del);
    li.appendChild(row);
    return li;
  }

  function fillList(ul, arr) {
    ul.textContent = '';
    if (!arr.length) {
      var li0 = document.createElement('li');
      li0.className = 'empty';
      li0.textContent = 'No highlights yet. Select text on the page, then choose Highlight. Click a highlight to add a note.';
      ul.appendChild(li0);
      return;
    }
    arr.forEach(function (x) {
      ul.appendChild(buildItem(x));
    });
  }

  // the floating panel (when open) and the "My highlights" section of the page
  function renderList() {
    document.querySelectorAll('.hl-status').forEach(function (el) {
      el.textContent = statusText;
    });
    var arr = ordered();
    var pageList = document.getElementById('hl-list-page');
    if (pageList) {
      fillList(pageList, arr);
    }
    if (panel.style.display === 'grid') {
      fillList(panel.querySelector('#hl-list'), arr);
    }
  }

  function goTo(id, h) {
    var el = marksOf(id)[0] || mathOf(id)[0];
    if (!el && h.sec) {
      el = document.getElementById(h.sec);
    }
    if (!el) {
      return;
    }
    el.scrollIntoView({ block: 'center', behavior: 'instant' });
    var all = marksOf(id).concat(mathOf(id));
    all.forEach(function (m) {
      m.classList.add('hl-flash');
    });
    setTimeout(function () {
      all.forEach(function (m) {
        m.classList.remove('hl-flash');
      });
    }, 1600);
  }

  function togglePanel(open) {
    panel.style.display = open ? 'grid' : 'none';
    fab.setAttribute('aria-expanded', open ? 'true' : 'false');
    if (open) {
      renderList();
    }
  }

  fab.addEventListener('click', function () {
    togglePanel(panel.style.display !== 'grid');
  });

  // a press outside the panel closes it (the button that opens it, the note box and the selection bar count
  // as inside)
  document.addEventListener('pointerdown', function (e) {
    if (panel.style.display !== 'grid') {
      return;
    }
    if (panel.contains(e.target) || fab.contains(e.target) || pop.contains(e.target) || bar.contains(e.target)) {
      return;
    }
    togglePanel(false);
  });

  // notes shown or hidden in both lists (panel and page section); remembered in this browser
  var NOTES_KEY = LOCAL_KEY + ':notes-shown';
  var notesShown = true;
  try {
    notesShown = localStorage.getItem(NOTES_KEY) !== '0';
  } catch (err) {
    notesShown = true;
  }
  function applyNotesShown() {
    [panel, document.getElementById('highlights')].forEach(function (box) {
      if (!box) {
        return;
      }
      box.classList.toggle('hide-notes', !notesShown);
      box.querySelectorAll('button[data-act=notes]').forEach(function (b) {
        b.textContent = notesShown ? 'Hide notes' : 'Show notes';
        b.setAttribute('aria-pressed', notesShown ? 'false' : 'true');
      });
    });
  }

  function onListButton(e) {
    var b = e.target.closest('button[data-act]');
    if (!b) {
      return;
    }
    if (b.dataset.act === 'hide') {
      togglePanel(false);
      return;
    }
    if (b.dataset.act === 'notes') {
      notesShown = !notesShown;
      try {
        localStorage.setItem(NOTES_KEY, notesShown ? '1' : '0');
      } catch (err) {
        // not remembered in this view
      }
      applyNotesShown();
      return;
    }
    if (b.dataset.act !== 'copy') {
      return;
    }
    var lines = [TITLE + ': my highlights', ''];
    ordered().forEach(function (x) {
      if (x.h.secLabel) {
        lines.push('[' + x.h.secLabel + ']');
      }
      lines.push('"' + x.h.quote.replace(/\uFFFC/g, '[math]') + '"');
      if (x.h.note) {
        lines.push('Note: ' + x.h.note);
      }
      lines.push('');
    });
    var done = function (ok) {
      b.textContent = ok ? 'Copied' : 'Copy failed';
      setTimeout(function () {
        b.textContent = 'Copy all as text';
      }, 1500);
    };
    try {
      navigator.clipboard.writeText(lines.join('\n')).then(function () { done(true); }, function () { done(false); });
    } catch (err) {
      done(false);
    }
  }
  panel.addEventListener('click', onListButton);
  var pageSec = document.getElementById('highlights');
  if (pageSec) {
    pageSec.addEventListener('click', onListButton);
    var secRow = pageSec.querySelector('.row');
    if (secRow && !secRow.querySelector('[data-act=notes]')) {
      var nb = document.createElement('button');
      nb.type = 'button';
      nb.dataset.act = 'notes';
      secRow.insertBefore(nb, secRow.firstChild);
    }
  }
  applyNotesShown();

  renderFab();
  togglePanel(false);
  renderList();

  // start after MathJax has typeset the page, so the text index sees the final formulas
  var mj = window.MathJax && window.MathJax.startup && window.MathJax.startup.promise;
  Promise.resolve(mj).catch(function () {}).then(connect).catch(function () {
    useLocal('Saved in this browser only.');
  });
})();
