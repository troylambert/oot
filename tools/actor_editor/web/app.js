'use strict';

/* ------------------------------------------------------------------ utils */

const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => Array.from(root.querySelectorAll(selector));
const TAU = Math.PI * 2;
const STORAGE_KEY = 'oot.actorEditor.selection';

const state = {
  status: null,
  scenes: [],
  sceneKey: null,
  room: null,
  lists: [],
  symbol: null,
  info: null,
  entries: [],
  savedSignature: '[]',
  selected: -1,
  hover: -1,
  actors: [],
  actorByEnum: new Map(),
  view: { cx: 0, cz: 0, scale: 1 },
  loading: false,
  dirty: false,
  buildTimer: null,
  addActor: null,
  detailRefs: null,
};

function toast(message, kind = '') {
  const element = $('#toast');
  element.textContent = message;
  element.className = 'toast show ' + kind;
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => {
    element.className = 'toast';
  }, kind === 'bad' ? 6000 : 3200);
}

function shortActor(name) {
  return String(name || '').replace(/^ACTOR_/, '');
}

function colorFor(name) {
  let hash = 0;
  const text = String(name || '');
  for (let i = 0; i < text.length; i += 1) {
    hash = (hash * 31 + text.charCodeAt(i)) % 100003;
  }
  return `hsl(${hash % 360} 68% 62%)`;
}

function parseLooseInt(text) {
  if (text === null || text === undefined) return NaN;
  const value = String(text).trim();
  const match = /^(-?)(0x[0-9a-f]+|\d+)$/i.exec(value);
  if (!match) return NaN;
  const number = /^0x/i.test(match[2])
    ? parseInt(match[2], 16)
    : parseInt(match[2], 10);
  return match[1] === '-' ? -number : number;
}

function hex16(value) {
  const sign = value < 0 ? '-0x' : '0x';
  return sign + Math.abs(value).toString(16).toUpperCase().padStart(4, '0');
}

function degrees(value) {
  return ((value * 360) / 65536).toFixed(1);
}

function clampS16(value) {
  return Math.max(-32768, Math.min(32767, value));
}

function capitalize(text) {
  return text ? text.charAt(0).toUpperCase() + text.slice(1) : text;
}

function signature() {
  return JSON.stringify(
    state.entries.map((entry) => [entry.actor, entry.pos, entry.rot, entry.params])
  );
}

async function api(path, body) {
  const options = { headers: { Accept: 'application/json' } };
  if (body !== undefined) {
    options.method = 'POST';
    options.headers['Content-Type'] = 'application/json';
    options.body = JSON.stringify(body);
  }
  const response = await fetch(path, options);
  let data = null;
  try {
    data = await response.json();
  } catch (error) {
    /* ignore non-JSON errors */
  }
  if (!response.ok) {
    const message = (data && data.error) || `${response.status} ${response.statusText}`;
    throw new Error(message);
  }
  return data;
}

function findScene(key) {
  return state.scenes.find((scene) => scene.key === key) || null;
}

function selectedEntry() {
  return state.entries[state.selected] || null;
}

/* ------------------------------------------------------------- boot / api */

document.addEventListener('DOMContentLoaded', () => {
  bindEvents();
  resizeCanvas();
  boot();
});

// The server may still be starting (or briefly restarting after make setup),
// so retry a few times before giving up and showing an inline error.
async function boot(attempt = 0) {
  try {
    await refreshAll();
  } catch (error) {
    if (attempt < 5) {
      setTimeout(() => boot(attempt + 1), Math.min(250 * 2 ** attempt, 2000));
      return;
    }
    console.error(error);
    renderSidebarMessage(
      `Could not reach the editor server (${error.message}). Is it still running?`,
      { retry: true }
    );
    toast(`Could not reach the editor server: ${error.message}`, 'bad');
  }
}

async function refreshAll() {
  await Promise.all([refreshStatus(), loadActors(), loadScenes({ restore: true })]);
}

async function refreshStatus() {
  try {
    state.status = await api('/api/status');
  } catch (error) {
    console.error(error);
    return;
  }
  renderStatus();
}

async function loadActors() {
  try {
    const data = await api('/api/actors');
    state.actors = data.actors || [];
    state.actorByEnum = new Map(state.actors.map((actor) => [actor.enum, actor]));
  } catch (error) {
    state.actors = [];
    state.actorByEnum = new Map();
    toast('Could not load the actor table: ' + error.message, 'bad');
  }
  fillAddActorSelect();
  if (state.entries.length) {
    renderEntryList();
    draw();
    if (!$('#detail').contains(document.activeElement)) {
      renderDetail();
    }
  }
}

async function loadScenes({ restore = false, preserveSelection = false } = {}) {
  let data;
  try {
    data = await api('/api/scenes');
  } catch (error) {
    renderSidebarMessage(`Could not load the scene list (${error.message}).`, { retry: true });
    throw error;
  }
  state.scenes = data.scenes || [];
  renderSidebar();

  if (preserveSelection) return;

  if (restore) {
    let saved = null;
    try {
      saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || 'null');
    } catch (error) {
      saved = null;
    }
    if (saved && findScene(saved.scene)) {
      const scene = findScene(saved.scene);
      if (scene.rooms.some((room) => room.name === saved.room)) {
        await openSelection(scene.key, saved.room, saved.symbol);
        return;
      }
    }
  }

  const first = state.scenes.find((scene) => scene.rooms.length);
  if (first) {
    await openSelection(first.key, first.rooms[0].name, null);
  }
}

function renderStatus() {
  const status = state.status;
  const pills = $('#statusPills');
  if (!status) {
    pills.replaceChildren();
    return;
  }

  const items = [];
  items.push(
    pill(status.extracted ? 'assets extracted' : 'assets missing', status.extracted ? 'ok' : 'bad')
  );
  items.push(pill(`${status.sceneCount} scenes`, 'muted'));
  items.push(pill(`${status.listCount} actor lists`, 'muted'));
  if (status.pendingEdits) {
    items.push(pill(`${status.pendingEdits} saved edit${status.pendingEdits === 1 ? '' : 's'}`, 'warn'));
  }
  if (status.rom && status.rom.exists) {
    const size = (status.rom.size / (1024 * 1024)).toFixed(1);
    const country = status.rom.country === 'E' ? 'US' : status.rom.country;
    items.push(
      pill(`ROM ${size} MB · ${status.rom.checksum || '?'} · ${country}`, 'ok')
    );
  } else {
    items.push(pill('no ROM built yet', 'muted'));
  }
  pills.replaceChildren(...items);

  const banner = $('#banner');
  banner.classList.toggle('hidden', Boolean(status.extracted));

  const buildButton = $('#btnBuild');
  if (!buildButton.dataset.running) {
    buildButton.disabled = Boolean(status.buildRunning);
  }
}

function pill(text, kind) {
  const element = document.createElement('span');
  element.className = 'pill ' + (kind || 'muted');
  element.textContent = text;
  return element;
}

/* ---------------------------------------------------------------- sidebar */

function renderSidebar() {
  const container = $('#sceneList');
  const query = $('#sceneSearch').value.trim().toLowerCase();
  const groups = new Map();

  for (const scene of state.scenes) {
    const haystack = `${scene.name} ${scene.folder} ${scene.category} ${scene.enum}`.toLowerCase();
    if (query && !haystack.includes(query)) continue;
    if (!groups.has(scene.category)) groups.set(scene.category, []);
    groups.get(scene.category).push(scene);
  }

  const order = ['overworld', 'dungeons', 'indoors', 'misc', 'shops'];
  const categories = Array.from(groups.keys()).sort((a, b) => {
    const ai = order.indexOf(a);
    const bi = order.indexOf(b);
    return (ai === -1 ? 99 : ai) - (bi === -1 ? 99 : bi);
  });

  const fragment = document.createDocumentFragment();
  for (const category of categories) {
    const title = document.createElement('div');
    title.className = 'scene-group-title';
    title.textContent = category;
    fragment.appendChild(title);

    for (const scene of groups.get(category)) {
      const row = document.createElement('button');
      row.type = 'button';
      row.className = 'scene-row' + (scene.key === state.sceneKey ? ' active' : '');
      row.dataset.sceneKey = scene.key;
      row.title = scene.enum || scene.folder;
      const name = document.createElement('span');
      name.className = 'scene-name';
      name.textContent = scene.name;
      const count = document.createElement('span');
      count.className = 'count';
      count.textContent = String(scene.rooms.length);
      row.append(name, count);
      row.addEventListener('click', () => {
        if (scene.key === state.sceneKey) {
          scrollActiveIntoView();
          return;
        }
        if (!confirmDiscard()) return;
        openSelection(scene.key, null, null).catch((error) => toast(error.message, 'bad'));
      });
      fragment.appendChild(row);

      const roomList = document.createElement('div');
      roomList.className = 'room-list';
      for (const room of scene.rooms) {
        roomList.appendChild(buildRoomRow(scene, room));
      }
      fragment.appendChild(roomList);
    }
  }

  if (!fragment.childNodes.length) {
    const empty = document.createElement('div');
    empty.className = 'empty';
    empty.style.padding = '10px';
    empty.textContent = query
      ? 'No scenes match the search.'
      : 'No scenes found — run make setup to extract the assets.';
    fragment.appendChild(empty);
  }

  container.replaceChildren(fragment);
}

function renderSidebarMessage(text, { retry = false } = {}) {
  const box = document.createElement('div');
  box.className = 'empty sidebar-message';
  const label = document.createElement('p');
  label.textContent = text;
  box.appendChild(label);
  if (retry) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'ghost';
    button.textContent = 'Retry';
    button.addEventListener('click', () => {
      box.replaceChildren(Object.assign(document.createElement('p'), { textContent: 'Loading…' }));
      boot(5);
    });
    box.appendChild(button);
  }
  $('#sceneList').replaceChildren(box);
}

function buildRoomRow(scene, room) {
  const row = document.createElement('button');
  row.type = 'button';
  row.className = 'room-row' + (scene.key === state.sceneKey && room.name === state.room ? ' active' : '');
  row.dataset.sceneKey = scene.key;
  row.dataset.room = room.name;
  row.title = `${room.lists.length} actor list${room.lists.length === 1 ? '' : 's'}`;

  const dot = document.createElement('span');
  dot.className = 'dot' + (room.lists.some((list) => list.edited) ? ' edited' : '');

  const name = document.createElement('span');
  name.className = 'room-name';
  const match = /_room_(\d+)$/.exec(room.name);
  name.textContent = match ? `Room ${match[1]}` : room.name;

  const count = document.createElement('span');
  count.className = 'count';
  count.textContent = `${room.lists.length}L`;

  row.append(dot, name, count);
  row.addEventListener('click', () => {
    if (scene.key === state.sceneKey && room.name === state.room) return;
    if (!confirmDiscard()) return;
    openSelection(scene.key, room.name, null).catch((error) => toast(error.message, 'bad'));
  });
  return row;
}

function scrollActiveIntoView() {
  const list = $('#sceneList');
  const row =
    list.querySelector('.room-row.active') || list.querySelector('.scene-row.active');
  if (row) row.scrollIntoView({ block: 'nearest' });
}

function confirmDiscard() {
  if (!state.dirty) return true;
  return window.confirm('Discard the unsaved changes to this actor list?');
}

async function openSelection(sceneKey, roomName, symbol) {
  const scene = findScene(sceneKey);
  if (!scene) return;

  const room =
    (roomName && scene.rooms.find((candidate) => candidate.name === roomName)) ||
    scene.rooms[0];
  if (!room) return;

  state.sceneKey = scene.key;
  state.room = room.name;
  state.lists = room.lists;
  state.info = null;
  state.entries = [];
  state.selected = -1;
  state.savedSignature = '[]';
  state.dirty = false;

  const target =
    (symbol && room.lists.find((list) => list.symbol === symbol)) ||
    room.lists.find((list) => list.headers.includes(0)) ||
    room.lists[0];

  renderSidebar();
  requestAnimationFrame(scrollActiveIntoView);
  updateInspector();
  syncListSelect();

  if (target) {
    await loadList(target.symbol, { fit: true });
  } else {
    state.symbol = null;
    updateInspector();
    draw();
  }
}

async function loadList(symbol, { fit = true } = {}) {
  if (!state.sceneKey || !state.room || !symbol) return;
  state.loading = true;
  updateDirtyUi();

  try {
    const query = new URLSearchParams({
      scene: state.sceneKey,
      room: state.room,
      symbol,
    });
    const data = await api('/api/list?' + query.toString());
    state.info = data;
    state.symbol = symbol;
    state.entries = (data.entries || []).map(normalizeEntry);
    state.selected = state.entries.length ? 0 : -1;
    state.savedSignature = signature();
    state.dirty = false;
    state.hover = -1;

    try {
      localStorage.setItem(
        STORAGE_KEY,
        JSON.stringify({ scene: state.sceneKey, room: state.room, symbol })
      );
    } catch (error) {
      /* private mode */
    }

    syncListSelect();
    updateInspector();
    if (fit) {
      requestAnimationFrame(() => fitView());
    } else {
      draw();
    }
  } catch (error) {
    toast(error.message, 'bad');
    throw error;
  } finally {
    state.loading = false;
    updateDirtyUi();
  }
}

function normalizeEntry(entry) {
  return {
    actor: entry.actor,
    pos: entry.pos.map((value) => Number(value)),
    rot: entry.rot.map((value) => Number(value)),
    params:
      entry.params === null || entry.params === undefined
        ? null
        : Number(entry.params) & 0xffff,
    paramsRaw: entry.paramsRaw || null,
  };
}

function syncListSelect() {
  const select = $('#listSelect');
  select.disabled = !state.lists.length;
  const fragment = document.createDocumentFragment();
  for (const list of state.lists) {
    const option = document.createElement('option');
    option.value = list.symbol;
    const count = list.length === null || list.length === undefined ? '?' : list.length;
    option.textContent =
      `${capitalize(list.headerLabel)} · ${count} actor${count === 1 ? '' : 's'}` +
      (list.edited ? ' · edited' : '');
    if (list.symbol === state.symbol) option.selected = true;
    fragment.appendChild(option);
  }
  select.replaceChildren(fragment);
}

/* -------------------------------------------------------------- inspector */

function updateInspector() {
  const scene = findScene(state.sceneKey);
  const roomMatch = state.room ? /_room_(\d+)$/.exec(state.room) : null;

  $('#roomTitle').textContent =
    scene && state.room
      ? `${scene.name} · ${roomMatch ? 'Room ' + roomMatch[1] : state.room}`
      : 'No room selected';
  $('#roomSub').textContent = state.symbol
    ? state.symbol
    : state.room
      ? 'loading…'
      : '—';
  $('#entryCount').textContent = state.entries.length
    ? `${state.entries.length} in list`
    : '';
  updateListMeta();
  $('#btnAdd').disabled = !state.symbol || !state.addActor;

  updateDirtyUi();
  renderEntryList();
  renderDetail();
  updateCanvasEmpty();
}

function updateListMeta() {
  $('#listHint').textContent = state.info
    ? state.info.file + (state.info.edited ? ' · saved edit' : '')
    : '';
  $('#btnRevert').disabled = !state.info || !state.info.edited;
}

function updateDirtyUi() {
  state.dirty = state.symbol ? signature() !== state.savedSignature : false;
  $('#dirtyBadge').classList.toggle('hidden', !state.dirty);
  $('#btnSave').disabled = !state.dirty || state.loading;
  $('#btnSave').textContent = state.dirty ? 'Save changes' : 'Saved';
}

function markEdited() {
  updateDirtyUi();
}

function renderEntryList() {
  const container = $('#entryList');
  const fragment = document.createDocumentFragment();
  state.entries.forEach((entry, index) => {
    const row = document.createElement('button');
    row.type = 'button';
    row.className = 'entry-row' + (index === state.selected ? ' active' : '');
    row.dataset.index = String(index);

    const idx = document.createElement('span');
    idx.className = 'idx';
    idx.textContent = String(index);

    const swatch = document.createElement('span');
    swatch.className = 'swatch';
    swatch.style.background = colorFor(entry.actor);

    const name = document.createElement('span');
    name.className = 'name';
    name.textContent = actorDisplayName(entry.actor);

    const coords = document.createElement('span');
    coords.className = 'coords';
    coords.textContent = `${entry.pos[0]}, ${entry.pos[2]}`;

    row.append(idx, swatch, name, coords);
    fragment.appendChild(row);
  });

  if (!state.entries.length) {
    const empty = document.createElement('div');
    empty.className = 'empty';
    empty.style.padding = '8px 4px';
    empty.textContent = state.symbol ? 'This list has no actors.' : 'No actor list loaded.';
    fragment.appendChild(empty);
  }

  container.replaceChildren(fragment);
}

function selectEntry(index) {
  const valid = Number.isInteger(index) && index >= 0 && index < state.entries.length;
  state.selected = valid ? index : -1;

  $$('#entryList .entry-row').forEach((row) => {
    row.classList.toggle('active', Number(row.dataset.index) === state.selected);
  });

  renderDetail();
  draw();
  if (state.selected >= 0) {
    const row = $(`#entryList .entry-row[data-index="${state.selected}"]`);
    if (row) row.scrollIntoView({ block: 'nearest' });
  }
}

function renderDetail() {
  const box = $('#detail');
  const entry = selectedEntry();
  if (!entry) {
    box.className = 'detail empty';
    box.textContent = state.symbol
      ? 'Select an actor to edit it.'
      : 'Select a room and actor list to begin.';
    state.detailRefs = null;
    return;
  }

  box.className = 'detail';
  box.innerHTML = `
    <div class="detail-head">
      <span class="swatch" id="detailSwatch"></span>
      <span class="idx" id="detailIdx"></span>
      <span style="flex:1"></span>
      <button id="btnMoveUp" title="Move earlier in the list">↑</button>
      <button id="btnMoveDown" title="Move later in the list">↓</button>
    </div>
    <div class="field">
      <label>Actor</label>
      <input id="detailActorSearch" class="picker-search" type="search" placeholder="Filter actors…" autocomplete="off" />
      <select id="detailActor"></select>
    </div>
    <div class="field">
      <label>Position (world units)</label>
      <div class="field-grid">
        <label>X</label><input id="posX" type="number" step="1" />
        <label>Y</label><input id="posY" type="number" step="1" />
        <label>Z</label><input id="posZ" type="number" step="1" />
      </div>
    </div>
    <div class="field">
      <label>Rotation (binary angle)</label>
      <div class="field-grid">
        <label>X</label><input id="rotX" />
        <label>Y</label><input id="rotY" />
        <label>Z</label><input id="rotZ" />
      </div>
      <div class="hint" id="rotHint"></div>
    </div>
    <div class="field">
      <label>Params</label>
      <input id="params" placeholder="0x0000" />
      <div class="hint" id="paramHint"></div>
    </div>
    <div class="btn-row">
      <button id="btnDuplicate">Duplicate</button>
      <button id="btnDelete" class="danger">Delete</button>
    </div>
  `;

  state.detailRefs = {
    swatch: $('#detailSwatch'),
    index: $('#detailIdx'),
    actorSelect: $('#detailActor'),
    actorSearch: $('#detailActorSearch'),
    pos: [$('#posX'), $('#posY'), $('#posZ')],
    rot: [$('#rotX'), $('#rotY'), $('#rotZ')],
    params: $('#params'),
    rotHint: $('#rotHint'),
    paramHint: $('#paramHint'),
  };

  fillActorSelect(state.detailRefs.actorSelect, '', entry.actor);

  state.detailRefs.actorSearch.addEventListener('input', () => {
    const current = selectedEntry();
    if (!current) return;
    fillActorSelect(
      state.detailRefs.actorSelect,
      state.detailRefs.actorSearch.value,
      current.actor
    );
  });

  state.detailRefs.actorSelect.addEventListener('change', () => {
    const current = selectedEntry();
    if (!current) return;
    current.actor = state.detailRefs.actorSelect.value;
    current.paramsRaw = null;
    refreshAfterStructureChange();
  });

  state.detailRefs.pos.forEach((input, axis) => {
    input.addEventListener('input', () => {
      const current = selectedEntry();
      if (!current) return;
      const raw = input.value;
      if (raw === '' || raw === '-') return;
      const value = Number(raw);
      if (!Number.isFinite(value)) return;
      current.pos[axis] = clampS16(Math.round(value));
      markEdited();
      updateRowCoords(state.selected);
      draw();
    });
    input.addEventListener('change', () => {
      const current = selectedEntry();
      if (!current) return;
      const value = Math.round(Number(input.value));
      current.pos[axis] = Number.isFinite(value) ? clampS16(value) : current.pos[axis];
      syncDetailValues();
      updateRowCoords(state.selected);
      markEdited();
      draw();
    });
  });

  state.detailRefs.rot.forEach((input, axis) => {
    input.addEventListener('change', () => {
      const current = selectedEntry();
      if (!current) return;
      const value = parseLooseInt(input.value);
      if (!Number.isFinite(value)) {
        syncDetailValues();
        return;
      }
      current.rot[axis] = clampS16(value);
      syncDetailValues();
      markEdited();
      draw();
    });
  });

  state.detailRefs.params.addEventListener('change', () => {
    const current = selectedEntry();
    if (!current) return;
    const raw = state.detailRefs.params.value.trim();
    if (!raw) {
      current.params = null;
    } else {
      const value = parseLooseInt(raw);
      if (!Number.isFinite(value) || value < 0 || value > 0xffff) {
        toast('Params must be between 0x0000 and 0xFFFF.', 'bad');
        syncDetailValues();
        return;
      }
      current.params = value;
      current.paramsRaw = null;
    }
    syncDetailValues();
    markEdited();
  });

  $('#btnMoveUp').addEventListener('click', () => moveSelected(-1));
  $('#btnMoveDown').addEventListener('click', () => moveSelected(1));
  $('#btnDuplicate').addEventListener('click', duplicateSelected);
  $('#btnDelete').addEventListener('click', deleteSelected);

  syncDetailValues();
}

function refreshAfterStructureChange() {
  renderEntryList();
  renderDetail();
  markEdited();
  draw();
  if (state.selected >= 0) {
    const row = $(`#entryList .entry-row[data-index="${state.selected}"]`);
    if (row) row.scrollIntoView({ block: 'nearest' });
  }
}

function syncDetailValues() {
  const entry = selectedEntry();
  const refs = state.detailRefs;
  if (!entry || !refs) return;

  const assign = (input, value) => {
    if (input && document.activeElement !== input) input.value = value;
  };

  refs.swatch.style.background = colorFor(entry.actor);
  refs.index.textContent = `#${state.selected}`;

  if (refs.actorSelect.value !== entry.actor) {
    fillActorSelect(refs.actorSelect, refs.actorSearch.value, entry.actor);
  }

  assign(refs.pos[0], entry.pos[0]);
  assign(refs.pos[1], entry.pos[1]);
  assign(refs.pos[2], entry.pos[2]);
  assign(refs.rot[0], hex16(entry.rot[0]));
  assign(refs.rot[1], hex16(entry.rot[1]));
  assign(refs.rot[2], hex16(entry.rot[2]));

  if (entry.params === null) {
    assign(refs.params, '');
    refs.paramHint.textContent = 'raw expression in the C file, left untouched';
  } else {
    assign(refs.params, '0x' + entry.params.toString(16).toUpperCase().padStart(4, '0'));
    const signed = entry.params >= 0x8000 ? entry.params - 0x10000 : entry.params;
    refs.paramHint.textContent =
      `0x${entry.params.toString(16).toUpperCase().padStart(4, '0')} · signed ${signed}`;
  }

  refs.rotHint.textContent =
    `yaw ${degrees(entry.rot[1])}°  ·  ${entry.rot.map((value) => hex16(value)).join('  ')}`;
}

function updateRowCoords(index) {
  const row = $(`#entryList .entry-row[data-index="${index}"]`);
  const entry = state.entries[index];
  if (!row || !entry) return;
  const coords = $('.coords', row);
  if (coords) coords.textContent = `${entry.pos[0]}, ${entry.pos[2]}`;
}

function moveSelected(direction) {
  const from = state.selected;
  const to = from + direction;
  if (from < 0 || to < 0 || to >= state.entries.length) return;
  const [entry] = state.entries.splice(from, 1);
  state.entries.splice(to, 0, entry);
  state.selected = to;
  refreshAfterStructureChange();
}

function duplicateSelected() {
  const entry = selectedEntry();
  if (!entry) return;
  const copy = {
    actor: entry.actor,
    pos: entry.pos.slice(),
    rot: entry.rot.slice(),
    params: entry.params,
    paramsRaw: entry.paramsRaw,
  };
  state.entries.splice(state.selected + 1, 0, copy);
  state.selected += 1;
  refreshAfterStructureChange();
}

function deleteSelected() {
  if (state.selected < 0) return;
  if (state.entries.length === 1) {
    toast('An actor list must keep at least one actor.', 'bad');
    return;
  }
  state.entries.splice(state.selected, 1);
  state.selected = Math.min(state.selected, state.entries.length - 1);
  refreshAfterStructureChange();
}

/* --------------------------------------------------------- actor pickers */

function actorLabel(actor) {
  const short = shortActor(actor.enum);
  if (actor.kind === 'unset') return `${short}  (unset)`;
  const description = actor.description || '';
  if (!description || description === short) return short;
  if (description !== actor.overlay) return `${description}  (${short})`;
  return `${short}  — ${description}`;
}

function actorDisplayName(actorEnum) {
  const actor = state.actorByEnum.get(actorEnum);
  if (actor && actor.kind !== 'unset' && actor.description && actor.description !== actor.overlay) {
    return actor.description;
  }
  return shortActor(actorEnum);
}

function fillActorSelect(select, filter, selectedValue) {
  const query = (filter || '').trim().toLowerCase();
  const fragment = document.createDocumentFragment();
  let hasSelected = false;

  for (const actor of state.actors) {
    if (query) {
      const haystack = `${actor.enum} ${actor.overlay} ${actor.description}`.toLowerCase();
      if (!haystack.includes(query)) continue;
    } else if (actor.kind === 'unset' && actor.enum !== selectedValue) {
      continue;
    }
    const option = document.createElement('option');
    option.value = actor.enum;
    option.textContent = actorLabel(actor);
    if (actor.enum === selectedValue) hasSelected = true;
    fragment.appendChild(option);
  }

  if (selectedValue && !hasSelected) {
    const option = document.createElement('option');
    option.value = selectedValue;
    option.textContent = shortActor(selectedValue);
    fragment.appendChild(option);
  }

  select.replaceChildren(fragment);
  if (selectedValue) select.value = selectedValue;
}

function fillAddActorSelect() {
  const select = $('#addSelect');
  const previous = state.addActor;
  fillActorSelect(select, $('#addSearch').value, previous);
  if (!select.value && select.options.length) select.selectedIndex = 0;
  state.addActor = select.value || null;
  $('#btnAdd').disabled = !state.addActor || !state.symbol;
}

/* ----------------------------------------------------------------- canvas */

const canvas = $('#canvas');
const ctx = canvas.getContext('2d');
let cw = 0;
let ch = 0;
let dpr = 1;
let drag = null;

function resizeCanvas() {
  const rect = canvas.getBoundingClientRect();
  cw = Math.max(1, Math.round(rect.width));
  ch = Math.max(1, Math.round(rect.height));
  dpr = window.devicePixelRatio || 1;
  canvas.width = Math.max(1, Math.round(cw * dpr));
  canvas.height = Math.max(1, Math.round(ch * dpr));
  draw();
}

function w2sX(x) {
  return cw / 2 + (x - state.view.cx) * state.view.scale;
}

function w2sZ(z) {
  return ch / 2 + (z - state.view.cz) * state.view.scale;
}

function s2wX(sx) {
  return state.view.cx + (sx - cw / 2) / state.view.scale;
}

function s2wZ(sy) {
  return state.view.cz + (sy - ch / 2) / state.view.scale;
}

function canvasPoint(event) {
  const rect = canvas.getBoundingClientRect();
  return { x: event.clientX - rect.left, y: event.clientY - rect.top };
}

function fitView() {
  if (cw < 10 || ch < 10) return;

  let minX = Infinity;
  let maxX = -Infinity;
  let minZ = Infinity;
  let maxZ = -Infinity;
  for (const entry of state.entries) {
    minX = Math.min(minX, entry.pos[0]);
    maxX = Math.max(maxX, entry.pos[0]);
    minZ = Math.min(minZ, entry.pos[2]);
    maxZ = Math.max(maxZ, entry.pos[2]);
  }
  if (!Number.isFinite(minX)) {
    minX = -600;
    maxX = 600;
    minZ = -600;
    maxZ = 600;
  }

  const pad = 70;
  const spanX = Math.max(maxX - minX, 240);
  const spanZ = Math.max(maxZ - minZ, 240);
  const scale = Math.min((cw - pad * 2) / spanX, (ch - pad * 2) / spanZ);
  state.view.scale = Math.max(0.002, Math.min(40, scale || 0.2));
  state.view.cx = (minX + maxX) / 2;
  state.view.cz = (minZ + maxZ) / 2;
  draw();
}

function centerOnSelection() {
  const entry = selectedEntry();
  if (!entry) {
    fitView();
    return;
  }
  state.view.cx = entry.pos[0];
  state.view.cz = entry.pos[2];
  draw();
}

function gridStep() {
  const target = 84 / state.view.scale;
  const power = Math.pow(10, Math.floor(Math.log10(Math.max(target, 1e-6))));
  const normalized = target / power;
  const multiplier = normalized <= 1 ? 1 : normalized <= 2 ? 2 : normalized <= 5 ? 5 : 10;
  return Math.max(multiplier * power, 1e-4);
}

function draw() {
  if (cw < 2 || ch < 2) return;
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, cw, ch);
  ctx.fillStyle = '#0d1118';
  ctx.fillRect(0, 0, cw, ch);

  drawGrid();

  if (!state.symbol) return;

  state.entries.forEach((entry, index) => {
    if (index === state.selected) return;
    drawEntry(entry, index, false, index === state.hover);
  });

  const entry = selectedEntry();
  if (entry) drawSelection(entry, state.selected);
}

function drawGrid() {
  const step = gridStep();
  const left = s2wX(0);
  const right = s2wX(cw);
  const top = s2wZ(0);
  const bottom = s2wZ(ch);

  const startX = Math.floor(left / step) * step;
  const startZ = Math.floor(top / step) * step;

  ctx.lineWidth = 1;
  for (let x = startX; x <= right; x += step) {
    const sx = Math.round(w2sX(x)) + 0.5;
    ctx.strokeStyle = Math.abs(x) < step * 0.5 ? '#33425d' : '#1a2130';
    ctx.beginPath();
    ctx.moveTo(sx, 0);
    ctx.lineTo(sx, ch);
    ctx.stroke();
  }
  for (let z = startZ; z <= bottom; z += step) {
    const sy = Math.round(w2sZ(z)) + 0.5;
    ctx.strokeStyle = Math.abs(z) < step * 0.5 ? '#33425d' : '#1a2130';
    ctx.beginPath();
    ctx.moveTo(0, sy);
    ctx.lineTo(cw, sy);
    ctx.stroke();
  }

  const spacing = step * state.view.scale;
  if (spacing < 46) return;
  const labelEvery = Math.max(1, Math.ceil(58 / spacing));

  ctx.fillStyle = '#5a667c';
  ctx.font = '10px "Cascadia Mono", Consolas, ui-monospace, monospace';
  ctx.textBaseline = 'alphabetic';

  let counter = 0;
  for (let x = startX; x <= right; x += step) {
    if (counter++ % labelEvery === 0) {
      const sx = w2sX(x);
      if (sx > 24 && sx < cw - 8) {
        ctx.fillText(String(Math.round(x)), sx + 3, 12);
      }
    }
  }

  counter = 0;
  for (let z = startZ; z <= bottom; z += step) {
    if (counter++ % labelEvery === 0) {
      const sy = w2sZ(z);
      if (sy > 20 && sy < ch - 6) {
        ctx.fillText(String(Math.round(z)), 5, sy - 3);
      }
    }
  }
}

function drawEntry(entry, index, selected, hovered) {
  const sx = w2sX(entry.pos[0]);
  const sy = w2sZ(entry.pos[2]);
  if (sx < -30 || sy < -30 || sx > cw + 30 || sy > ch + 30) return;

  const color = colorFor(entry.actor);
  const radius = selected ? 7 : hovered ? 6 : 5;

  if (selected) {
    ctx.beginPath();
    ctx.arc(sx, sy, radius + 4.5, 0, TAU);
    ctx.strokeStyle = 'rgba(255,255,255,0.75)';
    ctx.lineWidth = 1.5;
    ctx.stroke();
  }

  ctx.beginPath();
  ctx.arc(sx, sy, radius, 0, TAU);
  ctx.fillStyle = color;
  ctx.fill();
  ctx.strokeStyle = 'rgba(0,0,0,0.5)';
  ctx.lineWidth = 1;
  ctx.stroke();

  if (selected) {
    const yaw = (entry.rot[1] * Math.PI) / 32768;
    ctx.beginPath();
    ctx.moveTo(sx, sy);
    ctx.lineTo(sx + Math.sin(yaw) * 18, sy - Math.cos(yaw) * 18);
    ctx.strokeStyle = 'rgba(255,255,255,0.9)';
    ctx.lineWidth = 1.6;
    ctx.stroke();
  }

  const showLabel = $('#labelToggle').checked || selected || hovered;
  if (!showLabel) return;

  const label = `${index} ${actorDisplayName(entry.actor)}`;
  ctx.font = '10.5px "Cascadia Mono", Consolas, ui-monospace, monospace';
  const width = ctx.measureText(label).width;
  const tx = sx + 10;
  const ty = sy - 9;
  ctx.fillStyle = 'rgba(9,12,18,0.78)';
  ctx.fillRect(tx - 3, ty - 10, width + 6, 14);
  ctx.fillStyle = selected ? '#ffffff' : '#c2ccdd';
  ctx.fillText(label, tx, ty);
}

function drawSelection(entry, index) {
  const sx = w2sX(entry.pos[0]);
  const sy = w2sZ(entry.pos[2]);

  ctx.save();
  ctx.setLineDash([4, 4]);
  ctx.strokeStyle = 'rgba(95,176,255,0.35)';
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(0, Math.round(sy) + 0.5);
  ctx.lineTo(cw, Math.round(sy) + 0.5);
  ctx.moveTo(Math.round(sx) + 0.5, 0);
  ctx.lineTo(Math.round(sx) + 0.5, ch);
  ctx.stroke();
  ctx.restore();

  drawEntry(entry, index, true, true);

  ctx.font = '11px "Cascadia Mono", Consolas, ui-monospace, monospace';
  ctx.fillStyle = '#8fb9dd';
  const label = `X ${entry.pos[0]}  Y ${entry.pos[1]}  Z ${entry.pos[2]}`;
  const width = ctx.measureText(label).width;
  const bx = Math.min(Math.max(sx + 12, 6), cw - width - 12);
  const by = Math.min(Math.max(sy + 16, 18), ch - 8);
  ctx.fillStyle = 'rgba(9,12,18,0.8)';
  ctx.fillRect(bx - 4, by - 11, width + 8, 15);
  ctx.fillText(label, bx, by);
}

function pickEntry(sx, sy) {
  let best = -1;
  let bestDistance = 12 * 12;
  state.entries.forEach((entry, index) => {
    const dx = w2sX(entry.pos[0]) - sx;
    const dy = w2sZ(entry.pos[2]) - sy;
    const distance = dx * dx + dy * dy;
    if (distance <= bestDistance) {
      bestDistance = distance;
      best = index;
    }
  });
  return best;
}

function updateCanvasEmpty() {
  $('#canvasEmpty').classList.toggle('hidden', Boolean(state.symbol));
}

function updateHover(position) {
  const hit = state.symbol ? pickEntry(position.x, position.y) : -1;
  if (hit !== state.hover) {
    state.hover = hit;
    draw();
  }
}

function updateCursorInfo(position) {
  const info = $('#canvasInfo');
  if (!position) {
    info.textContent = state.symbol
      ? `grid ${gridStep().toLocaleString()} units · drag to move`
      : '';
    return;
  }
  const x = Math.round(s2wX(position.x));
  const z = Math.round(s2wZ(position.y));
  info.textContent = `x ${x} · z ${z} · grid ${gridStep().toLocaleString()}`;
}

function addActorAt(x, z, y = null) {
  if (!state.symbol) return;
  const actor = state.addActor || $('#addSelect').value;
  if (!actor) {
    toast('Pick an actor in the “Add actor” list first.', 'bad');
    return;
  }
  const baseY = y === null ? (selectedEntry()?.pos[1] ?? 0) : y;
  state.entries.push({
    actor,
    pos: [clampS16(Math.round(x)), clampS16(Math.round(baseY)), clampS16(Math.round(z))],
    rot: [0, 0, 0],
    params: 0,
    paramsRaw: null,
  });
  state.selected = state.entries.length - 1;
  renderEntryList();
  renderDetail();
  markEdited();
  draw();
  const row = $(`#entryList .entry-row[data-index="${state.selected}"]`);
  if (row) row.scrollIntoView({ block: 'nearest' });
}

/* ---------------------------------------------------------- canvas inputs */

function bindCanvasEvents() {
  canvas.addEventListener('contextmenu', (event) => event.preventDefault());

  canvas.addEventListener('pointerdown', (event) => {
    if (!state.symbol) return;
    canvas.setPointerCapture?.(event.pointerId);
    const position = canvasPoint(event);

    if (event.button === 0 && !event.altKey) {
      const hit = pickEntry(position.x, position.y);
      if (hit >= 0) {
        selectEntry(hit);
        const entry = state.entries[hit];
        drag = {
          mode: 'move',
          index: hit,
          startX: position.x,
          startY: position.y,
          origin: [entry.pos[0], entry.pos[2]],
          moved: false,
        };
        return;
      }
    }

    drag = {
      mode: 'pan',
      startX: position.x,
      startY: position.y,
      viewX: state.view.cx,
      viewZ: state.view.cz,
      moved: false,
    };
    canvas.style.cursor = 'grabbing';
  });

  canvas.addEventListener('pointermove', (event) => {
    const position = canvasPoint(event);
    updateCursorInfo(position);

    if (!drag) {
      updateHover(position);
      return;
    }

    const dx = position.x - drag.startX;
    const dy = position.y - drag.startY;
    if (Math.abs(dx) + Math.abs(dy) > 2) drag.moved = true;

    if (drag.mode === 'pan') {
      state.view.cx = drag.viewX - dx / state.view.scale;
      state.view.cz = drag.viewZ - dy / state.view.scale;
      draw();
      return;
    }

    const entry = state.entries[drag.index];
    if (!entry) return;
    let x = drag.origin[0] + dx / state.view.scale;
    let z = drag.origin[1] + dy / state.view.scale;
    if ($('#snapToggle').checked && !event.altKey) {
      x = Math.round(x / 10) * 10;
      z = Math.round(z / 10) * 10;
    }
    entry.pos[0] = clampS16(Math.round(x));
    entry.pos[2] = clampS16(Math.round(z));
    syncDetailValues();
    updateRowCoords(drag.index);
    markEdited();
    draw();
  });

  const endDrag = () => {
    if (drag && drag.mode === 'pan' && !drag.moved) {
      selectEntry(-1);
    }
    drag = null;
    canvas.style.cursor = 'crosshair';
  };

  canvas.addEventListener('pointerup', endDrag);
  canvas.addEventListener('pointercancel', endDrag);
  canvas.addEventListener('pointerleave', () => {
    if (!drag) {
      state.hover = -1;
      updateCursorInfo(null);
      draw();
    }
  });

  canvas.addEventListener('wheel', (event) => {
    if (!state.symbol) return;
    event.preventDefault();
    const position = canvasPoint(event);
    const wx = s2wX(position.x);
    const wz = s2wZ(position.y);
    const factor = Math.exp(-event.deltaY * 0.0015);
    state.view.scale = Math.max(0.002, Math.min(80, state.view.scale * factor));
    state.view.cx = wx - (position.x - cw / 2) / state.view.scale;
    state.view.cz = wz - (position.y - ch / 2) / state.view.scale;
    draw();
  }, { passive: false });

  canvas.addEventListener('dblclick', (event) => {
    if (!state.symbol) return;
    const position = canvasPoint(event);
    if (pickEntry(position.x, position.y) >= 0) return;
    addActorAt(s2wX(position.x), s2wZ(position.y));
  });
}

/* --------------------------------------------------------------- actions */

async function saveList() {
  if (!state.symbol) return;
  if (!state.entries.length) {
    toast('Add at least one actor before saving.', 'bad');
    throw new Error('The actor list is empty.');
  }
  const payload = {
    scene: state.sceneKey,
    room: state.room,
    symbol: state.symbol,
    entries: state.entries.map((entry) => ({
      actor: entry.actor,
      pos: entry.pos,
      rot: entry.rot,
      params: entry.params,
      paramsRaw: entry.paramsRaw,
    })),
  };
  const result = await api('/api/list', payload);
  state.savedSignature = signature();
  state.info = { ...(state.info || {}), edited: true, length: result.length, updated: result.updated };
  for (const list of state.lists) {
    if (list.symbol === state.symbol) {
      list.edited = true;
      list.length = result.length;
    }
  }
  updateDirtyUi();
  updateListMeta();
  $('#entryCount').textContent = state.entries.length ? `${state.entries.length} in list` : '';
  syncListSelect();
  renderSidebar();
  toast(`Saved ${result.length} actor${result.length === 1 ? '' : 's'} to ${state.symbol}.`, 'ok');
  refreshStatus();
}

async function saveCurrentList() {
  try {
    await saveList();
  } catch (error) {
    if (error.message !== 'The actor list is empty.') toast(error.message, 'bad');
  }
}

async function revertList() {
  if (!state.symbol) return;
  if (!window.confirm('Restore this actor list to its original contents?')) return;
  try {
    const result = await api('/api/revert', {
      scene: state.sceneKey,
      room: state.room,
      symbol: state.symbol,
    });
    for (const list of state.lists) {
      if (list.symbol === state.symbol) {
        list.edited = false;
        list.length = result.length;
      }
    }
    await loadList(state.symbol, { fit: true });
    renderSidebar();
    toast('Reverted to the original actor list.', 'ok');
    refreshStatus();
  } catch (error) {
    toast(error.message, 'bad');
  }
}

async function applyEdits() {
  try {
    const result = await api('/api/reapply', {});
    const failures = (result.results || []).filter((item) => !item.ok);
    if (!result.results || !result.results.length) {
      toast('No saved edits to apply.', '');
    } else if (failures.length) {
      toast(`Applied ${result.results.length - failures.length} edit(s); ${failures.length} failed.`, 'bad');
      console.error(failures);
    } else {
      toast(`Applied ${result.results.length} saved edit(s) to extracted/.`, 'ok');
    }
    refreshStatus();
    if (state.sceneKey) await loadScenes({ preserveSelection: true });
  } catch (error) {
    toast(error.message, 'bad');
  }
}

/* -------------------------------------------------------------- build log */

function openLog(open) {
  $('#logPanel').classList.toggle('collapsed', !open);
  requestAnimationFrame(resizeCanvas);
}

function clearLog() {
  $('#buildLog').replaceChildren();
}

function appendLog(text, kind = '') {
  const pre = $('#buildLog');
  const atBottom = pre.scrollHeight - pre.scrollTop - pre.clientHeight < 60;
  const line = document.createElement('span');
  if (kind) line.className = kind;
  line.textContent = text + '\n';
  pre.appendChild(line);
  while (pre.childNodes.length > 5000) pre.removeChild(pre.firstChild);
  if (atBottom) pre.scrollTop = pre.scrollHeight;
}

function setLogState(text, kind = '') {
  const element = $('#logState');
  element.textContent = text;
  element.className = 'log-state' + (kind ? ' ' + kind : '');
}

async function startBuild() {
  if (state.dirty) {
    try {
      await saveList();
    } catch (error) {
      toast('Could not save changes before building: ' + error.message, 'bad');
      return;
    }
  }

  openLog(true);
  clearLog();
  setLogState('starting…');
  $('#btnBuild').dataset.running = '1';
  $('#btnBuild').disabled = true;
  $('#btnCancel').disabled = false;

  try {
    await api('/api/build', { clean: $('#cleanBuild').checked });
    pollBuild(0);
  } catch (error) {
    setLogState('failed', 'bad');
    $('#btnBuild').removeAttribute('data-running');
    $('#btnBuild').disabled = false;
    toast(error.message, 'bad');
  }
}

async function runSetup() {
  openLog(true);
  clearLog();
  setLogState('running make setup…');
  $('#btnBuild').dataset.running = '1';
  $('#btnBuild').disabled = true;
  try {
    await api('/api/setup', {});
    pollBuild(0);
  } catch (error) {
    setLogState('failed', 'bad');
    $('#btnBuild').removeAttribute('data-running');
    $('#btnBuild').disabled = false;
    toast(error.message, 'bad');
  }
}

async function pollBuild(since) {
  try {
    const data = await api(`/api/build?since=${since}`);
    for (const line of data.lines || []) {
      appendLog(line, /^\[apply\].*FAILED|error|Error/.test(line) ? 'bad' : '');
    }
    if (data.running) {
      setLogState(`running · ${data.target}`);
      state.buildTimer = setTimeout(() => pollBuild(data.next), 450);
      return;
    }

    state.buildTimer = null;
    $('#btnBuild').removeAttribute('data-running');
    $('#btnBuild').disabled = false;
    $('#btnCancel').disabled = true;
    setLogState(data.ok ? 'succeeded' : 'failed', data.ok ? 'ok' : 'bad');
    appendLog(data.ok ? '✔ Build succeeded.' : '✖ Build failed.', data.ok ? 'ok' : 'bad');
    if (data.ok) {
      toast('ROM built successfully.', 'ok');
    } else {
      toast('Build failed — see the log.', 'bad');
    }
    await refreshStatus();
    if (state.sceneKey) await loadScenes({ preserveSelection: true });
  } catch (error) {
    state.buildTimer = setTimeout(() => pollBuild(since), 1200);
  }
}

async function cancelBuild() {
  try {
    await api('/api/cancel', {});
    setLogState('cancelling…');
  } catch (error) {
    toast(error.message, 'bad');
  }
}

/* ---------------------------------------------------------------- events */

function bindEvents() {
  bindCanvasEvents();

  const observer = new ResizeObserver(() => resizeCanvas());
  observer.observe(canvas.parentElement);

  $('#sceneSearch').addEventListener('input', renderSidebar);

  $('#listSelect').addEventListener('change', (event) => {
    if (!confirmDiscard()) {
      event.target.value = state.symbol || '';
      return;
    }
    loadList(event.target.value, { fit: true }).catch(() => {});
  });

  $('#btnSave').addEventListener('click', saveCurrentList);
  $('#btnRevert').addEventListener('click', revertList);
  $('#btnApply').addEventListener('click', applyEdits);
  $('#btnBuild').addEventListener('click', startBuild);
  $('#btnSetup').addEventListener('click', runSetup);
  $('#btnLog').addEventListener('click', () => openLog($('#logPanel').classList.contains('collapsed')));
  $('#btnCloseLog').addEventListener('click', () => openLog(false));
  $('#btnCancel').addEventListener('click', cancelBuild);

  $('#btnFit').addEventListener('click', fitView);
  $('#btnCenter').addEventListener('click', centerOnSelection);

  $('#addSearch').addEventListener('input', fillAddActorSelect);
  $('#addSelect').addEventListener('change', () => {
    state.addActor = $('#addSelect').value || null;
    $('#btnAdd').disabled = !state.addActor || !state.symbol;
  });
  $('#btnAdd').addEventListener('click', () => {
    addActorAt(state.view.cx, state.view.cz);
  });

  $('#entryList').addEventListener('click', (event) => {
    const row = event.target.closest('.entry-row');
    if (!row) return;
    selectEntry(Number(row.dataset.index));
  });

  document.addEventListener('keydown', (event) => {
    const tag = (event.target && event.target.tagName) || '';
    const typing = /^(INPUT|SELECT|TEXTAREA)$/.test(tag);

    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 's') {
      event.preventDefault();
      saveCurrentList();
      return;
    }

    if (typing) return;

    if (event.key === 'Delete' || event.key === 'Backspace') {
      event.preventDefault();
      deleteSelected();
      return;
    }

    if (event.key === 'Escape') {
      selectEntry(-1);
      return;
    }

    if (event.key.toLowerCase() === 'f') {
      fitView();
      return;
    }

    const entry = selectedEntry();
    if (entry && event.key.startsWith('Arrow')) {
      event.preventDefault();
      const step = event.shiftKey ? 100 : 10;
      if (event.key === 'ArrowLeft') entry.pos[0] = clampS16(entry.pos[0] - step);
      if (event.key === 'ArrowRight') entry.pos[0] = clampS16(entry.pos[0] + step);
      if (event.key === 'ArrowUp') entry.pos[2] = clampS16(entry.pos[2] - step);
      if (event.key === 'ArrowDown') entry.pos[2] = clampS16(entry.pos[2] + step);
      syncDetailValues();
      updateRowCoords(state.selected);
      markEdited();
      draw();
    }
  });

  window.addEventListener('beforeunload', (event) => {
    if (!state.dirty) return;
    event.preventDefault();
    event.returnValue = '';
  });

  updateCursorInfo(null);
}
