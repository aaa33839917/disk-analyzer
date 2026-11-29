// 由 native/make_header.py 从 ../index.html 生成，请勿手改。
// 重新生成: python3 native/make_header.py
#ifndef INDEX_HTML_H
#define INDEX_HTML_H

static const char INDEX_HTML[] = R"HTMLRAW(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Disk Analyzer</title>
<link rel="icon" href="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='%2358a6ff' stroke-width='2'><ellipse cx='12' cy='5' rx='9' ry='3'/><path d='M21 12c0 1.66-4 3-9 3s-9-1.34-9-3'/><path d='M3 5v14c0 1.66 4 3 9 3s9-1.34 9-3V5'/></svg>">
<style>
*{margin:0;padding:0;box-sizing:border-box}
:root{
  --bg:#0d1117;--surface:#161b22;--surface2:#1c2128;--border:#30363d;
  --text:#e6edf3;--muted:#7d8590;--accent:#58a6ff;--success:#3fb950;
  --warning:#d29922;--danger:#f85149;--radius:6px;
}
body{
  background:var(--bg);color:var(--text);
  font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",Arial,"PingFang SC","Microsoft YaHei",sans-serif;
  font-size:14px;height:100vh;overflow:hidden;
  display:flex;flex-direction:column;
}

/* Header */
.header{
  padding:10px 20px;background:var(--surface);
  border-bottom:1px solid var(--border);
  display:flex;align-items:center;justify-content:space-between;gap:16px;flex-wrap:wrap;
}
.header-left{display:flex;align-items:center;gap:10px;min-width:0}
.header-left svg.logo{width:22px;height:22px;color:var(--accent);flex-shrink:0}
.header h1{font-size:15px;font-weight:600;white-space:nowrap}
.chip{
  background:var(--surface2);border:1px solid var(--border);color:var(--muted);
  border-radius:999px;padding:3px 10px;font-family:inherit;font-size:12px;
  cursor:pointer;flex-shrink:0;
}
.chip:hover{color:var(--text);border-color:var(--accent)}
.chip.active{color:var(--text);border-color:var(--accent)}
.path-bar{display:flex;gap:8px;align-items:center;flex:1;min-width:0;justify-content:flex-end}
.path-bar input{
  background:var(--surface2);border:1px solid var(--border);
  border-radius:var(--radius);color:var(--text);
  padding:6px 12px;font-family:inherit;font-size:13px;width:320px;max-width:100%;min-width:0;
}
.path-bar input:focus{outline:none;border-color:var(--accent)}
.path-bar button{
  background:var(--accent);color:#fff;border:none;flex-shrink:0;
  border-radius:var(--radius);padding:6px 18px;
  font-family:inherit;font-size:13px;cursor:pointer;font-weight:500;
}
.path-bar button:hover{background:#4493f8}

/* Disk bars */
.disk-section{padding:7px 20px;background:var(--surface);border-bottom:1px solid var(--border);display:flex;gap:16px;flex-wrap:wrap}
.disk-section.collapsed{display:none}
.disk-item{display:flex;align-items:center;gap:8px;font-size:11px;color:var(--muted)}
.disk-item.clickable{cursor:pointer}
.disk-item.clickable:hover{color:var(--text)}
.disk-bar{width:100px;height:6px;border-radius:3px;background:var(--border);overflow:hidden;flex-shrink:0}
.disk-fill{height:100%;border-radius:3px;transition:width 0.3s}

/* Breadcrumb */
.breadcrumb{
  padding:7px 20px;background:var(--surface);
  border-bottom:1px solid var(--border);
  display:flex;align-items:center;gap:2px;font-size:13px;flex-wrap:wrap;
}
.up-btn{
  background:var(--surface2);border:1px solid var(--border);
  border-radius:var(--radius);color:var(--muted);
  padding:3px 10px;cursor:pointer;font-size:12px;
  font-family:inherit;margin-right:8px;
}
.up-btn:hover{color:var(--text);border-color:var(--accent)}
.bc-link{
  color:var(--muted);text-decoration:none;padding:2px 5px;
  border-radius:4px;cursor:pointer;
}
.bc-link:hover{color:var(--text);background:var(--surface2)}
.bc-sep{color:var(--muted);opacity:0.4}
.bc-current{color:var(--text);padding:2px 5px;font-weight:500;word-break:break-all}

/* Summary */
.summary{
  padding:7px 20px;background:var(--surface);
  border-bottom:1px solid var(--border);
  display:flex;gap:20px;font-size:12px;color:var(--muted);flex-wrap:wrap;
}
.summary strong{color:var(--text);font-weight:600}
.summary .warn strong{color:var(--warning)}

/* Main */
.main{flex:1;display:flex;overflow:hidden;min-height:0}

/* Treemap */
.tm-wrap{flex:1;position:relative;overflow:hidden;min-width:0}
.tm-wrap svg{width:100%;height:100%;display:block}
.tm-rect{cursor:pointer;transition:opacity 0.15s;animation:fadeIn 0.25s ease-out}
.tm-rect:hover{opacity:0.82}
.tm-label{pointer-events:none;font-size:11px;fill:rgba(255,255,255,0.92);font-weight:600}
.tm-size{pointer-events:none;font-size:10px;fill:rgba(255,255,255,0.55);font-family:"SF Mono",Consolas,monospace}
@keyframes fadeIn{from{opacity:0}to{opacity:1}}

/* File list */
.file-list{
  width:360px;background:var(--surface);
  border-left:1px solid var(--border);overflow-y:auto;flex-shrink:0;
}
.fl-head{
  padding:9px 16px;border-bottom:1px solid var(--border);
  font-size:11px;text-transform:uppercase;letter-spacing:0.6px;
  color:var(--muted);font-weight:600;
  display:flex;justify-content:space-between;
  position:sticky;top:0;background:var(--surface);z-index:2;
}
.fl-item{
  padding:7px 16px;display:flex;align-items:center;gap:10px;
  border-bottom:1px solid rgba(48,54,61,0.5);
  transition:background 0.12s;
}
.fl-item.clickable{cursor:pointer}
.fl-item.clickable:hover{background:var(--surface2)}
.fl-item .ic{width:16px;height:16px;flex-shrink:0;color:var(--muted)}
.fl-item.dir .ic{color:var(--accent)}
.fl-item.link .ic{color:var(--warning)}
.fl-item.denied .nm{opacity:0.6}
.fl-item .nm{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:13px}
.fl-item .sz{font-family:"SF Mono",Consolas,monospace;font-size:12px;color:var(--muted);white-space:nowrap}
.fl-item .pc{font-family:"SF Mono",Consolas,monospace;font-size:11px;color:var(--muted);width:42px;text-align:right}

/* Loading & Error */
.center-msg{
  position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);
  text-align:center;color:var(--muted);padding:0 20px;max-width:90%;width:520px;
}
.spinner{
  width:32px;height:32px;border:3px solid var(--border);
  border-top-color:var(--accent);border-radius:50%;
  animation:spin 0.8s linear infinite;margin:0 auto 12px;
}
@keyframes spin{to{transform:rotate(360deg)}}
.center-msg.error{color:var(--danger)}
.center-msg .pg-title{margin-bottom:6px;word-break:break-all}
.center-msg .pg-stats{font-family:"SF Mono",Consolas,monospace;font-size:12px;margin-bottom:6px}
.center-msg .pg-path{
  font-family:"SF Mono",Consolas,monospace;font-size:11px;opacity:0.7;
  margin-bottom:14px;word-break:break-all;max-height:3em;overflow:hidden;
}
.cancel-btn{
  background:var(--surface2);border:1px solid var(--border);color:var(--muted);
  border-radius:var(--radius);padding:5px 14px;font-family:inherit;font-size:12px;cursor:pointer;
}
.cancel-btn:hover{color:var(--text);border-color:var(--danger)}

/* Tooltip */
.tooltip{
  position:fixed;background:var(--surface2);
  border:1px solid var(--border);border-radius:var(--radius);
  padding:8px 12px;font-size:12px;pointer-events:none;
  z-index:1000;box-shadow:0 4px 14px rgba(0,0,0,0.5);display:none;
  max-width:300px;
}
.tooltip .tt-name{color:var(--text);font-weight:600;margin-bottom:3px;word-break:break-all}
.tooltip .tt-info{color:var(--muted);font-family:"SF Mono",Consolas,monospace;font-size:11px}

/* Scrollbar */
::-webkit-scrollbar{width:8px;height:8px}
::-webkit-scrollbar-track{background:var(--bg)}
::-webkit-scrollbar-thumb{background:var(--border);border-radius:4px}
::-webkit-scrollbar-thumb:hover{background:var(--muted)}

/* ---- 窄屏：上下布局，磁盘条默认折叠 ---- */
@media (max-width:880px){
  body{height:auto;min-height:100vh;overflow:auto}
  .header{padding:8px 12px;gap:8px}
  .header-left{flex:1 1 auto}
  .path-bar{flex:1 1 100%;justify-content:stretch}
  .path-bar input{width:auto;flex:1}
  .path-bar button{padding:6px 14px}
  .disk-section{padding:6px 12px;gap:12px}
  .breadcrumb,.summary{padding:6px 12px;gap:10px}
  .main{flex-direction:column;flex:1 1 auto;min-height:0;overflow:visible}
  .tm-wrap{flex:none;height:46vh;min-height:240px}
  /* 窄屏下整页滚动，避免文件列表内部再套一层滚动条 */
  .file-list{width:100%;border-left:none;border-top:1px solid var(--border);max-height:none;overflow:visible}
  .disk-bar{width:70px}
}
</style>
</head>
<body>

<div class="header">
  <div class="header-left">
    <svg class="logo" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
      <ellipse cx="12" cy="5" rx="9" ry="3"/>
      <path d="M21 12c0 1.66-4 3-9 3s-9-1.34-9-3"/>
      <path d="M3 5v14c0 1.66 4 3 9 3s9-1.34 9-3V5"/>
    </svg>
    <h1>Disk Analyzer</h1>
    <button class="chip active" id="diskToggle" title="显示/隐藏磁盘容量条">磁盘</button>
    <button class="chip" id="rescanBtn" title="重新扫描当前目录">重扫</button>
  </div>
  <div class="path-bar">
    <input type="text" id="pathInput" autocomplete="off" spellcheck="false" />
    <button id="scanBtn">Scan</button>
  </div>
</div>

<div class="disk-section" id="diskSection"></div>
<div class="breadcrumb" id="breadcrumb"></div>
<div class="summary" id="summary"></div>

<div class="main">
  <div class="tm-wrap" id="tmWrap">
    <div class="center-msg" id="centerMsg">
      <div class="spinner"></div>
      <div>Loading...</div>
    </div>
  </div>
  <div class="file-list">
    <div class="fl-head"><span>Name</span><span>Size / %</span></div>
    <div id="flBody"></div>
  </div>
</div>

<div class="tooltip" id="tooltip"></div>

<script>
/* ============================================================
 * 同一份前端同时服务两种宿主：
 *   1) Python 服务端（server.py）—— 浏览器里走 fetch + /api/scan
 *   2) Windows 原生版（native/，WebView2）—— 走 chrome.webview 消息桥
 * ============================================================ */
var WV = window.chrome && window.chrome.webview ? window.chrome.webview : null;
var NATIVE = !!WV;
var SEP = NATIVE ? '\\' : '/';
var LIST_CAP = 2000;

var TOKEN = (function() {
  try { return new URLSearchParams(window.location.search).get('token') || ''; }
  catch (e) { return ''; }
})();
function apiUrl(path) {
  return path + (TOKEN ? (path.indexOf('?') >= 0 ? '&' : '?') + 'token=' + encodeURIComponent(TOKEN) : '');
}

var currentPath = NATIVE ? 'C:\\' : '/';
var currentData = null;
var currentAbort = null;
var requestSeq = 0;
var scanning = false;
var scanStartTime = 0;
var scanTimer = null;

/* ---- Utils ---- */
function fmtSize(b) {
  if (!b || b === 0) return '0 B';
  var u = ['B','KB','MB','GB','TB','PB'];
  var i = Math.floor(Math.log(b) / Math.log(1024));
  if (i >= u.length) i = u.length - 1;
  var v = b / Math.pow(1024, i);
  return (i === 0 ? Math.round(v) : v.toFixed(1)) + ' ' + u[i];
}
function fmtInt(n) {
  return (n || 0).toLocaleString('zh-CN');
}

function getColor(ratio) {
  var stops = [
    [0, [30,58,95]], [0.25, [59,130,246]], [0.5, [139,92,246]],
    [0.75, [236,72,153]], [1, [249,115,22]]
  ];
  for (var i = 0; i < stops.length - 1; i++) {
    if (ratio <= stops[i+1][0]) {
      var t = (ratio - stops[i][0]) / (stops[i+1][0] - stops[i][0]);
      var c1 = stops[i][1], c2 = stops[i+1][1];
      return 'rgb(' + Math.round(c1[0]+(c2[0]-c1[0])*t) + ',' +
             Math.round(c1[1]+(c2[1]-c1[1])*t) + ',' +
             Math.round(c1[2]+(c2[2]-c1[2])*t) + ')';
    }
  }
  return 'rgb(249,115,22)';
}

function escHtml(s) {
  if (typeof s !== 'string') s = String(s);
  return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;')
          .replace(/"/g,'&quot;').replace(/'/g,'&#39;');
}

/* ---- 标签宽度：汉字/全角按 11.2px，ASCII 按 6.3px 估算 ---- */
function charWidth(code) {
  return code < 128 ? 6.3 : 11.2;
}
function textWidth(str) {
  var w = 0;
  for (var i = 0; i < str.length; i++) w += charWidth(str.charCodeAt(i));
  return w;
}
function fitLabel(name, maxWidth) {
  if (textWidth(name) <= maxWidth) return name;
  var out = '', w = 0;
  for (var i = 0; i < name.length; i++) {
    var cw = charWidth(name.charCodeAt(i));
    if (w + cw + 10 > maxWidth) break;
    out += name.charAt(i);
    w += cw;
  }
  return out ? out + '\u2026' : '';
}

/* ---- 路径工具（POSIX / Windows 两套） ---- */
function pathParts(p) { return p.split(/[\\/]/).filter(function(x){return x;}); }

function parentOf(p) {
  if (!p) return null;
  if (NATIVE) {
    var t = p.replace(/\\+$/, '');
    if (/^[A-Za-z]:$/.test(t)) return null;          // 已在盘符根
    var i = t.lastIndexOf('\\');
    if (i < 0) return null;
    if (i === 2) return t.slice(0, 3);               // C:\a -> C:\
    return t.slice(0, i);
  }
  if (p === '/') return null;
  var parts = pathParts(p);
  parts.pop();
  return parts.length ? '/' + parts.join('/') : '/';
}

function isAbsPath(p) {
  if (NATIVE) return /^[A-Za-z]:\\(.*)?$/.test(p) || /^[A-Za-z]:$/.test(p);
  return p.startsWith('/');
}

/* ============================================================
 * 传输层
 * ============================================================ */
var nativePending = null;

function nativeSend(msg) {
  if (WV) { try { WV.postMessage(msg); } catch (e) {} }
}

function nativeScan(path) {
  return new Promise(function(resolve, reject) {
    nativePending = { path: path, resolve: resolve, reject: reject };
    nativeSend('scan|' + path);
  });
}

if (NATIVE) {
  WV.addEventListener('message', function(e) {
    var d = e.data;
    if (typeof d === 'string') {
      if (!d) return;
      try { d = JSON.parse(d); } catch (err) { return; }
    }
    if (!d || !d.type) return;
    if (d.type === 'progress') { onProgress(d); return; }
    if (d.type === 'disks') { onDisks(d.drives || []); return; }
    if (d.type === 'scan' || d.type === 'scanError') {
      var p = nativePending;
      if (!p) return;                        // 已取消或已处理，丢弃过期结果
      nativePending = null;                  // 宿主保证只回传当前任务的结果
      if (d.type === 'scan') p.resolve(d);
      else p.reject(new Error(d.message || '扫描失败'));
    }
  });
}

function requestScan(path) {
  if (NATIVE) return nativeScan(path);
  return fetch(apiUrl('/api/scan?path=' + encodeURIComponent(path)), { signal: currentAbort.signal })
    .then(function(res) { return res.json(); });
}

/* ---- 数据归一化 ---- */
function normalizeScan(d) {
  var entries = [];
  var src = d.entries || [];
  for (var i = 0; i < src.length; i++) {
    var e = src[i];
    var kind = e.type === 'dir' ? 'dir' : (e.type === 'link' ? 'link' : 'file');
    entries.push({
      name: e.name,
      path: e.path,
      size: e.size || 0,
      type: kind,
      denied: !!e.denied,
      navigable: (e.navigable !== undefined)
        ? !!e.navigable
        : (kind === 'dir' && !e.denied)
    });
  }
  entries.sort(function(a, b){ return b.size - a.size; });

  var secs = d.scan_time;
  if (secs === undefined && d.time !== undefined) secs = parseFloat(d.time) || 0;

  return {
    path: d.path,
    total: d.total || 0,
    entries: entries,
    scan_time: secs || 0,
    treeFiles: d.files,
    treeDirs: d.dirs,
    deniedCount: d.denied
  };
}

function normalizeDisks(list) {
  var out = [];
  for (var i = 0; i < list.length; i++) {
    var f = list[i];
    if (f.letter !== undefined) {           // Windows 原生版
      var tot = f.total || 0;
      out.push({
        mount: f.letter + '\\',
        label: f.letter + (f.label ? ' ' + f.label : ''),
        size: tot,
        used: f.used || 0,
        pct: tot > 0 ? Math.round(f.used / tot * 100) : 0
      });
    } else {                                // Python 版 df 输出
      out.push({
        mount: f.target,
        label: f.target,
        size: f.size || 0,
        used: f.used || 0,
        pct: parseInt(f.pcent, 10) || 0
      });
    }
  }
  return out;
}

/* ---- Squarified Treemap ---- */
function squarify(items, x, y, w, h) {
  var results = [];
  var sorted = items.filter(function(i){return i.size > 0;})
    .sort(function(a,b){return b.size - a.size;});
  if (sorted.length === 0 || w <= 0 || h <= 0) return results;
  var total = 0;
  for (var i = 0; i < sorted.length; i++) total += sorted[i].size;
  if (total === 0) return results;
  var scale = (w * h) / total;
  var scaled = sorted.map(function(i){
    return {name:i.name,size:i.size,path:i.path,type:i.type,
            navigable:i.navigable,denied:i.denied,area:i.size*scale};
  });
  _sqRecurse(scaled, x, y, w, h, results);
  return results;
}

function _sqRecurse(items, x, y, w, h, results) {
  if (items.length === 0 || w <= 0 || h <= 0) return;
  if (items.length === 1) {
    results.push({name:items[0].name,size:items[0].size,path:items[0].path,
                  type:items[0].type,navigable:items[0].navigable,
                  denied:items[0].denied,x:x,y:y,w:w,h:h});
    return;
  }
  var short = Math.min(w, h);
  var remaining = items.slice();
  var row = [];
  while (remaining.length > 0) {
    var newRow = row.concat([remaining[0]]);
    if (row.length === 0 || _worstRatio(newRow, short) <= _worstRatio(row, short)) {
      row.push(remaining.shift());
    } else { break; }
  }
  var rowSum = 0;
  for (var a = 0; a < row.length; a++) rowSum += row[a].area;
  var thick = rowSum / short;
  var off = 0;
  var add = function(it, rx, ry, rw, rh) {
    results.push({name:it.name,size:it.size,path:it.path,type:it.type,
                  navigable:it.navigable,denied:it.denied,
                  x:rx,y:ry,w:rw,h:rh});
  };
  if (w >= h) {
    for (var j = 0; j < row.length; j++) {
      var lenA = row[j].area / thick;
      add(row[j], x, y + off, thick, lenA);
      off += lenA;
    }
    if (remaining.length > 0) _sqRecurse(remaining, x+thick, y, w-thick, h, results);
  } else {
    for (var k = 0; k < row.length; k++) {
      var lenB = row[k].area / thick;
      add(row[k], x + off, y, lenB, thick);
      off += lenB;
    }
    if (remaining.length > 0) _sqRecurse(remaining, x, y+thick, w, h-thick, results);
  }
}

function _worstRatio(row, short) {
  var sum = 0;
  for (var i = 0; i < row.length; i++) sum += row[i].area;
  var thick = sum / short;
  if (thick <= 0) return Infinity;
  var worst = 0;
  for (var i = 0; i < row.length; i++) {
    var len = row[i].area / thick;
    var r = Math.max(len/thick, thick/len);
    if (r > worst) worst = r;
  }
  return worst;
}

/* ---- Render ---- */
function renderTreemap(entries, total) {
  var wrap = document.getElementById('tmWrap');
  if (!entries || entries.length === 0) {
    wrap.innerHTML = '<div class="center-msg">空目录</div>';
    return;
  }
  var items = entries.filter(function(e){return e.size > 0;});
  if (items.length === 0) {
    wrap.innerHTML = '<div class="center-msg">目录中没有占用空间的文件</div>';
    return;
  }

  var rect = wrap.getBoundingClientRect();
  var W = rect.width, H = rect.height;
  if (W < 10 || H < 10) return;

  var layout = squarify(items, 0, 0, W, H);
  var maxSize = items[0].size;

  var svg = '<svg width="' + W + '" height="' + H + '" xmlns="http://www.w3.org/2000/svg">';
  for (var i = 0; i < layout.length; i++) {
    var it = layout[i];
    var color = getColor(it.size / maxSize);
    var rw = Math.max(0, it.w - 1), rh = Math.max(0, it.h - 1);
    svg += '<rect class="tm-rect" x="' + it.x.toFixed(1) + '" y="' + it.y.toFixed(1) +
           '" width="' + rw.toFixed(1) + '" height="' + rh.toFixed(1) +
           '" fill="' + color + '" rx="2" stroke="rgba(0,0,0,0.25)" stroke-width="1" ' +
           'data-name="' + escHtml(it.name) + '" data-size="' + it.size +
           '" data-path="' + escHtml(it.path) + '" data-type="' + it.type + '"' +
           (it.navigable ? ' data-navigable="1"' : '') +
           (it.denied ? ' data-denied="1"' : '') + '/>';
    if (it.w > 50 && it.h > 26) {
      var lx = it.x + 5, ly = it.y + 15;
      var label = fitLabel(it.name, it.w - 10);
      if (label) {
        svg += '<text class="tm-label" x="' + lx + '" y="' + ly + '">' + escHtml(label) + '</text>';
        if (it.h > 42) {
          svg += '<text class="tm-size" x="' + lx + '" y="' + (ly+13) + '">' +
                 (it.denied ? '无法访问' : fmtSize(it.size)) + '</text>';
        }
      }
    }
  }
  svg += '</svg>';
  wrap.innerHTML = svg;
}

function renderFileList(entries, total) {
  var body = document.getElementById('flBody');
  var html = '';
  var ICON_DIR = '<svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M22 19a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2z"/></svg>';
  var ICON_FILE = '<svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M13 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V9z"/><polyline points="13 2 13 9 20 9"/></svg>';
  var ICON_LINK = '<svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>';

  var shown = Math.min(entries.length, LIST_CAP);
  for (var i = 0; i < shown; i++) {
    var e = entries[i];
    var pct = total > 0 ? (e.size / total * 100).toFixed(1) : '0.0';
    var icon = e.type === 'dir' ? ICON_DIR : (e.type === 'link' ? ICON_LINK : ICON_FILE);
    html += '<div class="fl-item ' + e.type + (e.navigable ? ' clickable' : '') +
            (e.denied ? ' denied' : '') +
            '" data-path="' + escHtml(e.path) + '" data-type="' + e.type + '"' +
            (e.navigable ? ' data-navigable="1"' : '') + '>' +
            icon + '<span class="nm" title="' + escHtml(e.name) + '">' + escHtml(e.name) + '</span>' +
            '<span class="sz">' + (e.denied ? '无法访问' : fmtSize(e.size)) + '</span>' +
            '<span class="pc">' + pct + '%</span></div>';
  }
  if (entries.length > shown) {
    html += '<div class="fl-head" style="border-top:1px solid var(--border)">' +
            '仅显示前 ' + fmtInt(shown) + ' 项（共 ' + fmtInt(entries.length) + ' 项）</div>';
  }
  body.innerHTML = html;
}

function renderBreadcrumb(path) {
  var bc = document.getElementById('breadcrumb');
  var html = '<button class="up-btn" id="upBtn">上一级</button>';
  if (NATIVE) {
    var parts = path.split('\\').filter(function(p){return p;});
    if (parts.length === 0) { bc.innerHTML = html; return; }
    html += '<span class="bc-link" data-path="' + escHtml(parts[0] + '\\') + '">' +
            escHtml(parts[0]) + '</span>';
    var cur = parts[0];
    for (var i = 1; i < parts.length; i++) {
      cur += '\\' + parts[i];
      html += '<span class="bc-sep">\\</span>';
      if (i < parts.length - 1) {
        html += '<span class="bc-link" data-path="' + escHtml(cur) + '">' + escHtml(parts[i]) + '</span>';
      } else {
        html += '<span class="bc-current">' + escHtml(parts[i]) + '</span>';
      }
    }
  } else {
    var pp = pathParts(path);
    html += '<span class="bc-link" data-path="/">/</span>';
    var acc = '';
    for (var j = 0; j < pp.length; j++) {
      acc += '/' + pp[j];
      if (j < pp.length - 1) {
        html += '<span class="bc-link" data-path="' + escHtml(acc) + '">' + escHtml(pp[j]) + '</span>';
        html += '<span class="bc-sep">/</span>';
      } else {
        html += '<span class="bc-current">' + escHtml(pp[j]) + '</span>';
      }
    }
  }
  bc.innerHTML = html;
}

function renderSummary(d) {
  var s = document.getElementById('summary');
  var dc = 0, fc = 0, lc = 0;
  for (var i = 0; i < d.entries.length; i++) {
    var t = d.entries[i].type;
    if (t === 'dir') dc++;
    else if (t === 'link') lc++;
    else fc++;
  }
  var largest = d.entries[0];
  var html = '<span>Total: <strong>' + fmtSize(d.total) + '</strong></span>';
  if (d.treeFiles !== undefined) {
    html += '<span>全树: <strong>' + fmtInt(d.treeDirs) + '</strong> 目录 / <strong>' +
            fmtInt(d.treeFiles) + '</strong> 文件</span>';
  } else {
    html += '<span>Dirs: <strong>' + dc + '</strong></span>' +
            '<span>Files: <strong>' + fc + '</strong></span>' +
            (lc ? '<span>Links: <strong>' + lc + '</strong></span>' : '');
  }
  if (d.deniedCount) {
    html += '<span class="warn">无法访问: <strong>' + fmtInt(d.deniedCount) + '</strong> 项</span>';
  }
  html += '<span>Time: <strong>' + d.scan_time + 's</strong></span>';
  if (largest && !largest.denied) {
    html += '<span>Largest: <strong>' + escHtml(largest.name) + '</strong> (' +
            fmtSize(largest.size) + ')</span>';
  }
  s.innerHTML = html;
}

function renderDisks(disks) {
  var ds = document.getElementById('diskSection');
  if (!disks || disks.length === 0) { ds.innerHTML = ''; return; }
  var html = '';
  for (var i = 0; i < disks.length; i++) {
    var f = disks[i];
    var color = f.pct > 85 ? '#f85149' : f.pct > 60 ? '#d29922' : '#3fb950';
    html += '<div class="disk-item clickable" data-mount="' + escHtml(f.mount) + '"' +
      ' title="点击分析 ' + escHtml(f.mount) + '">' +
      '<span>' + escHtml(f.label) + '</span>' +
      '<div class="disk-bar"><div class="disk-fill" style="width:' + f.pct + '%;background:' + color + '"></div></div>' +
      '<span>' + fmtSize(f.used) + ' / ' + fmtSize(f.size) + '</span>' +
      '</div>';
  }
  ds.innerHTML = html;
}

/* ---- Tooltip ---- */
function showTooltip(e, el) {
  var tt = document.getElementById('tooltip');
  var name = el.getAttribute('data-name');
  var size = parseInt(el.getAttribute('data-size'), 10) || 0;
  var type = el.getAttribute('data-type');
  var denied = el.getAttribute('data-denied') === '1';
  var typeLabel = type === 'dir' ? '目录' : (type === 'link' ? '符号链接' : '文件');
  tt.innerHTML = '<div class="tt-name">' + escHtml(name) + '</div>' +
    '<div class="tt-info">' + typeLabel + ' \u00b7 ' +
    (denied ? '无法访问' : fmtSize(size)) +
    (!denied && currentData && currentData.total > 0
      ? ' \u00b7 ' + (size/currentData.total*100).toFixed(1) + '%' : '') + '</div>';
  tt.style.display = 'block';
  var tx = e.clientX + 14, ty = e.clientY + 14;
  if (tx + 300 > window.innerWidth) tx = Math.max(8, e.clientX - 300);
  tt.style.left = tx + 'px';
  tt.style.top = ty + 'px';
}
function hideTooltip() { document.getElementById('tooltip').style.display = 'none'; }

/* ---- Navigation ---- */
function navigateTo(path, pushState) {
  currentPath = path;
  if (!NATIVE && pushState !== false) {
    history.pushState({path: path}, '',
      '?scan=' + encodeURIComponent(path) + (TOKEN ? '&token=' + encodeURIComponent(TOKEN) : ''));
  }
  loadData(path);
}
function goUp() {
  var p = parentOf(currentPath);
  if (p) navigateTo(p);
}

window.addEventListener('popstate', function(e) {
  if (NATIVE) return;
  var p = (e.state && e.state.path) || getScanFromUrl();
  navigateTo(p || '/', false);
});
function getScanFromUrl() {
  var params = new URLSearchParams(window.location.search);
  return params.get('scan');
}

/* ---- 扫描流程 ---- */
function showScanning(path) {
  var wrap = document.getElementById('tmWrap');
  wrap.innerHTML = '<div class="center-msg">' +
    '<div class="spinner"></div>' +
    '<div class="pg-title">正在扫描 <b>' + escHtml(path) + '</b></div>' +
    '<div class="pg-stats" id="pgStats">正在准备...</div>' +
    '<div class="pg-path" id="pgPath"></div>' +
    '<button class="cancel-btn" id="cancelBtn" type="button">取消扫描</button></div>';
  var btn = document.getElementById('cancelBtn');
  if (btn) btn.addEventListener('click', cancelScan);
  document.getElementById('flBody').innerHTML = '';
  document.getElementById('pathInput').value = path;
}

function onProgress(d) {
  if (!scanning) return;
  var st = document.getElementById('pgStats');
  var pp = document.getElementById('pgPath');
  if (st) {
    st.textContent = '已发现 ' + fmtInt(d.files) + ' 个文件 · ' + fmtInt(d.dirs) +
                     ' 个目录 · ' + fmtSize(d.bytes) + ' · ' + d.elapsed + ' 秒';
  }
  if (pp) pp.textContent = d.path || '';
}

function stopScanTimer() {
  if (scanTimer) { clearInterval(scanTimer); scanTimer = null; }
}

async function loadData(path) {
  var seq = ++requestSeq;
  if (currentAbort) { currentAbort.abort(); currentAbort = null; }
  stopScanTimer();
  scanning = true;

  if (!NATIVE) currentAbort = new AbortController();

  showScanning(path);
  scanStartTime = Date.now();
  if (!NATIVE) {
    scanTimer = setInterval(function() {
      if (seq !== requestSeq) return;
      var el = document.getElementById('pgStats');
      var secs = Math.floor((Date.now() - scanStartTime) / 1000);
      if (el) el.textContent = '扫描中... ' + secs + ' 秒';
    }, 1000);
  }

  try {
    var raw = await requestScan(path);
    if (seq !== requestSeq) return;        // 已有更新的请求，丢弃本次结果
    if (raw && raw.error) throw new Error(raw.error);
    var data = normalizeScan(raw);
    currentData = data;
    currentPath = data.path;
    renderBreadcrumb(data.path);
    renderSummary(data);
    renderTreemap(data.entries, data.total);
    renderFileList(data.entries, data.total);
  } catch (err) {
    if (seq !== requestSeq || err.name === 'AbortError') return;
    currentData = null;
    document.getElementById('tmWrap').innerHTML =
      '<div class="center-msg error">' + escHtml(err.message || '扫描失败') + '</div>';
  } finally {
    if (seq === requestSeq) {
      scanning = false;
      currentAbort = null;
    }
    stopScanTimer();
  }
}

function cancelScan() {
  if (!scanning) return;
  scanStartTime = 0;
  scanning = false;
  if (NATIVE) {
    nativeSend('cancel');
    nativePending = null;
  } else if (currentAbort) {
    currentAbort.abort();
    currentAbort = null;
  }
  stopScanTimer();
  document.getElementById('tmWrap').innerHTML =
    '<div class="center-msg">已取消扫描</div>';
}

/* ---- 磁盘条 ---- */
var disksLoaded = false;
function onDisks(list) {
  var disks = normalizeDisks(list);
  renderDisks(disks);
  syncDiskToggle();
  if (!disksLoaded && NATIVE) {
    disksLoaded = true;
    var first = null;
    for (var i = 0; i < disks.length; i++) {
      if (disks[i].size > 0) { first = disks[i]; break; }
    }
    navigateTo(first ? first.mount : 'C:\\', false);
  }
}

async function loadDisks() {
  if (NATIVE) { nativeSend('disks'); return; }
  try {
    var res = await fetch(apiUrl('/api/df'));
    var data = await res.json();
    if (data && data.filesystems) {
      onDisks(data.filesystems);
    }
  } catch (e) {}
}

/* ---- 磁盘条折叠 ---- */
var diskCollapsed = false;
var diskUserToggled = false;
function syncDiskToggle() {
  var btn = document.getElementById('diskToggle');
  var ds = document.getElementById('diskSection');
  ds.classList.toggle('collapsed', diskCollapsed);
  btn.classList.toggle('active', !diskCollapsed);
}
function toggleDisks() {
  diskUserToggled = true;
  diskCollapsed = !diskCollapsed;
  syncDiskToggle();
}

function autoCollapseOnResize() {
  if (diskUserToggled) return;
  var narrow = window.innerWidth <= 880;
  if (narrow !== diskCollapsed) {
    diskCollapsed = narrow;
    syncDiskToggle();
  }
}

/* ---- Events ---- */
document.getElementById('diskToggle').addEventListener('click', toggleDisks);
document.getElementById('rescanBtn').addEventListener('click', function() {
  loadData(currentPath);
});
document.getElementById('scanBtn').addEventListener('click', function() {
  var p = document.getElementById('pathInput').value.trim();
  if (!p) return;
  if (!isAbsPath(p)) {
    document.getElementById('tmWrap').innerHTML =
      '<div class="center-msg error">' +
      escHtml(NATIVE ? '请输入绝对路径，例如 C:\\' : '请输入绝对路径，例如 /var') + '</div>';
    return;
  }
  navigateTo(p);
});
document.getElementById('pathInput').addEventListener('keydown', function(e) {
  if (e.key === 'Enter') document.getElementById('scanBtn').click();
});

function activate(el) {
  if (!el) return;
  if (el.dataset.navigable === '1') navigateTo(el.dataset.path);
}

document.getElementById('tmWrap').addEventListener('click', function(e) {
  activate(e.target.closest('.tm-rect'));
});
document.getElementById('tmWrap').addEventListener('dblclick', function(e) {
  var rect = e.target.closest('.tm-rect');
  if (NATIVE && rect && rect.dataset.path) nativeSend('open|' + rect.dataset.path);
});
document.getElementById('tmWrap').addEventListener('mousemove', function(e) {
  var rect = e.target.closest('.tm-rect');
  if (rect) showTooltip(e, rect); else hideTooltip();
});
document.getElementById('tmWrap').addEventListener('mouseleave', hideTooltip);

document.getElementById('flBody').addEventListener('click', function(e) {
  activate(e.target.closest('.fl-item'));
});
document.getElementById('flBody').addEventListener('dblclick', function(e) {
  var item = e.target.closest('.fl-item');
  if (NATIVE && item && item.dataset.path) nativeSend('open|' + item.dataset.path);
});

document.getElementById('breadcrumb').addEventListener('click', function(e) {
  if (e.target.classList.contains('bc-link')) navigateTo(e.target.dataset.path);
  if (e.target.id === 'upBtn') goUp();
});

document.getElementById('diskSection').addEventListener('click', function(e) {
  var item = e.target.closest('.disk-item');
  if (item && item.dataset.mount) navigateTo(item.dataset.mount);
});

var resizeTimer;
window.addEventListener('resize', function() {
  clearTimeout(resizeTimer);
  resizeTimer = setTimeout(function() {
    autoCollapseOnResize();
    if (currentData && !currentData.error && !scanning) {
      renderTreemap(currentData.entries, currentData.total);
    }
  }, 200);
});

document.addEventListener('keydown', function(e) {
  if (e.target.tagName === 'INPUT') return;
  if (e.key === 'Escape') {
    if (scanning) cancelScan(); else goUp();
    e.preventDefault();
  } else if (e.key === 'Backspace') {
    e.preventDefault();
    goUp();
  }
});

/* ---- Init ---- */
if (window.innerWidth <= 880) diskCollapsed = true;
syncDiskToggle();

document.getElementById('pathInput').placeholder = NATIVE ? 'C:\\path\\to\\scan' : '/path/to/scan';

if (NATIVE) {
  loadDisks();                                  // 收到 disks 后再决定首个扫描目标
} else {
  loadDisks();
  var initial = getScanFromUrl();
  navigateTo(initial || '/', false);
}
</script>
</body>
</html>
)HTMLRAW";

#endif  // INDEX_HTML_H
