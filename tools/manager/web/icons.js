// Original 24-unit symbols. They inherit contrast and focus colours from
// their control, so badges never rely on a particular theme or font.
const icons = {
    Overview: 'M3.5 11.4q0-1.2 1-2L10.65 4a2.1 2.1 0 0 1 2.7 0l6.15 5.4q1 .8 1 2v7.1a2 2 0 0 1-2 2H15V15a1 1 0 0 0-1-1h-4a1 1 0 0 0-1 1v5.5H5.5a2 2 0 0 1-2-2Z',
    Plugins: 'M5 4.5h4a2.5 2.5 0 0 1 5 0h3.5A1.5 1.5 0 0 1 19 6v3.5a2.5 2.5 0 0 1 0 5V19a1.5 1.5 0 0 1-1.5 1.5H14a2.5 2.5 0 0 0-5 0H5A1.5 1.5 0 0 1 3.5 19v-4.5a2.5 2.5 0 0 0 0-5V6A1.5 1.5 0 0 1 5 4.5Z',
    Catalog: 'M5 3.5h3.5Q10 3.5 10 5v3.5Q10 10 8.5 10H5q-1.5 0-1.5-1.5V5Q3.5 3.5 5 3.5Zm10.5 0H19q1.5 0 1.5 1.5v3.5Q20.5 10 19 10h-3.5Q14 10 14 8.5V5q0-1.5 1.5-1.5ZM5 14h3.5q1.5 0 1.5 1.5V19q0 1.5-1.5 1.5H5q-1.5 0-1.5-1.5v-3.5Q3.5 14 5 14Zm10.5 0H19q1.5 0 1.5 1.5V19q0 1.5-1.5 1.5h-3.5Q14 20.5 14 19v-3.5q0-1.5 1.5-1.5Z',
    Crashes: 'M9.5 5.8 7 3.2m7.5 2.6L17 3.2M6 10a6 6 0 0 1 12 0v5a6 6 0 0 1-12 0ZM6 10h12m-6 0v10.5M3 7l3.2 2.5M3 14h3m-3 6 3.8-2.2M21 7l-3.2 2.5M21 14h-3m3 6-3.8-2.2',
    Benchmark: 'M4.8 19a9.5 9.5 0 1 1 14.4 0ZM12 14l4.4-5.3M13.3 14.2a1.3 1.3 0 1 1-2.6 0 1.3 1.3 0 1 1 2.6 0Z',
    Log: 'M6 3h8l5 5v11q0 2-2 2H6q-2 0-2-2V5q0-2 2-2ZM14 3v4q0 1 1 1h4M8 12h7m-7 4h5',
    Appearance: 'M12 3C6.5 3 2 7 2 12a9.6 9.6 0 0 0 10 9c2.2 0 2.5-1.7 1.8-3.2-.8-1.7 0-2.8 2.1-2.8h1.4C20 15 22 12.8 22 10c0-3.7-4.3-7-10-7ZM6.2 12h.65M8.6 8h.65M13 7.2h.65M17 10h.65',
    About: 'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0ZM12 11v5m0-9v.45',
    menu: 'M3.5 6h17m-17 6h17m-17 6h17',
    collapse: 'M5 4h14q2 0 2 2v12q0 2-2 2H5q-2 0-2-2V6q0-2 2-2ZM9 4v16m7.5-10.5L14 12l2.5 2.5',
    ship: 'M11.4 1.5q.8-.8.8.5v10H3.5Zm2.5 3 6.7 7h-6.7ZM1.2 14.2h21.6l-4.1 4.3q-1.4.6-3.7-.7-3 1.8-6 0-2.3 1.3-4 .6Zm.1 5q2.8 1.7 5.75.7L9 19q3 1.9 6 0l1.7.9q3.2 1 6-.7v2.1c-2.4 1.2-5.3 1.2-7.7 0q-3 1.4-6 0a9 9 0 0 1-7.7 0Z',
    compass: 'M12 2.7a9.3 9.3 0 1 0 .001 0ZM12 1.2a10.8 10.8 0 1 0 .001 0ZM12 4.8a7.2 7.2 0 1 0 .001 0ZM12 0l2.1 10 9.9 2-9.9 2L12 24 9.9 14 0 12l9.9-2ZM12 0v24M0 12h24M3.5 3.5l6.4 6.4m4.2 4.2 6.4 6.4M20.5 3.5l-6.4 6.4m-4.2 4.2-6.4 6.4M5.6 5.6l6.4 2 6.4-2-2 6.4 2 6.4-6.4-2-6.4 2 2-6.4Z',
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

// Selected destinations use solid silhouettes. Cutouts keep the symbols
// recognisable in high contrast and on the narrow rail.
const solidIcons = {
    Overview: icons.Overview,
    Plugins: icons.Plugins,
    Catalog: icons.Catalog,
    Crashes: 'M12 4c1 0 1.8.2 2.7.5L17 2.2l1.4 1.4-2 2a7 7 0 0 1 2 2.8l2.6-2 1.2 1.6-3.4 2.6V13H22v2h-3.2c0 .8-.1 1.4-.4 2.1l3.7 2.1-1 1.8-3.6-2.1a6.8 6.8 0 0 1-11 0L2.9 21l-1-1.8 3.7-2.1a7 7 0 0 1-.4-2.1H2v-2h3.2v-2.4L1.8 8 3 6.4l2.6 2a7 7 0 0 1 2-2.8l-2-2L7 2.2l2.3 2.3A7 7 0 0 1 12 4ZM8 9.5v1.8h3.1V19h1.8v-7.7H16V9.5Z',
    Benchmark: 'M4.4 20a10.5 10.5 0 1 1 15.2 0Zm5.8-7.5a2.38 2.38 0 1 0 3.9 2.6l3.6-7.7Z',
    Log: 'M6 2h8.5L20 7.5V19a3 3 0 0 1-3 3H6a3 3 0 0 1-3-3V5a3 3 0 0 1 3-3Zm7.5 2v4H18ZM7 11v2h9v-2Zm0 4v2h6v-2Z',
    Appearance: 'M12 2C6 2 1.4 6.5 1.4 12A10.5 10.5 0 0 0 12 22c2.8 0 3.7-2.2 2.6-4.5-.5-1 .1-1.6 1.5-1.6h1.2c3.4 0 5.5-2.6 5.5-5.8C22.8 5.8 18.1 2 12 2ZM5 12a1.4 1.4 0 1 1 2.8 0A1.4 1.4 0 1 1 5 12Zm2.5-4.1a1.4 1.4 0 1 1 2.8 0 1.4 1.4 0 1 1-2.8 0ZM12 7a1.4 1.4 0 1 1 2.8 0A1.4 1.4 0 1 1 12 7Zm4 3a1.4 1.4 0 1 1 2.8 0 1.4 1.4 0 1 1-2.8 0Z',
    About: 'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0Zm-11 5h2v-6.5h-2Zm-.2-9.7a1.2 1.2 0 1 1 2.4 0 1.2 1.2 0 1 1-2.4 0Z',
};

function icon(name, solid = false) {
    const ns = 'http://www.w3.org/2000/svg';
    const svg = document.createElementNS(ns, 'svg');
    svg.setAttribute('viewBox', '0 0 24 24');
    svg.setAttribute('aria-hidden', 'true');
    svg.setAttribute('class', 'icon i-' + name);
    const path = document.createElementNS(ns, 'path');
    path.setAttribute('d', (solid && solidIcons[name]) || icons[name] || icons.info);
    if (solid) path.setAttribute('fill-rule', 'evenodd');
    svg.append(path);
    return svg;
}
