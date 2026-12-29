'use strict';
// RecoverySuite local web interface. All text from disks (file names, CLI messages)
// is inserted with textContent, never as HTML.

const I18N = {
  tr: {
    badge: 'KAYNAK SALT OKUNUR', themeDark: 'Koyu tema', themeLight: 'Açık tema', lang: 'English',
    steps: ['1  Sürücü seç', '2  Ara', '3  Dosyaları incele', '4  Kurtar'],
    driveTitle: 'Sürücüden kayıp verileri kurtarın',
    driveIntro: 'Silinen dosyalar, kaybolan bir bölüm veya yazma sırasında çıkarılan bir sürücü mü? Etkilenen sürücüyü seçin, tarayın, sonra seçtiklerinizi başka bir sürücüye kaydedin.',
    driveListHint: 'Kullanımdaki (bağlı) sürücüler taranamaz: önce bağlantılarını kaldırın. Sistem sürücüsünü kaynak olarak kullanmayın.',
    refresh: 'Sürücüleri yenile', showAll: 'Döngü (loop) aygıtlarını da göster',
    imageToggle: 'Bunun yerine disk imajı aç…', imagePath: 'İmaj dosyasının tam yolu',
    readOnlyNote: 'Kaynak salt okunur açılır. Kurtarılan dosyalar farklı bir fiziksel sürücüye kaydedilmelidir; var olan dosyaların üzerine yazılmaz.',
    useSource: 'Seçili kaynağı kullan', noDrives: 'Hiç sürücü bulunamadı. Sürücüyü bağlayıp yenileyin veya bir disk imajı açın.',
    inUse: 'kullanımda — önce bağlantıyı kaldırın', removable: 'çıkarılabilir', partitions: (n) => `${n} bölüm`,
    pickSource: 'Önce bir sürücü seçin veya imaj yolunu yazın.',
    searchTitle: 'Kayıp verileri ara', source: 'Kaynak (salt okunur)', image: 'disk imajı',
    searchIntro: 'Otomatik tarama, sağlam kalmış FAT/exFAT/NTFS/ext4 birimlerini ve silinmiş dosya kayıtlarını, ardından JPEG/PDF/ZIP imzalarını arar. Hiçbir dosya kaydetmez.',
    deep: 'Derin imza araması da yap (daha yavaş; kapatınca sonuçlar daha erken gelir)',
    scanning: 'Sürücüde kayıp dosyalar aranıyor…', back: 'Geri', cancel: 'İptal', startScan: 'Kayıp verileri ara',
    reviewTitle: 'Bulunan dosyaları inceleyin',
    found: (n) => `${n} aday bulundu. Henüz hiçbir dosya kaydedilmedi.`, foundNone: 'Hiç aday bulunamadı. Ayrıntılardaki sorunlara bakın.',
    filter: 'Filtre (ad, klasör, uzantı)', selectVisible: 'Görünenleri seç', clearSel: 'Seçimi temizle', select: 'Seç',
    colName: 'Dosya adı', colWhere: 'Konum', colSize: 'Boyut', colConf: 'Güvenilirlik',
    confFs: 'Dosya sistemi kayıtları', confDel: 'Silinmiş aday — belirsiz', confSig: 'İmza eşleşmesi — doğrulanmadı',
    scanDetails: 'Tarama ayrıntıları ve sınırlar', destination: 'Hedef klasör (farklı bir sürücüde, tam yol)',
    recoverN: (n) => n ? `Seçili ${n} dosyayı kurtar` : 'Önce dosya seçin',
    recovering: 'Seçili dosyalar kurtarılıyor…', elapsed: (s) => `Geçen süre: ${s} sn`,
    doneTitle: 'Kurtarma tamamlandı', partialTitle: 'Kurtarma kısmen tamamlandı', cancelledTitle: 'Kurtarma iptal edildi',
    doneText: (dir) => `Dosyalar ${dir} klasörüne kaydedildi ve geri okunarak doğrulandı. Var olan dosyaların üzerine yazılmadı.`,
    statRecovered: 'Kurtarılan dosya', statSelected: 'Seçilen dosya', statTime: 'Süre',
    backToReview: 'Listeye dön', newScan: 'Yeni tarama',
    foot: 'Bu sayfa yalnızca bu bilgisayardan açılabilir. Taramalar RecoverySuite_CLI ile, sizin izinlerinizle çalışır.',
    tokenMissing: 'Oturum anahtarı yok. Sunucunun yazdırdığı adresi (…/#token=…) açın.',
    scanCancelled: 'Tarama iptal edildi.', failed: 'İşlem başarısız oldu',
    sector: 'sektör', existing: 'Mevcut', deleted: 'Silinmiş', sigMatches: 'İmza eşleşmeleri',
  },
  en: {
    badge: 'READ-ONLY SOURCE', themeDark: 'Dark theme', themeLight: 'Light theme', lang: 'Türkçe',
    steps: ['1  Choose drive', '2  Search', '3  Review files', '4  Recover'],
    driveTitle: 'Recover lost data from a drive',
    driveIntro: 'Deleted files, a lost partition, or a drive disconnected during a write? Select the affected drive, scan it, then save your selection to another drive.',
    driveListHint: 'Drives in use (mounted) cannot be scanned: unmount them first. Do not use the system drive as a source.',
    refresh: 'Refresh drives', showAll: 'Also show loop devices',
    imageToggle: 'Open a disk image instead…', imagePath: 'Full path of the image file',
    readOnlyNote: 'The source is opened read-only. Recovered files must go to a different physical drive; existing files are never overwritten.',
    useSource: 'Use selected source', noDrives: 'No drives found. Connect the drive and refresh, or open a disk image.',
    inUse: 'in use — unmount first', removable: 'removable', partitions: (n) => `${n} partition${n === 1 ? '' : 's'}`,
    pickSource: 'Select a drive or type an image path first.',
    searchTitle: 'Search for lost data', source: 'Source (read-only)', image: 'disk image',
    searchIntro: 'The automatic scan looks for surviving FAT/exFAT/NTFS/ext4 volumes and deleted-file records, then JPEG/PDF/ZIP signatures. It saves no files.',
    deep: 'Also run a deep signature search (slower; turn off for faster results)',
    scanning: 'Searching the drive for lost files…', back: 'Back', cancel: 'Cancel', startScan: 'Search for lost data',
    reviewTitle: 'Review found files',
    found: (n) => `${n} candidates found. No files have been saved yet.`, foundNone: 'No candidates found. See the issues in the details.',
    filter: 'Filter (name, folder, extension)', selectVisible: 'Select visible', clearSel: 'Clear selection', select: 'Select',
    colName: 'Filename', colWhere: 'Location', colSize: 'Size', colConf: 'Confidence',
    confFs: 'Filesystem records', confDel: 'Deleted candidate — uncertain', confSig: 'Signature match — unverified',
    scanDetails: 'Scan details and limitations', destination: 'Destination folder (on a different drive, full path)',
    recoverN: (n) => n ? `Recover ${n} selected file${n === 1 ? '' : 's'}` : 'Select files first',
    recovering: 'Recovering selected files…', elapsed: (s) => `Elapsed: ${s} s`,
    doneTitle: 'Recovery finished', partialTitle: 'Recovery partly finished', cancelledTitle: 'Recovery cancelled',
    doneText: (dir) => `Files were saved to ${dir} and verified by reading them back. Existing files were not overwritten.`,
    statRecovered: 'Files recovered', statSelected: 'Files selected', statTime: 'Time',
    backToReview: 'Back to list', newScan: 'New scan',
    foot: 'This page only works from this computer. Scans run as RecoverySuite_CLI with your permissions.',
    tokenMissing: 'No session key. Open the address the server printed (…/#token=…).',
    scanCancelled: 'Scan cancelled.', failed: 'The operation failed',
    sector: 'sector', existing: 'Existing', deleted: 'Deleted', sigMatches: 'Signature matches',
  },
};

const $ = (id) => document.getElementById(id);
const state = {
  lang: localStorage.getItem('rs.lang') || ((navigator.language || 'en').toLowerCase().startsWith('tr') ? 'tr' : 'en'),
  step: 0, maxStep: 0, drives: [], source: null, image: false,
  candidates: [], checked: new Set(), job: null, details: {}, lastRecover: null,
};
const t = (k, ...a) => { const v = I18N[state.lang][k]; return typeof v === 'function' ? v(...a) : v; };

// ---- token: passed in the URL fragment so it never reaches server logs or Referer headers
const hashToken = new URLSearchParams(location.hash.slice(1)).get('token');
if (hashToken) { sessionStorage.setItem('rs.token', hashToken); history.replaceState(null, '', location.pathname); }
const token = sessionStorage.getItem('rs.token');

async function api(path, body) {
  const opts = { headers: { 'X-RS-Token': token || '' } };
  if (body !== undefined) { opts.method = 'POST'; opts.headers['Content-Type'] = 'application/json'; opts.body = JSON.stringify(body); }
  const res = await fetch(path, opts);
  const data = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(data.error || `HTTP ${res.status}`);
  return data;
}

function alertMsg(text) { const a = $('alert'); a.textContent = text || ''; a.hidden = !text; }
function el(tag, props = {}, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) {
    if (k === 'class') e.className = v; else if (k === 'text') e.textContent = v;
    else if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else e.setAttribute(k, v);
  }
  for (const kid of kids) if (kid != null) e.append(kid);
  return e;
}
function fmtBytes(n) {
  if (n == null) return '—';
  const units = ['B', 'kB', 'MB', 'GB', 'TB']; let i = 0; let v = n;
  while (v >= 1000 && i < units.length - 1) { v /= 1000; i++; }
  return new Intl.NumberFormat(state.lang, { maximumFractionDigits: i ? 1 : 0 }).format(v) + ' ' + units[i];
}

// ---- theme & language
function applyTheme(theme) {
  document.documentElement.dataset.theme = theme;
  localStorage.setItem('rs.theme', theme);
  $('theme').textContent = theme === 'dark' ? t('themeLight') : t('themeDark');
}
function applyLang() {
  document.documentElement.lang = state.lang;
  document.querySelectorAll('[data-i18n]').forEach((n) => { n.textContent = t(n.dataset.i18n); });
  $('lang').textContent = t('lang');
  applyTheme(document.documentElement.dataset.theme || 'light');
  renderSteps(); renderDrives(); renderSource(); renderRows(); updateRecoverButton();
  if (state.step === 2) $('reviewSummary').textContent = state.candidates.length ? t('found', state.candidates.length) : t('foundNone');
}

// ---- steps
function go(step) {
  state.step = step; state.maxStep = Math.max(state.maxStep, step);
  ['drive', 'search', 'review', 'recover'].forEach((v, i) => { $('view-' + v).hidden = i !== step; });
  renderSteps(); alertMsg('');
}
function renderSteps() {
  const nav = $('steps'); nav.replaceChildren();
  t('steps').forEach((label, i) => {
    const cls = i === state.step ? 'step active' : i <= state.maxStep ? 'step done' : 'step';
    const b = el('button', { type: 'button', class: cls, text: label });
    if (i === state.step) b.setAttribute('aria-current', 'step');
    if (i > state.maxStep || (state.job && state.job.state === 'running')) b.disabled = i !== state.step;
    b.addEventListener('click', () => { if (i <= state.maxStep && !(state.job && state.job.state === 'running')) go(i); });
    nav.append(b);
  });
}

// ---- 1. drives
async function loadDrives() {
  try { state.drives = (await api('/api/drives')).drives; } catch (e) { alertMsg(e.message); state.drives = []; }
  renderDrives();
}
function renderDrives() {
  const box = $('drives'); box.replaceChildren();
  const show = state.drives.filter((d) => $('showAll').checked || !d.loop);
  if (!show.length) { box.append(el('div', { class: 'empty', text: t('noDrives') })); return; }
  for (const d of show) {
    const meta = [fmtBytes(d.bytes), d.path];
    if (d.partitions) meta.push(t('partitions', d.partitions));
    if (d.removable) meta.push(t('removable'));
    const selected = !state.image && state.source === d.path;
    const b = el('button', { type: 'button', class: 'drive', role: 'radio', 'aria-checked': String(selected) },
      svgDrive(), el('span', {}, el('strong', { text: d.model }), el('span', { text: meta.join(' · ') }),
        d.inUse ? el('span', { class: 'warn', text: t('inUse') }) : null));
    b.addEventListener('click', () => { state.source = d.path; state.image = false; $('imagePath').value = ''; renderDrives(); });
    box.append(b);
  }
}
function svgDrive() {
  const ns = 'http://www.w3.org/2000/svg'; const s = document.createElementNS(ns, 'svg');
  s.setAttribute('width', '28'); s.setAttribute('height', '28'); s.setAttribute('viewBox', '0 0 24 24');
  s.setAttribute('fill', 'none'); s.setAttribute('stroke', 'currentColor'); s.setAttribute('stroke-width', '1.8'); s.setAttribute('aria-hidden', 'true');
  for (const [tag, attrs] of [['rect', { x: 3, y: 6, width: 18, height: 12, rx: 2 }], ['circle', { cx: 17, cy: 12, r: 1 }], ['path', { d: 'M6 12h6' }]]) {
    const n = document.createElementNS(ns, tag); for (const [k, v] of Object.entries(attrs)) n.setAttribute(k, v); s.append(n);
  }
  return s;
}
function useSource() {
  const img = $('imagePath').value.trim();
  if (img) { state.source = img; state.image = true; }
  if (!state.source) { alertMsg(t('pickSource')); return; }
  state.candidates = []; state.checked.clear(); state.maxStep = 1;
  renderSource(); go(1);
}
function renderSource() {
  if (!state.source) return;
  $('sourceChip').textContent = `${t('source')}: ${state.source}${state.image ? ' (' + t('image') + ')' : ''}`;
}

// ---- 2. scan
async function startScan() {
  alertMsg('');
  if ($('startScan').disabled) return;
  $('startScan').disabled = true;
  try {
    state.job = await api('/api/scan', { source: state.source, image: state.image, deep: $('deep').checked });
    setScanning(true); poll('scan');
  } catch (e) { $('startScan').disabled = false; alertMsg(e.message); }
}
function setScanning(on) {
  $('scanRunning').hidden = !on; $('cancelScan').hidden = !on; $('startScan').disabled = on; $('backToDrive').disabled = on; renderSteps();
}
async function poll(kind) {
  if (!state.job) return;
  try { state.job = await api('/api/jobs/' + state.job.id); } catch (e) {
    // The job may still be running, so keep Cancel available and ask again.
    alertMsg(e.message); setTimeout(() => poll(kind), 3000); return;
  }
  const j = state.job;
  if (kind === 'scan') $('scanElapsed').textContent = t('elapsed', j.elapsed); else $('recoverElapsed').textContent = t('elapsed', j.elapsed);
  if (j.state === 'running') { setTimeout(() => poll(kind), 700); return; }
  if (kind === 'scan') finishScan(j); else finishRecover(j);
}
function finishScan(j) {
  setScanning(false);
  if (j.state === 'cancelled') { alertMsg(t('scanCancelled')); return; }
  if (j.state === 'failed' && !j.candidates.length) { alertMsg(`${t('failed')}: ${j.errors.join(' ')}`); return; }
  state.candidates = j.candidates; state.details = j.details; state.checked.clear();
  $('scanDetails').textContent = Object.entries(j.details).map(([k, v]) => `${k}: ${v}`).concat(j.errors).join('\n');
  $('reviewSummary').textContent = j.candidates.length ? t('found', j.candidates.length) : t('foundNone');
  $('filter').value = ''; renderRows(); go(2);
}

// ---- 3. review
function splitPath(p) {
  const i = p.lastIndexOf('/');
  if (i < 0) return { name: p, where: '' };
  const parts = p.slice(0, i).split('/');
  const vol = parts[0].match(/^([A-Za-z0-9]+)_(\d+)$/);
  if (vol) parts[0] = `${vol[1]} · ${t('sector')} ${vol[2]}`;
  const words = { Existing: t('existing'), Deleted: t('deleted'), 'Signature matches': t('sigMatches') };
  return { name: p.slice(i + 1), where: parts.map((x) => words[x] || x).join(' / ') };
}
function confKind(c) { const s = c.toLowerCase(); return s.includes('signature') ? 'sig' : (s.includes('low confidence') || s.includes('deleted')) ? 'del' : 'fs'; }
function renderRows() {
  const body = $('rows'); body.replaceChildren();
  const q = $('filter').value.trim().toLowerCase();
  state.candidates.forEach((c, idx) => {
    if (q && !c.path.toLowerCase().includes(q)) return;
    const { name, where } = splitPath(c.path); const kind = confKind(c.confidence);
    const cb = el('input', { type: 'checkbox', 'aria-label': name });
    cb.checked = state.checked.has(idx);
    cb.addEventListener('change', () => { cb.checked ? state.checked.add(idx) : state.checked.delete(idx); tr.classList.toggle('sel', cb.checked); updateRecoverButton(); });
    const tr = el('tr', { class: cb.checked ? 'sel' : '', 'data-idx': String(idx) },
      el('td', {}, cb), el('td', { text: name }), el('td', { class: 'muted', text: where }),
      el('td', { class: 'num', text: fmtBytes(c.size), title: c.size != null ? `${c.size} B` : '' }),
      el('td', {}, el('span', { class: 'pill ' + kind, text: t(kind === 'fs' ? 'confFs' : kind === 'del' ? 'confDel' : 'confSig'), title: c.confidence })));
    body.append(tr);
  });
  updateRecoverButton();
}
function updateRecoverButton() { const n = state.checked.size; $('recover').textContent = t('recoverN', n); $('recover').disabled = !n; }
function visibleIdx() { return [...$('rows').querySelectorAll('tr')].map((r) => Number(r.dataset.idx)); }

// ---- 4. recover
async function recover() {
  alertMsg('');
  const select = [...state.checked].map((i) => state.candidates[i].path);
  try {
    state.job = await api('/api/recover', { source: state.source, image: state.image, output: $('output').value.trim(), select });
    state.lastRecover = { count: select.length, output: $('output').value.trim() };
    go(3); $('recoverRunning').hidden = false; $('recoverDone').hidden = true; renderSteps(); poll('recover');
  } catch (e) { alertMsg(e.message); }
}
function finishRecover(j) {
  $('recoverRunning').hidden = true; $('recoverDone').hidden = false; renderSteps();
  const recovered = Number((j.details['Recovered files'] || '').match(/\d+/)?.[0] ?? 0) || Number(j.details['Recovered files'] ?? 0);
  const n = Number.isFinite(recovered) ? recovered : 0;
  $('doneTitle').textContent = j.state === 'done' ? t('doneTitle') : j.state === 'cancelled' ? t('cancelledTitle') : t('partialTitle');
  $('doneText').textContent = j.state === 'done' ? t('doneText', state.lastRecover.output) : `${t('failed')}: ${j.errors.join(' ')}`;
  const stats = $('doneStats'); stats.replaceChildren();
  for (const [label, value] of [[t('statRecovered'), String(n)], [t('statSelected'), String(state.lastRecover.count)], [t('statTime'), `${j.elapsed} s`]])
    stats.append(el('div', { class: 'stat' }, el('div', { text: label }), el('div', { text: value })));
  $('recoverDetails').textContent = Object.entries(j.details).map(([k, v]) => `${k}: ${v}`).concat(j.errors).join('\n');
}

// ---- wiring
document.addEventListener('DOMContentLoaded', async () => {
  applyTheme(localStorage.getItem('rs.theme') || (matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light'));
  applyLang(); go(0);
  if (!token) { alertMsg(t('tokenMissing')); return; }
  $('theme').addEventListener('click', () => applyTheme(document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark'));
  $('lang').addEventListener('click', () => { state.lang = state.lang === 'tr' ? 'en' : 'tr'; localStorage.setItem('rs.lang', state.lang); applyLang(); });
  $('refresh').addEventListener('click', loadDrives);
  $('showAll').addEventListener('change', renderDrives);
  $('imagePath').addEventListener('input', () => { if ($('imagePath').value.trim()) { state.source = null; renderDrives(); } });
  $('useSource').addEventListener('click', useSource);
  $('backToDrive').addEventListener('click', () => go(0));
  $('startScan').addEventListener('click', startScan);
  $('cancelScan').addEventListener('click', () => state.job && api(`/api/jobs/${state.job.id}/cancel`, {}).catch((e) => alertMsg(e.message)));
  $('cancelRecover').addEventListener('click', () => state.job && api(`/api/jobs/${state.job.id}/cancel`, {}).catch((e) => alertMsg(e.message)));
  $('filter').addEventListener('input', renderRows);
  $('selectVisible').addEventListener('click', () => { visibleIdx().forEach((i) => state.checked.add(i)); renderRows(); });
  $('clearSel').addEventListener('click', () => { state.checked.clear(); renderRows(); });
  $('recover').addEventListener('click', recover);
  $('backToReview').addEventListener('click', () => go(2));
  $('newScan').addEventListener('click', () => { state.maxStep = 0; state.source = null; state.candidates = []; state.checked.clear(); go(0); loadDrives(); });
  await loadDrives();
  try { const s = await api('/api/status'); if (s.running) alertMsg(`${s.running.kind}: ${s.running.state}`); } catch (e) { alertMsg(e.message); }
});
