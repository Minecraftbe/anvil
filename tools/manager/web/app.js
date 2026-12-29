// No templates contain data from the game. This document is immutable.
// The bridge only transports revisions, control numbers and edited values.
const bridge = window.chrome.webview;
const app = document.getElementById('app');
const root = document.documentElement;
let revision = 0;
let config;
let activePage = '';
let activeDialog = null;
let returnFocus = null;
let sending = false;
let composing = false;
let searchTimer;
let pendingInput;
let selectedEntry = '';
let revealSelection = false;
// Keep the wide-window choice for this session. A narrow window can
// temporarily show the labels without changing the page underneath.
let railCollapsed = false;
let railOverlay = false;
const pages = new Map();
const folds = new Map();
const controls = new Map();
const reducedMotion = matchMedia('(prefers-reduced-motion: reduce)');

function el(tag, css = '', text = '') {
    const node = document.createElement(tag);
    if (css) node.className = css;
    if (text !== '') node.textContent = text;
    return node;
}

function append(parent, ...nodes) {
    for (const node of nodes) if (node) parent.append(node);
    return parent;
}

// Give short CJK sentences a natural break before splitting a word at
// the end of a line. A path or a long sentence can still wrap anywhere.
function sentences(node, text) {
    if (text?.includes('。')) {
        for (const part of text.split(/(?<=。)/u)) {
            if (part) node.append(el('span', 'phrase', part));
        }
    } else if (text) {
        node.textContent = text;
    }
    return node;
}

function copy(label, detail, css = 'copy') {
    return append(el('span', css), label && el('span', 'label', label), detail && el('span', 'detail', detail));
}

function title(label, glyph, css = '') {
    return append(el('h2', css), glyph && icon(glyph), el('span', '', label));
}

function identity(item) {
    // A catalog entry may come from the network. Only built-in artwork
    // can override the generic plug-in symbol. Never mask a status icon.
    const known = ['bellows', 'tongs', 'hamweard', 'mei'];
    const glyph = item.icon === 'plugin' && known.includes(item.catalog) ? item.catalog : item.icon;
    return append(el('div', 'identity'), icon(glyph), el('h3', '', item.label),
        item.detail && el('span', 'version', item.detail));
}

function mark() {
    return append(el('span', 'brand-mark'), icon('anvil'));
}

function control(item, css = '', tag = 'button') {
    const node = el(tag, css + (item.selected ? ' selected' : ''));
    if (tag === 'button') node.type = 'button';
    node.dataset.action = item.action;
    node.disabled = !!item.disabled;
    if (item.tip) node.title = item.tip;
    controls.set(item.action, item);
    return node;
}

function button(item) {
    const node = control(item, 'btn ' + (item.style || ''));
    if (item.detail) node.title = item.detail;
    return append(node, item.icon && icon(item.icon), el('span', 'label', item.label));
}

function nav(item) {
    const node = control(item, 'nav-item');
    if (item.selected) node.setAttribute('aria-current', 'page');
    if (item.detail) node.setAttribute('aria-description', item.detail);
    const count = item.count && el('span', 'badge ' + (item.style || ''), item.count);
    if (item.count > 99) {
        count.classList.add('many');
        node.setAttribute('aria-label', item.label + ' ' + item.count);
    }
    return append(node, icon(item.icon, item.selected), el('span', 'label', item.label), count);
}

function entry(item) {
    const node = control(item, 'entry');
    node.dataset.key = item.key || item.label;
    node.setAttribute('aria-pressed', !!item.selected);
    if (item.listed) node.setAttribute('aria-description', item.listed);
    const words = copy(item.label, item.detail);
    if (item.match) words.append(el('span', 'match-label', item.match));
    if (item.pending) words.prepend(el('span', 'pending-dot'));
    return append(node, item.icon && icon(item.icon), words, item.listed && icon('shield'));
}

function switched(item, label, state) {
    const node = control(item, item.kind === 'checkbox' ? 'checkbox' : 'switch');
    node.setAttribute('role', item.kind === 'checkbox' ? 'checkbox' : 'switch');
    node.setAttribute('aria-checked', !!item.selected);
    node.setAttribute('aria-label', label);
    const track = append(el('span', 'track'), append(el('span', 'thumb'), icon('check')));
    const words = copy(state || label, item.kind === 'module' ? '' : item.detail);
    return item.kind === 'checkbox' ? append(node, track, words) : append(node, words, track);
}

function option(item) {
    const node = control(item, item.kind);
    if (item.kind === 'chip') {
        node.setAttribute('aria-pressed', !!item.selected);
        if (item.detail) node.title = item.detail;
        return append(node, item.icon ? icon(item.icon) : item.selected && icon('check'), el('span', '', item.label));
    }
    node.setAttribute('role', 'radio');
    node.setAttribute('aria-checked', !!item.selected);
    const tick = append(el('span', 'tick'), icon('check'));
    if (item.kind === 'mode') {
        const preview = el('span', 'mode-preview ' + item.icon);
        const panel = () => append(el('span', 'mini-window'), el('span', 'mini-nav'),
            append(el('span', 'mini-page'), el('span', 'mini-hero'), el('span', 'mini-row'), el('span', 'mini-row')));
        append(preview, panel(), item.icon === 'system' && panel());
        return append(node, preview, append(el('span', 'mode-name'), el('span', '', item.label), tick));
    }
    if (item.kind === 'swatch') {
        const paint = el('span', 'paint');
        paint.dataset.accent = item.icon;
        return append(node, append(paint, tick), el('span', '', item.label));
    }
    if (item.kind === 'segment') {
        if (item.detail) node.title = item.detail;
        return append(node, item.selected && icon('check'), el('span', '', item.label));
    }
    const glyph = item.icon && append(el('span', 'choice-icon'), icon(item.icon));
    const words = copy(item.label);
    if (item.detail) words.append(sentences(el('span', 'detail'), item.detail));
    return append(node, glyph, words, el('span', 'radio-dot'));
}

function field(item) {
    const input = control(item, 'input', 'input');
    input.type = item.style === 'integer' || item.style === 'number' ? 'number' : item.style || 'text';
    input.value = item.value;
    input.spellcheck = false;
    input.autocomplete = 'off';
    input.setAttribute('aria-label', item.label);
    for (const attr of ['min', 'max', 'step']) if (item[attr] != null) input[attr] = item[attr];
    if (item.style === 'search') {
        input.placeholder = item.label;
        return append(el('label', 'search'), icon('search'), input, el('span', 'search-label', item.label));
    }
    input.placeholder = item.detail || '';
    return append(el('label', 'field ' + item.style), el('span', 'field-label', item.label), input);
}

function select(item) {
    const box = el('label', 'field select ' + (item.style || ''));
    const label = el('span', 'field-label', item.label);
    if (item.style === 'font') {
        const picker = control(item, 'input font-picker');
        picker.setAttribute('aria-haspopup', 'dialog');
        const value = item.options[item.value] || item.detail;
        picker.setAttribute('aria-label', item.label + ' ' + value);
        return append(box, label, append(picker, el('span', '', value), icon('down')));
    }
    const input = control(item, 'input', 'select');
    input.setAttribute('aria-label', item.label);
    if (item.value < 0) {
        const missing = new Option(item.detail || '?', '-1', true, true);
        missing.disabled = true;
        input.add(missing);
    }
    item.options.forEach((label, i) => input.add(new Option(label, String(i), false, i === item.value)));
    return append(box, label, input, icon('down'));
}

function openFonts(item, opener) {
    const modal = el('dialog', 'font-dialog');
    modal.setAttribute('aria-label', item.label);
    const search = el('input', 'input');
    search.type = 'search';
    search.placeholder = item.search;
    search.setAttribute('aria-label', item.search);
    const list = el('div', 'font-list');
    list.setAttribute('role', 'listbox');
    list.setAttribute('aria-label', item.label);
    const close = append(el('button', 'close'), icon('close'));
    close.setAttribute('aria-label', 'Esc');
    close.onclick = () => modal.close();
    let index = item.value;
    function populate() {
        const query = search.value.trim().toLocaleLowerCase();
        list.replaceChildren();
        item.options.forEach((name, i) => {
            if (!name.toLocaleLowerCase().includes(query)) return;
            const row = el('button', 'font-option');
            const sample = el('span', 'font-example', 'Aa');
            sample.setAttribute('aria-hidden', 'true');
            sample.style.fontFamily = JSON.stringify(name.split(' · ')[0]);
            append(row, sample, el('span', 'label', name));
            row.setAttribute('role', 'option');
            row.setAttribute('aria-selected', i === item.value);
            row.dataset.value = i;
            row.tabIndex = -1;
            if (i === item.value) row.append(icon('check'));
            row.onclick = () => {
                modal.close();
                if (opener.isConnected && controls.get(item.action)?.style === 'font') send(item.action, String(i));
            };
            list.append(row);
        });
        if (!list.childElementCount) list.append(el('p', 'muted', item.empty));
        index = Math.max(0, [...list.children].findIndex(node => Number(node.dataset.value) === item.value));
        if (list.children[index]?.matches('button')) {
            list.children[index].tabIndex = 0;
            if (modal.open) list.children[index].scrollIntoView({block: 'center'});
        }
    }
    search.oninput = populate;
    list.onfocusin = event => {
        for (const row of list.children) row.tabIndex = row === event.target ? 0 : -1;
        index = [...list.children].indexOf(event.target);
    };
    modal.onkeydown = event => {
        if (event.isComposing || !['ArrowUp', 'ArrowDown', 'Enter'].includes(event.key)) return;
        if (event.target === close || !list.querySelector('button')) return;
        event.preventDefault();
        if (event.key === 'Enter') list.children[index]?.click();
        else {
            if (event.target !== search) {
                index = Math.max(0, Math.min(list.childElementCount - 1, index + (event.key === 'ArrowUp' ? -1 : 1)));
            }
            list.children[index].focus();
        }
    };
    modal.onclose = () => modal.remove();
    append(modal, append(el('div', 'font-header'), title(item.label), close),
           append(el('label', 'search'), icon('search'), search), list);
    document.body.append(modal);
    populate();
    modal.showModal();
    search.focus();
    list.children[index]?.scrollIntoView({block: 'center'});
}

function hero(item) {
    const block = el('div', 'hero');
    const words = el('div', 'hero-copy');
    const art = document.getElementById('voyage').content.cloneNode(true);
    const label = append(el('span', 'hero-label'), icon(item.icon), el('span', '', config.label + ' ' + config.detail));
    append(words, label, el('h2', '', item.label), sentences(el('p'), item.detail));
    return append(block, art, words);
}

function welcome(header, content) {
    // Keep the title, folder prompt and version together even when no
    // store has registered a copy. Show the actual error before any action.
    const block = el('div', 'hero welcome');
    const words = el('div', 'hero-copy');
    const heading = header.querySelector('h1');
    heading.textContent = config.label;
    const label = append(el('span', 'hero-label'), icon('anvil'), el('span', '', config.detail));
    append(words, label, heading, content.querySelector(':scope > p:not(.muted)'));
    append(block, document.getElementById('voyage').content.cloneNode(true), words);
    const folders = el('div', 'folders');
    const appearance = content.querySelector(':scope > details');
    for (const child of [...content.children]) {
        if (child !== appearance) folders.append(child);
    }
    content.prepend(append(el('div', 'welcome-card'), block, folders));
    if (appearance) {
        const summary = appearance.querySelector('summary');
        const current = appearance.querySelector('.mode.selected .mode-name');
        summary.prepend(icon('Appearance'));
        if (current) summary.append(el('span', 'detail', current.textContent));
    }
}

function emptyState(item) {
    const badge = append(el('div', 'empty-icon'), icon(item.icon));
    return append(el('div', 'empty ' + (item.style || '')), badge, el('span', '', item.label));
}

function dataTable(items) {
    const table = el('table');
    let row;
    for (const item of items) {
        if (item.kind === 'button') {
            if (row) row.insertCell().append(button(item));
            continue;
        }
        row = table.insertRow();
        for (const text of item.cells) {
            const cell = el(item.kind === 'columns' ? 'th' : 'td', '', text);
            if (cell.tagName === 'TH') cell.scope = 'col';
            row.append(cell);
        }
    }
    return append(el('div', 'table-scroll'), table);
}

function chart(item) {
    const plot = el('figure', 'chart');
    for (const [index, row] of item.series.entries()) {
        const axis = el('div', 'axis');
        const scale = n => 100 * Math.min(1, Math.max(0, (n - item.lo) / (item.hi - item.lo)));
        if (row.min_ms != null) {
            const range = el('div', 'range');
            range.style.left = scale(row.min_ms) + '%';
            range.style.width = scale(row.max_ms) - scale(row.min_ms) + '%';
            const median = el('div', 'median');
            median.style.left = scale(row.median_ms) + '%';
            append(axis, range, median);
        }
        for (const ms of row.times_ms || []) {
            const dot = el('div', 'point');
            dot.style.left = scale(ms) + '%';
            axis.append(dot);
        }
        append(plot, el('span', '', index ? item.detail : item.label), axis);
    }
    plot.setAttribute('aria-hidden', 'true');
    return append(plot, el('span'), append(el('div', 'axis-labels'), el('span', '', item.first), el('span', '', item.last)));
}

// Group boundaries are generated by the presenter. Labels, IDs, links,
// logs and settings never become element names, selectors or HTML.
function sections(items) {
    const tree = [];
    const stack = [tree];
    const scopes = [[]];
    for (const item of items) {
        if (item.kind === 'end') {
            if (stack.length < 2) throw new Error('Unexpected group end');
            stack.pop();
            scopes.pop();
            continue;
        }
        stack.at(-1).push(item);
        if (['group', 'page', 'details', 'dialog', 'module'].includes(item.kind)) {
            item.children = [];
            stack.push(item.children);
            // A dialog has its own disclosures. Opening it must not change
            // the keys or scroll positions of the page behind it.
            item.scope = scopes.at(-1);
            const local = ['details', 'dialog', 'module'].includes(item.kind);
            scopes.push(local ? [...item.scope, item.id || item.label] : item.scope);
        }
    }
    if (stack.length !== 1) throw new Error('Missing group end');
    return tree;
}

function renderInto(node, items) {
    for (const item of items) {
        const child = renderItem(item);
        if (child) node.append(child);
    }
    return node;
}

function fold(item) {
    const module = item.kind === 'module';
    const node = el('details', item.style || '');
    const section = item.style === 'plugin-section';
    const key = JSON.stringify([activePage, item.scope, section ? '' : selectedEntry,
        item.id || item.label, module ? 'module' : 'details']);
    node.dataset.fold = key;
    node.open = folds.has(key) ? folds.get(key) : !!item.expanded;
    if (item.reveal && (revealSelection || !folds.has(key))) node.open = true;
    const header = append(el('summary'), icon('down'),
        module ? copy(item.label, item.detail) : el('span', 'label', item.label));
    if (!module && item.detail) header.append(el('span', 'total', item.detail));
    if (item.marks) {
        for (const mark of item.marks) header.append(append(el('span', 'issue'), icon(mark.icon), el('span', '', mark.count)));
    }
    const contents = renderInto(el('div', 'fold-body'), item.children);
    if (revealSelection && contents.querySelector('.setting.match, .module.match')) node.open = true;
    append(node, header, contents);
    if (!module) return node;
    header.title = item.id;
    return append(el('div', item.reveal ? 'module match' : 'module'), node,
        switched(item, item.label + ' ' + item.state, item.state));
}

// The shared C++ model determines the results. Mark the literal match
// with text nodes so punctuation, markup and file names remain plain text.
function markMatches(frame, query) {
    if (!query) return;
    const needle = query.toLowerCase();
    const labels = frame.querySelectorAll('.entry .label, .match-label, .detail-title h3, .module.match > details > summary .label, ' +
        '.setting.match .field-label, .setting.match .switch .label, .setting.match .help');
    for (const label of labels) {
        if (label.childElementCount) continue;
        const text = label.textContent;
        const start = text.toLowerCase().indexOf(needle);
        if (start < 0) continue;
        const end = start + query.length;
        label.replaceChildren(text.slice(0, start), el('mark', '', text.slice(start, end)), text.slice(end));
    }
}

function renderGroup(item) {
    if (item.style === 'table') return dataTable(item.children);
    const group = el('div', 'group ' + item.style);
    if (['choices', 'radio-list', 'modes', 'swatches', 'segments'].some(css => group.classList.contains(css))) {
        group.setAttribute('role', 'radiogroup');
    }
    if (item.label) group.append(title(item.label, item.icon));
    else if (item.icon) group.append(icon(item.icon));
    if (item.detail) group.append(el('p', 'detail', item.detail));
    renderInto(group, item.children);
    if (group.classList.contains('detail-title')) {
        const name = group.querySelector('h3')?.textContent;
        const toggle = group.querySelector('[role="switch"]');
        if (name && toggle) toggle.setAttribute('aria-label', name);
    }
    if (item.style === 'master' && group.firstElementChild?.classList.contains('search')) {
        const results = el('div', 'results');
        results.append(...[...group.children].slice(1));
        group.append(results);
    }
    if (group.classList.contains('licenses')) {
        for (const [id, name] of [['webview', 'Microsoft Edge WebView2 SDK'], ['noto', 'Noto Sans · SIL OFL 1.1']]) {
            const license = el('details');
            append(license, append(el('summary'), icon('down'), el('span', '', name)),
                document.getElementById(id + '-license').content.cloneNode(true));
            group.append(license);
        }
    }
    if (group.getAttribute('role') === 'radiogroup') {
        const radios = [...group.children].filter(n => n.getAttribute('role') === 'radio' && !n.disabled);
        const active = radios.find(n => n.classList.contains('selected')) || radios[0];
        for (const radio of radios) radio.tabIndex = radio === active ? 0 : -1;
    }
    for (const child of group.children) {
        if (child.getAttribute('role') !== 'radiogroup') continue;
        const heading = child.previousElementSibling;
        const name = heading?.matches('h2,h3') ? heading.textContent : item.label;
        if (name) child.setAttribute('aria-label', name);
    }
    return group;
}

function renderItem(item) {
    const {kind, label, detail, style = '', icon: glyph} = item;
    switch (kind) {
        case 'group': return renderGroup(item);
        case 'module': case 'details': return fold(item);
        case 'hero': return hero(item);
        case 'button': return button(item);
        case 'nav': return nav(item);
        case 'entry': return entry(item);
        case 'chip': case 'radio': case 'segment': case 'mode': case 'swatch': return option(item);
        case 'switch': case 'checkbox': return switched(item, label);
        case 'field': return field(item);
        case 'select': return select(item);
        case 'heading': return title(label, glyph);
        case 'strong': return el('strong', '', label);
        case 'divider': return el('hr');
        case 'text': return el('p', style, label);
        case 'quote': return el('blockquote', '', label);
        case 'tag': {
            const tag = el('span', 'tag ' + style, label);
            if (detail) {
                tag.title = detail;
                tag.tabIndex = 0;
                tag.setAttribute('aria-label', label + ' ' + detail);
            }
            return tag;
        }
        case 'brand': return append(el('div', 'product'), mark(), copy(label, detail));
        case 'identity': return identity(item);
        case 'metric': return append(el('div', 'metric ' + style), icon(glyph), el('b', '', label), el('span', '', detail));
        case 'activity': return append(el('div', 'activity ' + style), icon(glyph), copy(label, detail),
            item.cta && button({...item, label: item.cta, detail: '', icon: '', style: item.tonal ? 'tonal' : 'text'}));
        case 'status':
            return append(el('div', 'status ' + style), icon(glyph), sentences(el('span'), label));
        case 'empty': return emptyState(item);
        case 'notice':
            return append(el('div', kind + ' ' + style), icon(glyph), el('span', '', label));
        case 'fact': return append(el('div', 'fact'), el('span', 'muted', label), el('span', 'value', detail));
        case 'help': {
            const help = el('p', 'help muted', label || detail);
            help.title = detail;
            if (label && detail) help.setAttribute('aria-description', detail);
            return help;
        }
        case 'progress': {
            const bar = el('progress');
            bar.value = item.value;
            if (label) bar.setAttribute('aria-label', label);
            return append(el('div', 'progress'), bar, label && el('span', '', label));
        }
        case 'chart': return chart(item);
        case 'code': return el('pre', 'code', label);
        case 'log': {
            const block = el('pre', 'log code');
            block.tabIndex = 0;
            for (const [style, text] of item.lines) {
                const line = el('span', 'log-line ' + style);
                if (style) line.append(icon(style));
                line.append(document.createTextNode(text + '\n'));
                block.append(line);
            }
            return block;
        }
        case 'scroll': return el('div', 'scroll-target');
        default: throw new Error('Unknown element ' + kind);
    }
}

function narrowWindow() {
    return app.clientWidth < 53 * config.size;
}

// The label stays in the accessibility tree even on the icon rail. Mirror
// it visually for keyboard and pointer users outside the scroll container.
const railHint = el('div', 'rail-hint');
railHint.setAttribute('aria-hidden', 'true');
function hideRailHint() { railHint.remove(); }

function showRailHint(event) {
    const item = event.target.closest('.nav-item');
    if (!item || item.contains(event.relatedTarget) || activeDialog) return;
    const keyboard = event.type === 'focusin';
    if (keyboard && !item.matches(':focus-visible')) return;
    const detail = item.getAttribute('aria-description');
    if (root.dataset.rail !== 'compact' && !detail) return;
    const label = item.querySelector('.label').textContent;
    const count = item.querySelector('.badge')?.textContent;
    // Some translated descriptions already start with the destination.
    // Keep the exact count available even for a compact "99+" badge.
    const name = count && (!detail || Number(count) > 99) ? label + ' · ' + count : label;
    railHint.textContent = detail?.startsWith(name) ? detail : [name, detail].filter(Boolean).join('\n');
    railHint.classList.toggle('instant', keyboard);
    document.body.append(railHint);
    const box = item.getBoundingClientRect();
    const height = railHint.offsetHeight;
    railHint.style.left = item.closest('.sidebar').getBoundingClientRect().right + 6 + 'px';
    railHint.style.top = Math.max(6, Math.min(innerHeight - height - 6, box.top + (box.height - height) / 2)) + 'px';
}

app.addEventListener('focusin', showRailHint);
app.addEventListener('pointerover', showRailHint);
app.addEventListener('pointerout', event => {
    const item = event.target.closest('.nav-item');
    if (item && !item.contains(event.relatedTarget)) hideRailHint();
});
app.addEventListener('pointerdown', hideRailHint);
app.addEventListener('focusout', hideRailHint);
app.addEventListener('scroll', event => {
    if (event.target.classList.contains('rail-groups')) hideRailHint();
}, true);
window.addEventListener('blur', hideRailHint);

function placeRail() {
    const toggle = app.querySelector('.rail-toggle');
    if (!toggle) {
        hideRailHint();
        railOverlay = false;
        delete root.dataset.rail;
        return;
    }
    const narrow = narrowWindow();
    if (!narrow || activeDialog) railOverlay = false;
    const compact = narrow ? !railOverlay : railCollapsed;
    const mode = compact ? 'compact' : railOverlay ? 'overlay' : 'wide';
    if (root.dataset.rail !== mode || activeDialog) hideRailHint();
    root.dataset.rail = mode;
    toggle.setAttribute('aria-expanded', String(!compact));
    app.querySelector('.workspace').inert = railOverlay;
    if (railOverlay && !app.querySelector('.sidebar').contains(document.activeElement)) toggle.focus();
}

function toggleRail() {
    if (!app.querySelector('.sidebar') || document.querySelector('dialog[open]')) return;
    if (narrowWindow()) railOverlay = !railOverlay;
    else railCollapsed = !railCollapsed;
    placeRail();
    app.querySelector('.rail-toggle').focus({preventScroll: true});
}

window.addEventListener('resize', () => {
    hideRailHint();
    placeRail();
});

function navigation(side, header) {
    const rail = el('nav', 'sidebar');
    rail.setAttribute('aria-label', config.label);
    const toggle = append(el('button', 'rail-toggle'), icon('menu'), icon('collapse'));
    toggle.type = 'button';
    toggle.title = side.label + ' (Ctrl+B)';
    toggle.setAttribute('aria-label', side.label);
    toggle.setAttribute('aria-keyshortcuts', 'Control+B');
    toggle.setAttribute('aria-controls', 'rail-groups');
    const wordmark = append(el('span', 'wordmark', 'Anvil '), el('span', '', 'Manager'));
    const brand = append(el('div', 'brand'), mark(), wordmark, toggle);
    const groups = el('div', 'rail-groups');
    groups.id = 'rail-groups';
    rail.append(brand, groups);
    for (const item of side.children) {
        if (item.kind === 'button' || item.kind === 'status') {
            header.append(renderItem(item));
        } else if (item.kind === 'game') {
            const footer = append(el('div', 'game'), icon('compass'), icon('ship'), copy(item.label, item.detail));
            footer.title = [item.label, item.detail, item.tip].filter(Boolean).join('\n');
            rail.append(footer);
        } else {
            const section = renderItem(item);
            if (item.label) {
                section.setAttribute('role', 'group');
                section.setAttribute('aria-label', item.label);
            }
            groups.append(section);
        }
    }
    return rail;
}

function shell(side, page) {
    const windowBody = el('div', 'shell' + (side ? '' : ' first-run'));
    const header = append(el('header', 'top-bar'), el('h1', '', page.label));
    if (side) windowBody.append(navigation(side, header), el('div', 'rail-scrim'));
    const main = el('main', 'page ' + page.style);
    main.tabIndex = -1;
    main.setAttribute('aria-label', page.label);
    const content = renderInto(el('div', 'content'), page.children);
    main.append(content);
    if (!side) welcome(header, content);
    // The primary install control belongs to the hero. Keep information
    // and any required acknowledgement directly underneath it.
    const setup = content.querySelector('.overview-head.setup');
    if (setup) {
        const action = setup.querySelector('.install-cta > .primary');
        if (action && !setup.querySelector('.checkbox')) {
            setup.querySelector('.hero-copy').append(action);
        }
    }
    const stats = content.querySelector('.stats');
    if (stats && content.querySelector('.overview-head')) content.querySelector('.overview-head').append(stats);
    append(windowBody, append(el('div', 'workspace'), side && header, main));
    return windowBody;
}

function modal(item) {
    const node = el('dialog', 'modal');
    node.dataset.dialog = item.id;
    const name = item.label || item.detail;
    const top = el('div', 'dialog-header');
    top.append(el('h2', item.label ? '' : 'caption', name));
    node.setAttribute('aria-label', name);
    const content = el('div', 'dialog-body');
    let footer;
    for (const child of item.children) {
        if (child.kind === 'group' && child.style === 'dialog-actions') footer = renderGroup(child);
        else content.append(renderItem(child));
    }
    return append(node, top, content, footer);
}

// Patch the existing document in place. A network status update cannot
// close a disclosure, erase typed input or return the page to its top.
function sync(node, next) {
    if (!node || node.nodeType !== next.nodeType || node.nodeName !== next.nodeName ||
        (node.nodeName === 'MAIN' && node.className !== next.className) ||
        (node.nodeType === 1 && (node.dataset.fold !== next.dataset.fold ||
        node.dataset.dialog !== next.dataset.dialog || node.dataset.key !== next.dataset.key ||
        node.dataset.action !== next.dataset.action))) {
        node?.replaceWith(next);
        return next;
    }
    if (node.nodeType === 3) {
        if (node.data !== next.data) node.data = next.data;
        return node;
    }
    if (node.nodeType !== 1) return node;
    if (node.classList.contains('voyage') && next.classList.contains('voyage')) return node;
    for (const {name} of [...node.attributes]) {
        if (name === 'open' && (node.tagName === 'DIALOG' || node.tagName === 'DETAILS')) continue;
        if (!next.hasAttribute(name)) node.removeAttribute(name);
    }
    for (const {name, value} of next.attributes) {
        if (node.getAttribute(name) !== value) node.setAttribute(name, value);
    }
    const children = [...next.childNodes];
    for (const [i, child] of children.entries()) {
        if (node.childNodes[i]) sync(node.childNodes[i], child);
        else node.append(child);
    }
    while (node.childNodes.length > children.length) node.lastChild.remove();
    if (node.tagName === 'INPUT' && node !== document.activeElement && node.value !== next.value) node.value = next.value;
    if (node.tagName === 'SELECT') node.value = controls.get(Number(node.dataset.action)).value;
    return node;
}

function draw(message) {
    const nodes = sections(message.items);
    config = nodes[0];
    const side = nodes.find(item => item.style === 'sidebar');
    const page = nodes.find(item => item.kind === 'page');
    const dialog = nodes.findLast(item => item.kind === 'dialog');
    const oldModal = app.querySelector('dialog');
    const wasPage = activePage;
    const previousPane = selectedEntry;
    const selectedItem = message.items.find(item => item.kind === 'entry' && item.selected);
    selectedEntry = selectedItem?.key || selectedItem?.label || '';
    const find = message.items.find(item => item.style === 'search');
    revealSelection = previousPane !== selectedEntry ||
        (find && find.value !== controls.get(find.action)?.value);
    const oldActive = document.activeElement;
    const changed = activePage !== page.style;
    if (changed && activePage) pages.set(activePage, app.querySelector('main').scrollTop);
    activePage = page.style;
    activeDialog = dialog;
    controls.clear();
    revision = message.rev;
    sending = false;
    root.lang = config.lang;
    root.dataset.theme = config.light ? 'light' : 'dark';
    root.dataset.accent = config.accent;
    root.classList.toggle('shot', config.shot);
    root.style.fontSize = config.size + 'px';
    root.style.setProperty('--weight', config.weight);
    root.style.setProperty('--family', JSON.stringify(config.family));
    const frame = shell(side, page);
    markMatches(frame, find?.value);
    if (!app.firstChild) app.append(frame);
    else if (app.firstChild.className !== frame.className) app.firstChild.replaceWith(frame);
    else sync(app.firstChild, frame);
    if (changed) railOverlay = false;
    placeRail();

    const main = app.querySelector('main');
    if (changed) {
        main.scrollTop = pages.get(activePage) || 0;
        if (wasPage && !dialog) {
            const nav = app.querySelector('.nav-item.selected');
            if (oldActive?.classList.contains('nav-item')) nav?.focus({preventScroll: true});
            else main.focus({preventScroll: true});
        }
    }
    const selected = app.querySelector('.master .selected.entry');
    if (selectedEntry !== previousPane) {
        const detail = main.querySelector('.panes > .detail');
        if (detail) detail.scrollTop = 0;
        // When the panes stack, a pointer selection could otherwise
        // look like a no-op with all the new information below the fold.
        if (detail && !changed && oldActive?.matches('.entry:not(:focus-visible)') &&
            detail.getBoundingClientRect().top > main.getBoundingClientRect().bottom - 90) {
            detail.scrollIntoView({block: 'start'});
        }
    }
    if (selected && (changed || revealSelection)) {
        const master = selected.closest('.results, .master');
        const bounds = master.getBoundingClientRect();
        const box = selected.getBoundingClientRect();
        if (box.bottom > bounds.bottom || box.top < bounds.top) master.scrollTop += box.top - bounds.top - 12;
    }
    if (revealSelection && find?.value) {
        const panel = main.querySelector('.panes > .detail');
        const match = panel?.querySelector('.setting.match, .module.match');
        if (match) panel.scrollTop += match.getBoundingClientRect().top - panel.getBoundingClientRect().top - 20;
    }
    if (oldModal && (!dialog || oldModal.dataset.dialog !== dialog.id)) {
        oldModal.close();
        oldModal.remove();
        if (!dialog && returnFocus?.isConnected) returnFocus.focus({preventScroll: true});
    }
    if (dialog) {
        const next = modal(dialog);
        if (oldModal?.isConnected) sync(oldModal, next);
        else {
            if (!oldModal) returnFocus = oldActive;
            app.append(next);
            next.addEventListener('cancel', event => {
                event.preventDefault();
                (next.querySelector('.cancel') || next.querySelector('.accept'))?.click();
            });
            next.showModal();
            (next.querySelector('.cancel') || next.querySelector('button'))?.focus({preventScroll: true});
            next.querySelector('.dialog-body').scrollTop = 0;
        }
    }
    if (pendingInput) {
        const input = pendingInput;
        pendingInput = null;
        if (input.isConnected && !dialog) submitInput(input);
    }
    main.querySelector('.scroll-target')?.scrollIntoView({block: 'end'});
    if (config.shot) {
        // A hidden WebView can throttle animation frames. The host waits
        // another compositor turn before capturing the ready revision.
        void app.offsetHeight;
        document.fonts.ready.then(() => bridge.postMessage('painted:' + message.rev));
    }
}

function send(action, value) {
    const item = controls.get(Number(action));
    if (!item || item.disabled || sending) return;
    sending = true;
    bridge.postMessage({rev: revision, action: item.action, value});
}

function submitInput(input) {
    if (!input.isConnected || input.disabled || !input.hasAttribute('data-action')) return;
    const item = controls.get(Number(input.dataset.action));
    if (!item || item.disabled || String(item.value) === input.value) return;
    if (sending) {
        pendingInput = input;
        return;
    }
    send(item.action, input.value);
}

app.addEventListener('click', event => {
    if (event.target.closest('.rail-toggle, .rail-scrim')) {
        toggleRail();
        return;
    }
    const node = event.target.closest('button[data-action]');
    if (!node || node.disabled || sending) return;
    const item = controls.get(Number(node.dataset.action));
    if (item.kind === 'nav' && railOverlay) {
        railOverlay = false;
        placeRail();
    }
    if (item.kind === 'select' && item.style === 'font') openFonts(item, node);
    else send(item.action);
});

// Draw a bounded ink response as a pseudo-element. It survives a view
// update without a temporary DOM child or a timer in the native host.
document.addEventListener('pointerdown', event => {
    const button = event.target.closest('button:enabled');
    if (!button || event.button !== 0 || reducedMotion.matches || config?.shot) return;
    const {left, top, width, height} = button.getBoundingClientRect();
    const x = event.clientX - left, y = event.clientY - top;
    const diameter = 2 * Math.hypot(Math.max(x, width - x), Math.max(y, height - y));
    button.animate([
        {clipPath: 'circle(0 at ' + x + 'px ' + y + 'px)', opacity: .22},
        {clipPath: 'circle(' + diameter / 2 + 'px at ' + x + 'px ' + y + 'px)', opacity: 0},
    ], {duration: 470, easing: 'cubic-bezier(.2,0,0,1)', pseudoElement: '::after'});
});

app.addEventListener('toggle', event => {
    const {target} = event;
    if (target.isConnected && target.dataset.fold) folds.set(target.dataset.fold, target.open);
}, true);

app.addEventListener('change', event => {
    if (event.target.tagName === 'INPUT' || event.target.tagName === 'SELECT') submitInput(event.target);
});

app.addEventListener('compositionstart', () => { composing = true; });
app.addEventListener('compositionend', event => { composing = false; search(event.target); });
app.addEventListener('input', event => search(event.target));
function search(input) {
    if (input.type !== 'search') return;
    clearTimeout(searchTimer);
    if (!composing) searchTimer = setTimeout(() => submitInput(input), 100);
}

document.addEventListener('keydown', event => {
    if (event.isComposing || document.querySelector('.font-dialog[open]')) return;
    const target = event.target;
    if (event.key === 'Escape') hideRailHint();
    if (event.key === 'Escape' && railOverlay) {
        event.preventDefault();
        toggleRail();
        return;
    }
    if (!activeDialog && event.ctrlKey && !event.altKey && !event.shiftKey &&
        event.key.toLowerCase() === 'b' && app.querySelector('.sidebar')) {
        event.preventDefault();
        if (!event.repeat) toggleRail();
        return;
    }
    if (event.ctrlKey && event.key.toLowerCase() === 'f' && !railOverlay && !activeDialog) {
        const search = app.querySelector('.master input[type="search"]');
        if (search) {
            event.preventDefault();
            search.focus();
            search.select();
        }
    }
    if (target.tagName === 'INPUT') {
        if (event.key === 'Enter') {
            event.preventDefault();
            target.blur();
        } else if (event.key === 'Escape') {
            event.preventDefault();
            if (target.type === 'search') {
                target.value = '';
                submitInput(target);
            } else {
                target.value = controls.get(Number(target.dataset.action)).value;
                target.blur();
            }
        }
    }
    const inNav = target.classList?.contains('nav-item');
    if ((inNav || target.classList?.contains('entry')) &&
        ['ArrowDown', 'ArrowUp', 'Home', 'End'].includes(event.key)) {
        event.preventDefault();
        const selector = inNav ? '.nav-item:enabled' : '.master .entry:enabled';
        const rows = [...app.querySelectorAll(selector)].filter(node => node.getClientRects().length);
        const delta = event.key === 'ArrowDown' ? 1 : -1;
        const index = event.key === 'Home' ? 0 : event.key === 'End' ? rows.length - 1 :
            (rows.indexOf(target) + delta + rows.length) % rows.length;
        rows[index]?.focus();
    }
    if (target.matches?.('[role="radio"]') && ['ArrowDown', 'ArrowUp', 'ArrowRight', 'ArrowLeft'].includes(event.key)) {
        event.preventDefault();
        const options = [...target.parentElement.querySelectorAll('[role="radio"]:enabled')];
        const delta = ['ArrowDown', 'ArrowRight'].includes(event.key) ? 1 : -1;
        const next = options[(options.indexOf(target) + delta + options.length) % options.length];
        next.focus();
        next.click();
    }
});

document.addEventListener('dragover', event => {
    event.preventDefault();
    if (!document.querySelector('dialog[open]') && event.dataTransfer.types.includes('Files')) {
        event.dataTransfer.dropEffect = 'copy';
        app.classList.add('drag');
    }
});
document.addEventListener('dragleave', event => {
    if (!event.relatedTarget) app.classList.remove('drag');
});
document.addEventListener('drop', event => {
    event.preventDefault();
    app.classList.remove('drag');
    const file = event.dataTransfer.files[0];
    if (!document.querySelector('dialog[open]') && file && bridge.postMessageWithAdditionalObjects) {
        bridge.postMessageWithAdditionalObjects('drop', [file]);
    }
});

window.addEventListener('error', event => {
    if (event.message) bridge.postMessage('error:' + event.lineno + ' ' + event.message);
});
bridge.addEventListener('message', event => draw(event.data));
bridge.postMessage('ready');
