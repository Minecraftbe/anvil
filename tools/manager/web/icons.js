// Original 24-unit symbols. They inherit contrast and focus colours from
// their control, so badges never rely on a particular theme or font.
const icons = {
    Overview: 'M3 10.5 12 3l9 7.5V20a1 1 0 0 1-1 1h-5v-7H9v7H4a1 1 0 0 1-1-1Z',
    Plugins: 'M4 14a2.5 2.5 0 1 0 0-5V4h5a2.5 2.5 0 0 1 5 0h5v5a2.5 2.5 0 0 1 0 5v6h-5a2.5 2.5 0 0 0-5 0H4Z',
    Catalog: 'M4 3h16l2 6a3.34 3.34 0 0 1-6.67 0 3.33 3.33 0 0 1-6.66 0A3.34 3.34 0 0 1 2 9ZM4 12v8h16v-8M8.67 9 10 3m5.33 6L14 3',
    Crashes: 'M8 5l-2-2m10 2 2-2M6 9H3m18 0h-3m3 5h-3M6 14H3m1 6 3-2m10 0 3 2M6 10c0-7 12-7 12 0v5c0 8-12 8-12 0ZM6 11h12m-6 0v9',
    Benchmark: 'M4.6 18h14.8a9 9 0 1 0-14.8 0ZM12 14l4-5m-4 4a1 1 0 1 1 0 2 1 1 0 1 1 0-2Z',
    Log: 'M5 3h11l4 4v14H5a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1Zm4 6h5m-5 4h7m-7 4h4',
    Appearance: 'M12 3C7 3 2 6.6 2 12a9.5 9.5 0 0 0 10 9c3 0 1.6-2.7 1.5-3.8-.1-1.7.9-2.2 2.2-2.2H17c3 0 5-2.3 5-5 0-4-5-7-10-7ZM6 12h.4M9 8h.4M14 7h.4M18 10h.4',
    About: 'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0ZM12 11v5m0-9v.4',
    play: 'M6.5 4.4a1 1 0 0 1 1.54-.85l12.15 7.6a1 1 0 0 1 0 1.7L8.04 20.44a1 1 0 0 1-1.54-.85Z',
    download: 'M12 3v12m-5-5 5 5 5-5M4 16v3a1 1 0 0 0 1 1h14a1 1 0 0 0 1-1v-3',
    good: 'M21.5 12a9.5 9.5 0 1 1-19 0 9.5 9.5 0 1 1 19 0ZM7.5 12l3.2 3.3 6-6.4',
    warn: 'M10.6 4.2a1.6 1.6 0 0 1 2.8 0l8.1 14a1.6 1.6 0 0 1-1.4 2.4H3.9a1.6 1.6 0 0 1-1.4-2.4ZM12 9v4.5m0 3v.2',
    bad: 'M21.5 12a9.5 9.5 0 1 1-19 0 9.5 9.5 0 1 1 19 0ZM12 7v6m0 3v.3',
    bell: 'M6 9a6 6 0 0 1 12 0c0 6 2.5 6 2.5 8H3.5C3.5 15 6 15 6 9Zm4 11a2.5 2.5 0 0 0 4 0',
    silent: 'M4 3l17 18M6 8v1c0 6-2.5 6-2.5 8h13M9 4a6 6 0 0 1 9 5c0 2 .3 4 .8 5M10 20a2.5 2.5 0 0 0 4 0',
    folder: 'M3 6a2 2 0 0 1 2-2h5l2 2h7a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2ZM3 10h18',
    history: 'M3 4v6h6M3 10a9 9 0 1 1 1 7m8-10v6l4 2',
    game: 'M8 6h8q4 0 5 6l1 5q-1 5-6-1H8q-5 6-6 1l1-5q1-6 5-6Zm-2 5h4m-2-2v4m8-1h.2m2-2h.2',
    refresh: 'M20 5v5h-5m5 0a8.2 8.2 0 0 0-15-3M4 19v-5h5m-5 0a8.2 8.2 0 0 0 15 3',
    search: 'M17 10a7 7 0 1 1-14 0 7 7 0 1 1 14 0Zm-2 5 6 6',
    add: 'M12 5v14M5 12h14',
    close: 'm6 6 12 12M6 18 18 6',
    check: 'm4 12 5 5L20 6',
    down: 'm6 9 6 6 6-6',
    edit: 'm5 15 11-11q1-1 2 0l2 2q1 1 0 2L9 19l-5 1ZM14 6l4 4',
    remove: 'M4 6h16M9 6V3h6v3M6 6l1 15h10l1-15m-8 4v7m4-7v7',
    external: 'M11 5H5v14h14v-6M14 4h6v6m0-6-9 9',
    copy: 'M8 8h12v13H8ZM4 16V3h11',
    type: 'M2 19 8 4l6 15m-10-5h8m3-4q6-3 6 2v7m0-6q-7 0-6 4t6 0',
    repair: 'M19 9a5 5 0 0 1-6 5l-7 7-3-3 7-7a5 5 0 0 1 6-7l-3 3 1 3 3 1 3-3Z',
    shield: 'M12 2 4 5v6q0 7 8 11 8-4 8-11V5ZM8.5 12l2.5 2.5 5-5',
    withdrawn: 'M12 2 4 5v6q0 7 8 11 8-4 8-11V5ZM12 7v5m0 3v.1',
    monitor: 'M3 4h18v13H3Zm9 13v3m-4 0h8',
    pending: 'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0ZM12 7v5l3 2',
    off: 'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0Z',
    blocked: 'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0ZM5.5 5.5l13 13',
    link: 'm10 14 4-4m-6.5 1.5L5 14a4 4 0 1 0 5 5l2.5-2.5M12 8l2-2a4 4 0 1 1 5 5l-2 2',
    anvil: 'M1 5h7V3h15v4c0 2.4-2.7 4.6-6.5 4.6H15v2.1l3.4 3.5V20H5v-2.8l3.5-3.5V11C4.7 10.9 1.8 8.1 1 5Z',
    bellows: 'M4 8h8a2.5 2.5 0 1 0-2.5-2.5M2 12h16a3 3 0 1 0-2.12-5.12M6 16h8a2.5 2.5 0 1 1-2.5 2.5',
    tongs: 'm7 7-5 5 5 5M17 7l5 5-5 5M14 4l-4 16',
    hamweard: 'M3 11 12 3l9 8m-16-1v10h6v-6m2-3 3-3m-3 3 3 3m-3-3h4a4.5 4.5 0 0 1 0 9h-2',
    mei: 'M2 6h12M8 3v3M5 8q1.5 5 6 7M12 6q-1 7-9 11m9 4 5-12 5 12m-8.4-3.5h6.8',
};
Object.assign(icons, {
    info: icons.About, plugin: icons.Plugins, palette: icons.Appearance, reset: icons.history,
    running: icons.refresh, security: icons.withdrawn, kept: icons.shield,
    'count-loads': icons.Plugins, 'count-changes': icons.game, 'count-looks': icons.warn,
});

function icon(name) {
    const ns = 'http://www.w3.org/2000/svg';
    const svg = document.createElementNS(ns, 'svg');
    svg.setAttribute('viewBox', '0 0 24 24');
    svg.setAttribute('aria-hidden', 'true');
    svg.setAttribute('class', 'icon i-' + name);
    const path = document.createElementNS(ns, 'path');
    path.setAttribute('d', icons[name] || icons.info);
    svg.append(path);
    return svg;
}
